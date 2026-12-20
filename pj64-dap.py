#!/usr/bin/env python3
"""Debug Adapter Protocol (DAP) server bridging VS Code to pj64-stadium.

VS Code talks DAP to this script over stdin/stdout. The script talks to the
emulator's agent server (pj64-stadium --agent, default port 9123): one JSON
object per line, documented in pj64-pokestadium-debug/Docs/agent-server.md.

Source lines come from build/pokestadium-us.lines.json, written by
tools/gen_line_table.py. The matching build has no line info (IDO -O2, no
-g); that tool compiles each file again with -g3 and transfers the line
numbers onto the matching objects' instructions by aligning the two
disassemblies, so lines are exact for about 1 in 6 functions and aligned
(approximate within scheduled code) for the rest. Table offsets are relative
to the function, and runtime address = symbols.lookup runtime + offset.
Without the table, a breakpoint stops at the entry of the function that
contains its line, and stops show the function's first line.

A line breakpoint is set on the lowest-offset instruction attributed to that
line, or to the next line with code in the same function (VS Code moves the
marker there).

Fragment functions (nominal 0x81000000-0x8FFFFFFF) have no runtime address
until their fragment is loaded. Their breakpoints stay unverified and are
re-resolved about once a second; a breakpoint is moved when its fragment
loads at a different address.

The call stack is unwound from IDO prologues: `addiu sp,sp,-N` gives the
frame size and `sw ra,M(sp)` the return-address slot.

Step over / step in run single instructions (emu.step) until the line
changes; a call being stepped over, or an exception taken mid-step, is run
past with a temporary breakpoint, since each agent call takes about one
emulator frame (~17 ms). Step out runs to the unwound caller. From the
Disassembly view, steps are single instructions.

Launch attributes (launch.json): emulator, rom, port, stopOnEntry,
sourceRoot, lineTable. When nothing listens on the port, the emulator is started with
`<emulator> <rom> --agent <port>`.
"""

import base64
import bisect
import json
import os
import re
import socket
import subprocess
import sys
import threading
import time

DEFAULT_PORT = 9123
POLL_BREAK_MS = 200
FRAGMENT_REFRESH_S = 1.0
MAX_LINE_STEPS = 400
MAX_FRAMES = 24
RUN_OVER_WAIT_MS = 3000
GPR_NAMES = ["r0", "at", "v0", "v1", "a0", "a1", "a2", "a3", "t0", "t1", "t2", "t3", "t4", "t5", "t6", "t7",
             "s0", "s1", "s2", "s3", "s4", "s5", "s6", "s7", "t8", "t9", "k0", "k1", "gp", "sp", "s8", "ra"]


def log(*args):
    print("[pj64-dap]", *args, file=sys.stderr, flush=True)


class AgentError(Exception):
    pass


class Agent:
    """Line-delimited JSON client for the pj64-stadium agent server."""

    def __init__(self):
        self.sock = None
        self.file = None
        self.next_id = 0
        self.lock = threading.RLock()

    def connect(self, port, timeout_s):
        deadline = time.time() + timeout_s
        while True:
            try:
                self.sock = socket.create_connection(("127.0.0.1", port), timeout=2)
                self.sock.settimeout(30)
                self.file = self.sock.makefile("rw", encoding="utf-8", newline="\n")
                return
            except OSError:
                if time.time() >= deadline:
                    raise
                time.sleep(0.5)

    def call(self, method, params=None):
        with self.lock:
            self.next_id += 1
            msg_id = self.next_id
            self.file.write(json.dumps({"id": msg_id, "method": method, "params": params or {}}) + "\n")
            self.file.flush()
            while True:
                line = self.file.readline()
                if not line:
                    raise AgentError("emulator closed the connection")
                reply = json.loads(line)
                if reply.get("id") == msg_id:
                    break
            if not reply.get("ok"):
                raise AgentError(reply.get("error", "unknown error"))
            return reply.get("result")

    def try_call(self, method, params=None):
        try:
            return self.call(method, params)
        except AgentError:
            return None


def port_open(port):
    try:
        socket.create_connection(("127.0.0.1", port), timeout=0.5).close()
        return True
    except OSError:
        return False


def parse_hex(value):
    return int(value, 16) if isinstance(value, str) else int(value)


def symbol_function(symbol):
    """'Name+0x24' -> ('Name', 0x24)."""
    if not symbol:
        return None, 0
    name, _, offset = symbol.partition("+")
    return name, (int(offset, 16) if offset else 0)


