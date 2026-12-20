#!/usr/bin/env python3
"""
PJ64 Debug Adapter for VS Code
Bridges VS Code's Debug Adapter Protocol (DAP) to PJ64's JSON-RPC debug protocol
"""

import json
import socket
import threading
import sys
import time
from typing import Dict, Any, List, Optional

class PJ64Connection:
    """Manages connection to PJ64 emulator on port 9123"""
    
    def __init__(self, host: str = "127.0.0.1", port: int = 9123):
        self.host = host
        self.port = port
        self.sock = None
        self.msg_id = 0
        self.lock = threading.Lock()
        
    def connect(self) -> bool:
        try:
            self.sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
            self.sock.connect((self.host, self.port))
            self.sock.settimeout(5)
            return True
        except Exception as e:
            print(f"Failed to connect to PJ64: {e}", file=sys.stderr)
            return False
    
    def disconnect(self):
        if self.sock:
            self.sock.close()
            self.sock = None
    
    def send_command(self, method: str, params: Dict = None) -> Dict:
        """Send a command to PJ64 and get response"""
        if not self.sock:
            return {"error": "Not connected"}
        
        with self.lock:
            self.msg_id += 1
            cmd = {
                "method": method,
                "id": self.msg_id
            }
            if params:
                cmd["params"] = params
            
            try:
                self.sock.send(json.dumps(cmd).encode() + b'\n')
                time.sleep(0.1)
                response = self.sock.recv(16384)
                if response:
                    return json.loads(response.decode())
                return {}
            except Exception as e:
                return {"error": str(e)}