# A function definition in this decomp is one line ending in "{" at column 0
# (CONTRIBUTING.md formatting via clang-format); its body ends at a "}" line
# at column 0.
FUNC_DEF_RE = re.compile(r"^(?!typedef|struct|union|enum|static\s+const)[A-Za-z_][\w\s\*]*?\b([A-Za-z_]\w*)\s*\([^;]*\)\s*\{\s*$")


class SourceIndex:
    """Function definitions in src/**/*.c: name -> (path, first line, last line)."""

    def __init__(self, root):
        self.root = root
        self.by_name = {}
        self.by_file = {}
        for dirpath, _, files in os.walk(os.path.join(root, "src")):
            for name in files:
                if name.endswith(".c"):
                    self.index_file(os.path.join(dirpath, name))

    def index_file(self, path):
        path = os.path.realpath(path)
        functions = []
        try:
            with open(path, encoding="utf-8", errors="replace") as f:
                lines = f.readlines()
        except OSError:
            return []
        current = None
        for number, text in enumerate(lines, 1):
            if current is None:
                match = FUNC_DEF_RE.match(text)
                if match:
                    current = [match.group(1), number]
            elif text.startswith("}"):
                functions.append((current[0], current[1], number))
                current = None
        self.by_file[path] = functions
        for name, first, last in functions:
            self.by_name[name] = (path, first, last)
        return functions

    def function_at(self, path, line):
        for name, first, last in self.index_file(path):
            if first <= line <= last:
                return name, first
        return None, None


class LineTable:
    """build/pokestadium-us.lines.json (tools/gen_line_table.py)."""

    def __init__(self, root, path):
        with open(path) as f:
            data = json.load(f)
        files = [os.path.realpath(os.path.join(root, name)) for name in data["files"]]
        self.functions = {}
        # realpath -> {line: [(function, offset), ...]}
        self.by_file = {}
        for name, entry in data["functions"].items():
            runs = [(offset, line, files[index]) for offset, line, index in entry["lines"]]
            self.functions[name] = {"size": entry["size"], "runs": runs, "offsets": [r[0] for r in runs]}
            for offset, line, path in runs:
                self.by_file.setdefault(path, {}).setdefault(line, []).append((name, offset))

    def location(self, function, offset):
        """(path, line) of the instruction at function+offset, or None."""
        entry = self.functions.get(function)
        if not entry or not entry["runs"]:
            return None
        i = bisect.bisect_right(entry["offsets"], offset) - 1
        _, line, path = entry["runs"][max(i, 0)]
        return path, line

    def is_line_start(self, function, offset):
        entry = self.functions.get(function)
        return bool(entry) and offset in entry["offsets"]

    def breakpoint_at(self, path, line, function, last_line):
        """(line, offset) of the first code at or after `line` in `function`, up to `last_line`."""
        lines = self.by_file.get(path, {})
        for candidate in range(line, last_line + 1):
            offsets = [offset for name, offset in lines.get(candidate, []) if name == function]
            if offsets:
                return candidate, min(offsets)
        return None


class Adapter:
    def __init__(self):
        self.agent = Agent()
        self.out_lock = threading.Lock()
        self.seq = 0
        self.pending = None
        self.index = None
        # Guards running/temp state; held across agent calls by the poller.
        self.state = threading.RLock()
        self.running = False
        self.connected = False
        self.stop_on_entry = False
        # path -> list of requested bp dicts; each dict has id, line, function,
        # address (runtime, int or None), message.
        self.source_bps = {}
        self.next_bp_id = 1
        # runtime address -> refcount of user breakpoints installed there.
        self.installed = {}
        # Temporary breakpoint for step over / step out (address, user-owned).
        self.temp_bp = None
        self.last_refresh = 0.0
        self.last_stop = None
        self.lines = None
        # Per stop: runtime function start -> code bytes, and the unwound frames.
        self.code_cache = {}
        self.frames_cache = None

    # --- DAP transport ---

    def send(self, msg):
        with self.out_lock:
            self.seq += 1
            msg["seq"] = self.seq
            body = json.dumps(msg).encode("utf-8")
            sys.stdout.buffer.write(b"Content-Length: %d\r\n\r\n" % len(body) + body)
            sys.stdout.buffer.flush()

    def event(self, name, body=None):
        msg = {"type": "event", "event": name, "body": body or {}}
        # Events raised while the main thread handles a request follow its response.
        if self.pending is not None and threading.current_thread() is threading.main_thread():
            self.pending.append(msg)
        else:
            self.send(msg)

    def output(self, text, category="console"):
        self.event("output", {"category": category, "output": text + "\n"})

    def read_request(self):
        length = None
        while True:
            line = sys.stdin.buffer.readline()
            if not line:
                return None
            line = line.strip()
            if not line:
                break
            if line.lower().startswith(b"content-length:"):
                length = int(line.split(b":")[1])
        return json.loads(sys.stdin.buffer.read(length))

    def run(self):
        threading.Thread(target=self.poll_loop, daemon=True).start()
        while True:
            request = self.read_request()
            if request is None:
                break
            command = request.get("command")
            handler = getattr(self, "req_" + command, None)
            response = {"type": "response", "request_seq": request["seq"], "command": command, "success": True}
            self.pending = []
            try:
                if handler is None:
                    raise AgentError("unsupported request " + command)
                body = handler(request.get("arguments") or {})
                if body is not None:
                    response["body"] = body
            except Exception as e:  # report every failure to VS Code
                log("request", command, "failed:", e)
                response["success"] = False
                response["message"] = str(e)
            self.send(response)
            pending, self.pending = self.pending, None
            for msg in pending:
                self.send(msg)
            if command in ("launch", "attach") and response["success"]:
                # VS Code sends setBreakpoints after this; the agent connection must exist by then.
                self.event("initialized")
            elif command == "disconnect":
                break

    # --- Lifecycle ---

    def req_initialize(self, args):
        return {
            "supportsConfigurationDoneRequest": True,
            "supportsEvaluateForHovers": True,
            "supportsDisassembleRequest": True,
            "supportsReadMemoryRequest": True,
            "supportsSteppingGranularity": True,
            "supportsInstructionBreakpoints": True,
            "supportsFunctionBreakpoints": True,
            "supportsTerminateRequest": False,
        }

    def req_launch(self, args):
        root = args.get("sourceRoot") or args.get("cwd") or os.getcwd()
        self.index = SourceIndex(root)
        table = args.get("lineTable") or os.path.join(root, "build", "pokestadium-us.lines.json")
        if os.path.exists(table):
            self.lines = LineTable(root, table)
            elf = os.path.join(root, "build", "pokestadium-us.elf")
            if os.path.exists(elf) and os.path.getmtime(elf) > os.path.getmtime(table):
                self.output(f"{table} is older than {elf}; run tools/gen_line_table.py after make for current lines.",
                            "important")
        port = int(args.get("port", DEFAULT_PORT))
        self.stop_on_entry = bool(args.get("stopOnEntry", False))
        if not port_open(port):
            emulator = args.get("emulator")
            rom = args.get("rom") or os.path.join(root, "build", "pokestadium-us.z64")
            if not emulator:
                raise AgentError(f"nothing listens on port {port} and launch.json sets no \"emulator\"")
            log_path = os.path.join(root, "build", "pj64-stadium.log")
            self.output(f"Starting {emulator} {rom} --agent {port} (log: {log_path})")
            with open(log_path, "ab") as log_file:
                subprocess.Popen([emulator, rom, "--agent", str(port)], cwd=os.path.dirname(emulator),
                                 stdout=log_file, stderr=subprocess.STDOUT, start_new_session=True)
            self.agent.connect(port, timeout_s=60)
        else:
            self.agent.connect(port, timeout_s=5)
        status = self.agent.call("status")
        self.output(f"Connected to pj64-stadium on port {port}: {status.get('symbols')}")
        if self.lines:
            self.output(f"Line table: {len(self.lines.functions)} functions")
        else:
            self.output("No line table (run tools/gen_line_table.py): breakpoints stop at function entries.", "important")
        self.agent.try_call("ui.note", {"text": "VS Code debugger attached"})
        with self.state:
            self.running = not status.get("stopped", False)
            self.connected = True
        return None

    req_attach = req_launch

    def req_configurationDone(self, args):
        with self.state:
            if self.stop_on_entry and self.running:
                self.agent.call("emu.pause")
                self.running = False
                self.event("stopped", {"reason": "entry", "threadId": 1, "allThreadsStopped": True})
            elif not self.running:
                self.event("stopped", {"reason": "pause", "threadId": 1, "allThreadsStopped": True})
        return None

    def req_disconnect(self, args):
        with self.state:
            self.connected = False
            for address in list(self.installed):
                self.agent.try_call("breakpoint.remove", {"address": address})
            self.installed.clear()
            self.clear_temp()
            status = self.agent.try_call("status") or {}
            if status.get("stopped"):
                self.agent.try_call("emu.resume")
            self.agent.try_call("ui.note", {"text": "VS Code debugger detached"})
        return None

    # --- Breakpoints ---

    def install(self, address):
        if address in self.installed:
            self.installed[address] += 1
        else:
            self.agent.call("breakpoint.add", {"address": address})
            self.installed[address] = 1

    def uninstall(self, address):
        if address not in self.installed:
            return
        self.installed[address] -= 1
        if self.installed[address] == 0:
            del self.installed[address]
            if not (self.temp_bp and self.temp_bp[0] == address):
                self.agent.try_call("breakpoint.remove", {"address": address})

    def resolve(self, bp):
        """Look up the runtime address of bp['function'] (None if not loaded)."""
        symbol = self.agent.try_call("symbols.lookup", {"name": bp["function"]})
        if symbol is None:
            bp["message"] = f"{bp['function']} is not in the emulator's symbol table"
            return None
        if symbol.get("runtime") is None:
            bp["message"] = f"{bp['function']}: fragment {symbol.get('fragment')} is not loaded; set when it loads"
            return None
        address = parse_hex(symbol["runtime"]) + bp.get("offset", 0)
        where = f"{bp['function']}+0x{bp['offset']:X}" if bp.get("offset") else f"entry of {bp['function']}"
        bp["message"] = f"Stops at {where} (0x{address:08X})"
        return address

    def dap_bp(self, bp, source=None):
        out = {"id": bp["id"], "verified": bp["address"] is not None, "message": bp["message"]}
        if bp.get("line"):
            out["line"] = bp["line"]
        if source:
            out["source"] = source
        if bp["address"] is not None:
            out["instructionReference"] = f"0x{bp['address']:08X}"
        return out

    def replace_bps(self, key, specs):
        """Install a new set of breakpoints under `key`, removing the old set."""
        for bp in self.source_bps.get(key, []):
            if bp["address"] is not None:
                self.uninstall(bp["address"])
        bps = []
        for spec in specs:
            bp = dict(spec, id=self.next_bp_id, address=None)
            self.next_bp_id += 1
            if bp.get("function"):
                bp["address"] = self.resolve(bp)
            elif bp.get("fixed") is not None:
                bp["address"] = bp["fixed"]
                bp["message"] = f"Stops at 0x{bp['fixed']:08X}"
            if bp["address"] is not None:
                try:
                    self.install(bp["address"])
                except AgentError as e:
                    bp["message"] = str(e)
                    bp["address"] = None
            bps.append(bp)
        self.source_bps[key] = bps
        return bps

    def req_setBreakpoints(self, args):
        source = args.get("source", {})
        path = os.path.realpath(source.get("path", ""))
        specs = []
        for requested in args.get("breakpoints", []):
            name, first = self.index.function_at(path, requested["line"])
            if name is None:
                specs.append({"line": requested["line"], "function": None,
                              "message": "Not inside a function body"})
                continue
            last = self.index.by_name.get(name, (None, first, first))[2]
            found = self.lines.breakpoint_at(path, max(requested["line"], first), name, last) if self.lines else None
            if found:
                specs.append({"line": found[0], "function": name, "offset": found[1]})
            else:
                specs.append({"line": first, "function": name, "offset": 0})
        with self.state:
            bps = self.replace_bps(path, specs)
        return {"breakpoints": [self.dap_bp(bp) for bp in bps]}

    def req_setFunctionBreakpoints(self, args):
        specs = []
        for requested in args.get("breakpoints", []):
            name = requested["name"].strip()
            fixed = None
            if re.fullmatch(r"(0x)?[0-9A-Fa-f]{8}", name):
                fixed, name = int(name, 16), None
            specs.append({"function": name, "fixed": fixed})
        with self.state:
            bps = self.replace_bps("<function>", specs)
        return {"breakpoints": [self.dap_bp(bp, self.source_for(bp.get("function"))) for bp in bps]}

    def req_setInstructionBreakpoints(self, args):
        specs = []
        for requested in args.get("breakpoints", []):
            address = parse_hex(requested["instructionReference"]) + int(requested.get("offset", 0))
            specs.append({"function": None, "fixed": address})
        with self.state:
            bps = self.replace_bps("<instruction>", specs)
        return {"breakpoints": [self.dap_bp(bp) for bp in bps]}

    def req_setExceptionBreakpoints(self, args):
        return {"breakpoints": []}

    def refresh_fragment_bps(self):
        """Re-resolve function breakpoints whose fragment may have (re)loaded or moved."""
        for key, bps in self.source_bps.items():
            for bp in bps:
                if not bp.get("function"):
                    continue
                address = self.resolve(bp)
                if address == bp["address"]:
                    continue
                if bp["address"] is not None:
                    self.uninstall(bp["address"])
                bp["address"] = address
                if address is not None:
                    try:
                        self.install(address)
                    except AgentError as e:
                        bp["message"] = str(e)
                        bp["address"] = None
                self.event("breakpoint", {"reason": "changed", "breakpoint": self.dap_bp(bp)})

    # --- Run control ---

    def poll_loop(self):
        while True:
            time.sleep(0.02)
            with self.state:
                if not self.connected:
                    continue
                try:
                    if self.running:
                        self.poll_running()
                    else:
                        self.poll_stopped()
                except AgentError as e:
                    if "closed" in str(e):
                        self.connected = False
                        self.output("Emulator closed the agent connection.", "important")
                        self.event("terminated")
                except (OSError, ValueError) as e:
                    log("poll failed:", e)
            if self.connected and not self.running:
                time.sleep(0.3)

    def poll_running(self):
        try:
            stop = self.agent.call("emu.wait_break", {"timeout_ms": POLL_BREAK_MS})
        except AgentError as e:
            if "timeout" not in str(e):
                raise
            if time.time() - self.last_refresh > FRAGMENT_REFRESH_S:
                self.last_refresh = time.time()
                self.refresh_fragment_bps()
            return
        self.on_stop(stop)

    def poll_stopped(self):
        # The emulator's own debugger UI can resume; follow it.
        status = self.agent.call("status")
        if not status.get("stopped"):
            self.running = True
            self.clear_temp()
            self.event("continued", {"threadId": 1, "allThreadsContinued": True})

    def on_stop(self, stop, reason=None):
        self.running = False
        self.last_stop = stop
        self.frames_cache = None
        pc = parse_hex(stop["address"])
        body = {"threadId": 1, "allThreadsStopped": True}
        if reason:
            body["reason"] = reason
        elif self.temp_bp and self.temp_bp[0] == pc:
            body["reason"] = "step"
        elif pc in self.installed:
            body["reason"] = "breakpoint"
            body["hitBreakpointIds"] = [bp["id"] for bps in self.source_bps.values() for bp in bps if bp["address"] == pc]
        elif stop.get("reason") in ("read", "write"):
            body["reason"] = "data breakpoint"
            body["description"] = f"{stop['reason']} of {stop.get('access', {}).get('symbol') or stop.get('access', {}).get('address')}"
        else:
            body["reason"] = "pause"
        self.clear_temp()
        self.event("stopped", body)

    def clear_temp(self):
        if self.temp_bp:
            address, user_owned = self.temp_bp
            if not user_owned:
                self.agent.try_call("breakpoint.remove", {"address": address})
            self.temp_bp = None

    def set_temp(self, address):
        self.clear_temp()
        user_owned = address in self.installed
        if not user_owned:
            self.agent.call("breakpoint.add", {"address": address})
        self.temp_bp = (address, user_owned)

    def run_to(self, address):
        """Resume until `address`; the poller reports the stop as a step."""
        self.set_temp(address)
        self.resume()

    def run_over(self, address):
        """Resume until `address` and wait briefly. Returns the stop, or None when
        execution is still going (the poller then reports the stop later)."""
        self.set_temp(address)
        self.agent.call("emu.resume")
        self.code_cache.clear()
        try:
            stop = self.agent.call("emu.wait_break", {"timeout_ms": RUN_OVER_WAIT_MS})
        except AgentError as e:
            if "timeout" not in str(e):
                raise
            self.running = True
            self.event("continued", {"threadId": 1, "allThreadsContinued": True})
            return None
        if parse_hex(stop["address"]) != address:
            self.on_stop(stop)  # a user breakpoint or manual pause came first
            return None
        self.clear_temp()
        return stop

    def resume(self):
        self.agent.call("emu.resume")
        self.running = True
        self.code_cache.clear()
        self.frames_cache = None
        self.event("continued", {"threadId": 1, "allThreadsContinued": True})

    def req_continue(self, args):
        with self.state:
            self.clear_temp()
            self.resume()
        return {"allThreadsContinued": True}

    def req_pause(self, args):
        with self.state:
            if self.running:
                self.on_stop(self.agent.call("emu.pause"), "pause")
        return None

    def require_stopped(self):
        if self.running:
            raise AgentError("the emulator is running")

    # --- Code reading and stepping ---

    def locate(self, stop):
        """(pc, function, offset, function start) for a stop/describe result."""
        pc = parse_hex(stop["address"])
        function, offset = symbol_function(stop.get("symbol"))
        return pc, function, offset, pc - offset

    def function_size(self, function, start, at_least):
        if self.lines and function in self.lines.functions:
            return self.lines.functions[function]["size"]
        symbol = self.agent.try_call("symbols.lookup", {"name": function}) if function else None
        if symbol and symbol.get("size"):
            return int(symbol["size"])
        return at_least

    def word_at(self, function, start, offset):
        """Instruction word at start+offset, reading the whole function once per stop."""
        code = self.code_cache.get(start)
        if code is None or offset + 4 > len(code):
            size = max(self.function_size(function, start, offset + 4), offset + 4)
            size = min((size + 3) & ~3, 0x10000)
            try:
                code = bytes.fromhex(self.agent.call("memory.read", {"address": start, "length": size})["hex"])
            except AgentError:
                code = bytes.fromhex(self.agent.call("memory.read", {"address": start + offset, "length": 4})["hex"])
                return int.from_bytes(code, "big")
            self.code_cache[start] = code
        return int.from_bytes(code[offset:offset + 4], "big")

    @staticmethod
    def is_call(word):
        return word >> 26 == 3 or (word >> 26 == 0 and word & 0x3F == 9)  # JAL, JALR

    def has_lines(self, function):
        return bool(self.lines and function in self.lines.functions)

    def line_of(self, function, offset):
        return self.lines.location(function, offset) if self.lines else None

    def step_instruction(self):
        stop = self.agent.call("emu.step", {"count": 1})
        self.code_cache.clear()
        self.on_stop(stop, "step")

    def step_line(self, into):
        """Step until the source line changes. Returns without an event when a
        run-over is still executing (the poller reports it)."""
        stop = self.last_stop or self.agent.call("emu.pause")
        pc, function, offset, start = self.locate(stop)
        if not self.has_lines(function):
            # No source here: step out to the caller instead.
            frames = self.unwind()
            if len(frames) > 1:
                self.run_to(frames[1]["pc"])
            else:
                self.step_instruction()
            return
        origin = (function, self.line_of(function, offset))
        for _ in range(MAX_LINE_STEPS):
            word = self.word_at(function, start, offset)
            if self.is_call(word) and not into:
                stop = self.run_over(pc + 8)
                if stop is None:
                    return
            else:
                previous_pc = pc
                # The instruction before pc, when pc is a delay slot, decides how a jump left the function.
                branch = self.word_at(function, start, offset - 4) if offset >= 4 else 0
                stop = self.agent.call("emu.step", {"count": 1})
                _, new_function, _, _ = self.locate(stop)
                if new_function != function and not self.has_lines(new_function):
                    if branch == 0x03E00008:
                        break  # returned (jr ra) to a caller without source
                    if self.is_call(branch):
                        # Stepped into code without source: run to the call's return address.
                        stop = self.run_over(previous_pc + 4)
                    else:
                        # Exception or interrupt: run to the instruction it interrupted.
                        stop = self.run_over(previous_pc)
                    if stop is None:
                        return
            pc, function, offset, start = self.locate(stop)
            here = (function, self.line_of(function, offset))
            if here[0] != origin[0] and self.has_lines(function):
                break  # entered a callee (step in) or returned to the caller
            if here != origin and self.lines.is_line_start(function, offset):
                break
        self.code_cache.clear()
        self.on_stop(stop, "step")

    def req_stepIn(self, args):
        with self.state:
            self.require_stopped()
            if args.get("granularity") == "instruction":
                self.step_instruction()
            else:
                self.step_line(into=True)
        return None

    def req_next(self, args):
        with self.state:
            self.require_stopped()
            if args.get("granularity") == "instruction":
                stop = self.last_stop or self.agent.call("emu.pause")
                pc, function, offset, start = self.locate(stop)
                if self.is_call(self.word_at(function, start, offset)):
                    stop = self.run_over(pc + 8)
                    if stop is not None:
                        self.on_stop(stop, "step")
                else:
                    self.step_instruction()
            else:
                self.step_line(into=False)
        return None

    def req_stepOut(self, args):
        with self.state:
            self.require_stopped()
            frames = self.unwind()
            if len(frames) < 2:
                raise AgentError("no caller frame")
            self.run_to(frames[1]["pc"])
        return None

    # --- Call stack ---

    def unwind(self):
        """Frames from IDO prologues: [{pc, symbol}], innermost first."""
        if self.frames_cache is not None:
            return self.frames_cache
        regs = self.agent.call("cpu.registers")
        pc = parse_hex(regs["pc"]["address"])
        sp = parse_hex(regs["gpr"]["sp"]) & 0xFFFFFFFF
        ra = parse_hex(regs["gpr"]["ra"]) & 0xFFFFFFFF
        symbol = regs["pc"].get("symbol")
        frames = []
        for depth in range(MAX_FRAMES):
            frames.append({"pc": pc, "symbol": symbol})
            function, offset = symbol_function(symbol)
            if not function:
                break
            start = pc - offset
            frame_size, ra_slot = 0, None
            for at in range(0, min(offset, 0x200), 4):
                word = self.word_at(function, start, at)
                if word >> 16 == 0x27BD and word & 0x8000:  # addiu sp,sp,-N
                    frame_size = 0x10000 - (word & 0xFFFF)
                elif word >> 16 == 0xAFBF:  # sw ra,M(sp)
                    ra_slot = word & 0xFFFF
            current = self.word_at(function, start, offset)
            before = self.word_at(function, start, offset - 4) if offset >= 4 else 0
            if current == 0x03E00008 or before == 0x03E00008:
                # At `jr ra` or its delay slot the epilogue has restored sp and ra.
                frame_size, ra_slot = 0, None
            if ra_slot is not None:
                read = self.agent.try_call("memory.read", {"address": sp + ra_slot, "type": "u32"})
                if not read:
                    break
                ra = int(read["values"][0])
            elif depth > 0:
                break  # a caller's $ra is only known once saved
            sp += frame_size
            if ra < 0x80000000 or ra >= 0x90000000:
                break
            # Describe the call (ra - 8): ra itself can lie past the end of a function ending in a call.
            described = self.agent.try_call("symbols.describe", {"address": ra - 8, "code": True}) or {}
            symbol = described.get("symbol")
            pc = ra
            if symbol:
                name, call_offset = symbol_function(symbol)
                symbol = f"{name}+0x{call_offset + 8:X}"
        self.frames_cache = frames
        return frames

    def req_threads(self, args):
        return {"threads": [{"id": 1, "name": "VR4300"}]}

    def source_for(self, function):
        if not function or not self.index or function not in self.index.by_name:
            return None
        path = self.index.by_name[function][0]
        return {"name": os.path.basename(path), "path": path}

    def frame(self, frame_id, address, symbol, call_site=False):
        function, offset = symbol_function(symbol)
        frame = {
            "id": frame_id,
            "name": symbol or f"0x{address:08X}",
            "line": 0,
            "column": 0,
            "instructionPointerReference": f"0x{address:08X}",
        }
        # A caller frame's pc is the return address; its line is the call's (pc - 8).
        where = self.line_of(function, max(offset - 8, 0) if call_site else offset) if function else None
        if where:
            frame["source"] = {"name": os.path.basename(where[0]), "path": where[0]}
            frame["line"], frame["column"] = where[1], 1
        elif self.source_for(function):
            frame["source"] = self.source_for(function)
            frame["line"], frame["column"] = self.index.by_name[function][1], 1
        else:
            frame["presentationHint"] = "subtle"
        return frame

    def req_stackTrace(self, args):
        with self.state:
            frames = self.unwind()
        first = int(args.get("startFrame", 0))
        levels = int(args.get("levels", 0)) or len(frames)
        chosen = [self.frame(i, f["pc"], f["symbol"], i > 0) for i, f in enumerate(frames)][first:first + levels]
        return {"stackFrames": chosen, "totalFrames": len(frames)}

    def req_scopes(self, args):
        return {"scopes": [
            {"name": "Registers", "variablesReference": 1, "expensive": False},
            {"name": "FPU", "variablesReference": 2, "expensive": False},
        ]}

    @staticmethod
    def format_gpr(value):
        value = parse_hex(value)
        low = value & 0xFFFFFFFF
        sign_extended = (0xFFFFFFFF00000000 | low) if low & 0x80000000 else low
        return f"0x{low:08X}" if value == sign_extended else f"0x{value:016X}"

    def req_variables(self, args):
        ref = args.get("variablesReference")
        with self.state:
            regs = self.agent.call("cpu.registers")
        variables = []
        if ref == 1:
            pc = regs["pc"]
            variables.append({"name": "pc", "value": pc["address"] + (f"  {pc['symbol']}" if pc.get("symbol") else ""),
                              "variablesReference": 0, "memoryReference": pc["address"]})
            for name in GPR_NAMES:
                value = regs["gpr"][name]
                text = self.format_gpr(value)
                variables.append({"name": name, "value": text, "variablesReference": 0,
                                  "memoryReference": f"0x{parse_hex(value) & 0xFFFFFFFF:08X}"})
        elif ref == 2:
            fpr = regs.get("fpr", {})
            for i in range(32):
                entry = fpr.get(f"f{i}")
                if entry:
                    number = "nan/inf" if entry["float"] is None else f"{entry['float']:g}"
                    variables.append({"name": f"f{i}", "value": f"{number}  ({entry['word']})", "variablesReference": 0})
            if "fcr31" in regs:
                variables.append({"name": "fcr31", "value": regs["fcr31"], "variablesReference": 0})
        return {"variables": variables}

    def req_evaluate(self, args):
        expression = args.get("expression", "").strip()
        with self.state:
            regs = self.agent.call("cpu.registers")
            name = expression.lstrip("$")
            if name in regs["gpr"]:
                return {"result": self.format_gpr(regs["gpr"][name]), "variablesReference": 0}
            if name == "pc":
                return {"result": regs["pc"]["address"], "variablesReference": 0}
            # A symbol, hex address or Symbol+0x10: read the u32 stored there.
            try:
                read = self.agent.call("memory.read", {"address": expression, "type": "u32"})
            except AgentError as e:
                if args.get("context") == "hover":
                    raise AgentError("")
                raise
        value = int(read["values"][0])
        where = read.get("symbol") or read["address"]
        return {"result": f"0x{value:08X}  (u32 at {read['address']} {where})", "variablesReference": 0,
                "memoryReference": read["address"]}

    def req_readMemory(self, args):
        address = parse_hex(args["memoryReference"]) + int(args.get("offset", 0))
        count = min(int(args.get("count", 0)), 0x10000)
        if count == 0:
            return {"address": f"0x{address:08X}", "data": ""}
        with self.state:
            try:
                read = self.agent.call("memory.read", {"address": address, "length": count})
            except AgentError:
                return {"address": f"0x{address:08X}", "unreadableBytes": count}
        data = bytes.fromhex(read["hex"])
        return {"address": f"0x{address:08X}", "data": base64.b64encode(data).decode("ascii")}

    def req_disassemble(self, args):
        base = parse_hex(args["memoryReference"]) + int(args.get("offset", 0))
        start = (base + 4 * int(args.get("instructionOffset", 0))) & 0xFFFFFFFC
        count = int(args.get("instructionCount", 16))
        instructions = []
        address = start
        with self.state:
            while len(instructions) < count:
                chunk = min(count - len(instructions), 1024)
                lines = self.agent.try_call("disasm", {"address": address, "count": chunk}) or []
                for line in lines:
                    function, offset = symbol_function(line.get("symbol"))
                    entry = {"address": line["address"], "instructionBytes": line["word"][2:], "instruction": line["text"]}
                    if line.get("target", {}).get("symbol"):
                        entry["instruction"] += "  <" + line["target"]["symbol"] + ">"
                    if function:
                        entry["symbol"] = function if offset == 0 else f"{function}+0x{offset:X}"
                        where = self.line_of(function, offset)
                        if where:
                            entry["location"] = {"name": os.path.basename(where[0]), "path": where[0]}
                            entry["line"] = where[1]
                    instructions.append(entry)
                address += 4 * len(lines)
                if len(lines) < chunk:  # unmapped: pad so VS Code gets the count it asked for
                    while len(instructions) < count:
                        instructions.append({"address": f"0x{address:08X}", "instruction": "??", "presentationHint": "invalid"})
                        address += 4
        return {"instructions": instructions}


def main():
    try:
        Adapter().run()
    except Exception:
        import traceback
        traceback.print_exc(file=sys.stderr)
        sys.exit(1)


if __name__ == "__main__":
    main()