class PJ64DebugAdapter:
    """VS Code Debug Adapter Protocol implementation for PJ64"""
    
    def __init__(self):
        self.pj64 = PJ64Connection()
        self.breakpoints: Dict[str, List[int]] = {}  # file -> list of line numbers
        self.threads: Dict[int, Dict] = {}
        self.paused = False
        self.current_thread = 1
        self.seq = 0
        
    def send_response(self, response_type: str, request_seq: int, success: bool = True, 
                      body: Dict = None, error: str = None):
        """Send a DAP response"""
        self.seq += 1
        resp = {
            "type": "response",
            "seq": self.seq,
            "command": response_type,
            "request_seq": request_seq,
            "success": success
        }
        if body:
            resp["body"] = body
        if error:
            resp["message"] = error
        self._output_response(resp)
    
    def send_event(self, event_type: str, body: Dict = None):
        """Send a DAP event"""
        self.seq += 1
        event = {
            "type": "event",
            "seq": self.seq,
            "event": event_type
        }
        if body:
            event["body"] = body
        self._output_response(event)
    
    def _output_response(self, msg: Dict):
        """Output DAP message to stdout (VS Code reads this)"""
        json_str = json.dumps(msg)
        # DAP protocol requires Content-Length header
        output = f"Content-Length: {len(json_str)}\r\n\r\n{json_str}"
        sys.stdout.write(output)
        sys.stdout.flush()
    
    def handle_initialize(self, request_seq: int, args: Dict):
        """Handle initialize request"""
        capabilities = {
            "supportsConfigurationDoneRequest": True,
            "supportsFunctionBreakpoints": False,
            "supportsConditionalBreakpoints": False,
            "supportsHitConditionalBreakpoints": False,
            "supportsEvaluateForHovers": True,
            "supportsStepBack": False,
            "supportsSetVariable": False,
            "supportsRestartFrame": False,
            "supportsGotoTargetsRequest": False,
            "supportsStepInTargetsRequest": False,
            "supportsCompletionsRequest": False,
            "supportsModulesRequest": False,
            "supportedChecksumAlgorithms": [],
            "supportsRestartRequest": False,
            "supportsExceptionOptions": False,
            "supportsValueFormattingOptions": False,
            "supportsExceptionInfoRequest": False,
            "supportTerminateDebuggee": False,
            "supportsDelayedStackTraceLoading": False,
            "supportsLoadedSourcesRequest": False,
            "supportsLogPoints": False,
            "supportsTerminateThreadsRequest": False,
            "supportsSetExpression": False,
            "supportsTerminate": False,
            "supportsDataBreakpoints": False,
            "supportsReadMemoryRequest": False,
            "supportsWriteMemoryRequest": False,
            "supportsDisassemble": True,
        }
        self.send_response("initialize", request_seq, body=capabilities)
        self.send_event("initialized")
    
    def handle_launch(self, request_seq: int, args: Dict):
        """Handle launch request (connect to emulator)"""
        if not self.pj64.connect():
            self.send_response("launch", request_seq, False, error="Could not connect to PJ64 on port 9123")
            return
        
        # Get initial emulator state
        status = self.pj64.send_command("status")
        if status and "result" in status:
            self.paused = not status["result"].get("running", True)
        
        self.send_response("launch", request_seq)
    
    def handle_set_breakpoints(self, request_seq: int, args: Dict):
        """Handle setBreakpoints request"""
        source = args.get("source", {}).get("path", "")
        lines = [bp.get("line", 0) for bp in args.get("breakpoints", [])]
        
        self.breakpoints[source] = lines
        
        # For now, we can't map source lines to emulator addresses without symbol info
        # In a real implementation, you'd use DWARF debug info or symbol files
        
        breakpoints_set = [{"verified": False, "line": line} for line in lines]
        self.send_response("setBreakpoints", request_seq, body={"breakpoints": breakpoints_set})
    
    def handle_threads(self, request_seq: int, args: Dict):
        """Handle threads request"""
        # N64 runs single-threaded from debugger perspective
        threads = [{"id": self.current_thread, "name": "Main CPU"}]
        self.send_response("threads", request_seq, body={"threads": threads})
    
    def handle_stack_trace(self, request_seq: int, args: Dict):
        """Handle stackTrace request"""
        thread_id = args.get("threadId", 1)
        
        # Get current PC and read stack
        regs = self.pj64.send_command("cpu.registers")
        if not regs or "result" not in regs:
            self.send_response("stackTrace", request_seq, body={"stackFrames": []})
            return
        
        result = regs["result"]
        pc_info = result.get("pc", {})
        pc_addr = pc_info.get("address", "0x00000000")
        pc_symbol = pc_info.get("symbol", "unknown")
        
        # Return current function as single stack frame
        frame = {
            "id": 0,
            "name": pc_symbol,
            "source": {"path": "", "sourceReference": 0},
            "line": 0,
            "column": 0,
            "moduleId": 0,
            "presentationHint": "normal",
            "canRestart": False
        }
        
        self.send_response("stackTrace", request_seq, body={
            "stackFrames": [frame],
            "totalFrames": 1
        })
    
    def handle_scopes(self, request_seq: int, args: Dict):
        """Handle scopes request (for variables)"""
        frame_id = args.get("frameId", 0)
        
        scopes = [
            {
                "name": "CPU Registers",
                "variablesReference": 1,
                "expensive": False,
                "namedVariables": 32
            },
            {
                "name": "Memory",
                "variablesReference": 2,
                "expensive": True,
                "namedVariables": 0
            }
        ]
        
        self.send_response("scopes", request_seq, body={"scopes": scopes})
    
    def handle_variables(self, request_seq: int, args: Dict):
        """Handle variables request (read registers/memory)"""
        var_ref = args.get("variablesReference", 0)
        
        variables = []
        
        if var_ref == 1:  # CPU Registers
            regs = self.pj64.send_command("cpu.registers")
            if regs and "result" in regs:
                gpr = regs["result"].get("gpr", {})
                for name, value in gpr.items():
                    # Format as hex
                    val_int = int(value, 16) if isinstance(value, str) else value
                    variables.append({
                        "name": name,
                        "value": f"0x{val_int:016X}",
                        "type": "u64",
                        "variablesReference": 0
                    })
        
        elif var_ref == 2:  # Memory
            # Could add memory inspection here
            pass
        
        self.send_response("variables", request_seq, body={"variables": variables})
    
    def handle_continue(self, request_seq: int, args: Dict):
        """Handle continue request (resume execution)"""
        result = self.pj64.send_command("emu.resume")
        
        if result and result.get("ok"):
            self.paused = False
            self.send_response("continue", request_seq, body={"allThreadsContinued": True})
            self.send_event("continued", {"threadId": self.current_thread})
        else:
            self.send_response("continue", request_seq, False, error="Failed to resume")
    
    def handle_pause(self, request_seq: int, args: Dict):
        """Handle pause request (pause execution)"""
        result = self.pj64.send_command("emu.pause")
        
        if result and result.get("ok"):
            self.paused = True
            self.send_response("pause", request_seq)
            self.send_event("stopped", {
                "reason": "pause",
                "threadId": self.current_thread,
                "allThreadsStopped": True
            })
        else:
            self.send_response("pause", request_seq, False, error="Failed to pause")
    
    def handle_next(self, request_seq: int, args: Dict):
        """Handle next request (step over)"""
        # PJ64 doesn't have native step-over, only step-into
        # For now, just do single step
        result = self.pj64.send_command("cpu.step", {"count": 1})
        
        if result and result.get("ok"):
            self.send_response("next", request_seq)
            # Send stopped event
            self.send_event("stopped", {
                "reason": "step",
                "threadId": self.current_thread,
                "allThreadsStopped": True
            })
        else:
            self.send_response("next", request_seq, False, error="Step failed")
    
    def handle_step_in(self, request_seq: int, args: Dict):
        """Handle stepIn request"""
        result = self.pj64.send_command("cpu.step", {"count": 1})
        
        if result and result.get("ok"):
            self.send_response("stepIn", request_seq)
            self.send_event("stopped", {
                "reason": "step",
                "threadId": self.current_thread,
                "allThreadsStopped": True
            })
        else:
            self.send_response("stepIn", request_seq, False, error="Step failed")
    
    def handle_disconnect(self, request_seq: int, args: Dict):
        """Handle disconnect request"""
        self.pj64.disconnect()
        self.send_response("disconnect", request_seq)
    
    def handle_disassemble(self, request_seq: int, args: Dict):
        """Handle disassemble request"""
        address = int(args.get("memoryReference", "0x80000000"), 16)
        instruction_count = args.get("instructionCount", 10)
        
        result = self.pj64.send_command("disasm", {
            "address": address,
            "count": instruction_count
        })
        
        instructions = []
        if result and "result" in result:
            for instr in result["result"]:
                instructions.append({
                    "address": instr.get("address", "0x00000000"),
                    "instruction": f"{instr.get('mnemonic', '?')} {instr.get('operands', '')}",
                    "symbol": instr.get("symbol", "")
                })
        
        self.send_response("disassemble", request_seq, body={"instructions": instructions})
    
    def handle_evaluate(self, request_seq: int, args: Dict):
        """Handle evaluate request (inspect values)"""
        expression = args.get("expression", "")
        frame_id = args.get("frameId", 0)
        context = args.get("context", "watch")
        
        result = {"value": "unknown", "type": "unknown", "variablesReference": 0}
        
        # Try to parse as register name
        regs = self.pj64.send_command("cpu.registers")
        if regs and "result" in regs:
            gpr = regs["result"].get("gpr", {})
            if expression in gpr:
                val = int(gpr[expression], 16) if isinstance(gpr[expression], str) else gpr[expression]
                result = {
                    "value": f"0x{val:016X}",
                    "type": "u64",
                    "variablesReference": 0
                }
            elif expression.startswith("0x"):
                # Try to parse as address and read memory
                try:
                    addr = int(expression, 16)
                    mem = self.pj64.send_command("memory.read", {"address": addr, "size": 4})
                    if mem and "result" in mem:
                        val = mem["result"]["values"][0] if mem["result"]["values"] else 0
                        result = {
                            "value": f"0x{val:08X}",
                            "type": "memory",
                            "variablesReference": 0
                        }
                except:
                    pass
        
        self.send_response("evaluate", request_seq, body=result)
    
    def run(self):
        """Main loop - read DAP requests from stdin"""
        self.send_event("initialized")
        
        buffer = ""
        while True:
            try:
                line = sys.stdin.readline()
                if not line:
                    break
                
                buffer += line
                
                # DAP uses Content-Length header
                if "\r\n\r\n" in buffer:
                    header_end = buffer.index("\r\n\r\n")
                    headers = buffer[:header_end]
                    content_start = header_end + 4
                    
                    # Parse Content-Length
                    for header_line in headers.split("\r\n"):
                        if header_line.startswith("Content-Length:"):
                            content_length = int(header_line.split(":")[1].strip())
                            break
                    
                    # Check if we have the full message
                    if len(buffer) >= content_start + content_length:
                        message_text = buffer[content_start:content_start + content_length]
                        buffer = buffer[content_start + content_length:]
                        
                        try:
                            message = json.loads(message_text)
                            self.handle_message(message)
                        except json.JSONDecodeError as e:
                            print(f"JSON decode error: {e}", file=sys.stderr)
            except EOFError:
                break
            except Exception as e:
                print(f"Error in debug adapter: {e}", file=sys.stderr)
                break
    
    def handle_message(self, message: Dict):
        """Route incoming DAP requests to handlers"""
        msg_type = message.get("type", "")
        command = message.get("command", "")
        seq = message.get("seq", 0)
        args = message.get("arguments", {})
        
        if msg_type != "request":
            return
        
        handlers = {
            "initialize": self.handle_initialize,
            "launch": self.handle_launch,
            "setBreakpoints": self.handle_set_breakpoints,
            "threads": self.handle_threads,
            "stackTrace": self.handle_stack_trace,
            "scopes": self.handle_scopes,
            "variables": self.handle_variables,
            "continue": self.handle_continue,
            "pause": self.handle_pause,
            "next": self.handle_next,
            "stepIn": self.handle_step_in,
            "disassemble": self.handle_disassemble,
            "evaluate": self.handle_evaluate,
            "disconnect": self.handle_disconnect,
            "configurationDone": lambda seq, args: self.send_response("configurationDone", seq),
        }
        
        handler = handlers.get(command)
        if handler:
            try:
                handler(seq, args)
            except Exception as e:
                self.send_response(command, seq, False, error=str(e))
        else:
            self.send_response(command, seq, False, error=f"Unknown command: {command}")


if __name__ == "__main__":
    adapter = PJ64DebugAdapter()
    adapter.run()
