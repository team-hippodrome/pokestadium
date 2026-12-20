#!/usr/bin/env python3
"""
PJ64 Debug Server for VS Code
Listens on port 5678 and bridges VS Code DAP to PJ64 JSON-RPC
"""

import json
import socket
import threading
import sys
import time
from typing import Dict, Any

class PJ64Connection:
    """Manages connection to PJ64 emulator"""
    
    def __init__(self):
        self.sock = None
        self.msg_id = 0
    
    def connect(self, host="127.0.0.1", port=9123):
        try:
            self.sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
            self.sock.connect((host, port))
            self.sock.settimeout(2)
            return True
        except:
            return False
    
    def send_command(self, method: str, params: Dict = None) -> Dict:
        if not self.sock:
            return {}
        
        self.msg_id += 1
        cmd = {"method": method, "id": self.msg_id}
        if params:
            cmd["params"] = params
        
        try:
            self.sock.send(json.dumps(cmd).encode() + b'\n')
            time.sleep(0.05)
            response = self.sock.recv(16384)
            if response:
                return json.loads(response.decode())
        except:
            pass
        return {}


class DebugServer:
    """VS Code Debug Adapter Protocol server"""
    
    def __init__(self, port=5678):
        self.port = port
        self.pj64 = PJ64Connection()
        self.clients = []
        self.seq = 0
    
    def start(self):
        """Start listening for VS Code connections"""
        server = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        server.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        server.bind(("127.0.0.1", self.port))
        server.listen(1)
        
        print(f"[Server] Listening on port {self.port} for VS Code...")
        print(f"[Server] Waiting for PJ64 connection on port 9123...")
        
        if not self.pj64.connect():
            print("[ERROR] Could not connect to PJ64 on port 9123!")
            print("[ERROR] Make sure PJ64 is running with debugger enabled")
            server.close()
            return
        
        print("[Server] Connected to PJ64!")
        
        try:
            while True:
                client_sock, addr = server.accept()
                print(f"[Server] VS Code connected from {addr}")
                thread = threading.Thread(target=self.handle_client, args=(client_sock,))
                thread.daemon = True
                thread.start()
        except KeyboardInterrupt:
            print("\n[Server] Shutting down...")
        finally:
            server.close()
    
    def handle_client(self, client_sock):
        """Handle VS Code client connection"""
        try:
            buffer = ""
            while True:
                data = client_sock.recv(4096)
                if not data:
                    break
                
                buffer += data.decode()
                
                # Process complete DAP messages
                while "\r\n\r\n" in buffer:
                    header_end = buffer.index("\r\n\r\n")
                    headers = buffer[:header_end]
                    content_start = header_end + 4
                    
                    content_length = 0
                    for line in headers.split("\r\n"):
                        if line.startswith("Content-Length:"):
                            content_length = int(line.split(":")[1].strip())
                    
                    if len(buffer) >= content_start + content_length:
                        message_text = buffer[content_start:content_start + content_length]
                        buffer = buffer[content_start + content_length:]
                        
                        try:
                            message = json.loads(message_text)
                            response = self.handle_message(message)
                            if response:
                                self.send_to_client(client_sock, response)
                        except:
                            pass
        finally:
            client_sock.close()
            print("[Server] VS Code disconnected")
    
    def handle_message(self, msg: Dict) -> Dict:
        """Handle DAP message from VS Code"""
        cmd = msg.get("command", "")
        seq = msg.get("seq", 0)
        args = msg.get("arguments", {})
        
        if cmd == "initialize":
            return self.response(seq, "initialize", {
                "supportsConfigurationDoneRequest": True,
                "supportsEvaluateForHovers": True,
                "supportsStepBack": False,
                "supportsRestartFrame": False,
                "supportsRestartRequest": False,
                "supportsExceptionInfoRequest": False,
                "supportsValueFormattingOptions": True,
                "supportsHitConditionalBreakpoints": False,
                "supportsConditionalBreakpoints": False,
                "supportsFunctionBreakpoints": False,
                "supportsDisassemble": True,
            })
        
        elif cmd == "launch":
            status = self.pj64.send_command("status")
            if status and "result" in status:
                return self.response(seq, "launch", {})
            return self.error_response(seq, "launch", "PJ64 not responding")
        
        elif cmd == "threads":
            return self.response(seq, "threads", {
                "threads": [{"id": 1, "name": "CPU"}]
            })
        
        elif cmd == "stackTrace":
            regs = self.pj64.send_command("cpu.registers")
            if regs and "result" in regs:
                pc = regs["result"].get("pc", {})
                frame = {
                    "id": 0,
                    "name": pc.get("symbol", "unknown"),
                    "source": {"path": "", "sourceReference": 0},
                    "line": 0,
                    "column": 0
                }
                return self.response(seq, "stackTrace", {
                    "stackFrames": [frame],
                    "totalFrames": 1
                })
            return self.response(seq, "stackTrace", {"stackFrames": []})
        
        elif cmd == "scopes":
            return self.response(seq, "scopes", {
                "scopes": [
                    {"name": "CPU Registers", "variablesReference": 1, "expensive": False},
                    {"name": "Memory", "variablesReference": 2, "expensive": True}
                ]
            })
        
        elif cmd == "variables":
            var_ref = args.get("variablesReference", 0)
            variables = []
            
            if var_ref == 1:  # Registers
                regs = self.pj64.send_command("cpu.registers")
                if regs and "result" in regs:
                    gpr = regs["result"].get("gpr", {})
                    for name, value in sorted(gpr.items()):
                        val = int(value, 16) if isinstance(value, str) else value
                        variables.append({
                            "name": name,
                            "value": f"0x{val:016X}",
                            "type": "u64"
                        })
            
            return self.response(seq, "variables", {"variables": variables})
        
        elif cmd == "continue":
            self.pj64.send_command("emu.resume")
            self.send_event(1, "continued", {"threadId": 1})
            return self.response(seq, "continue", {"allThreadsContinued": True})
        
        elif cmd == "pause":
            self.pj64.send_command("emu.pause")
            self.send_event(1, "stopped", {"reason": "pause", "threadId": 1})
            return self.response(seq, "pause", {})
        
        elif cmd == "stepIn" or cmd == "next":
            self.pj64.send_command("cpu.step", {"count": 1})
            self.send_event(1, "stopped", {"reason": "step", "threadId": 1})
            return self.response(seq, cmd, {})
        
        elif cmd == "evaluate":
            expr = args.get("expression", "")
            regs = self.pj64.send_command("cpu.registers")
            value = "unknown"
            
            if regs and "result" in regs:
                gpr = regs["result"].get("gpr", {})
                if expr in gpr:
                    val = int(gpr[expr], 16) if isinstance(gpr[expr], str) else gpr[expr]
                    value = f"0x{val:016X}"
            
            return self.response(seq, "evaluate", {
                "result": value,
                "type": "u64"
            })
        
        elif cmd == "configurationDone":
            return self.response(seq, "configurationDone", {})
        
        elif cmd == "disconnect":
            return self.response(seq, "disconnect", {})
        
        return {}
    
    def response(self, seq: int, cmd: str, body: Dict = None) -> Dict:
        self.seq += 1
        resp = {
            "type": "response",
            "seq": self.seq,
            "command": cmd,
            "request_seq": seq,
            "success": True
        }
        if body:
            resp["body"] = body
        return resp
    
    def error_response(self, seq: int, cmd: str, error: str) -> Dict:
        self.seq += 1
        return {
            "type": "response",
            "seq": self.seq,
            "command": cmd,
            "request_seq": seq,
            "success": False,
            "message": error
        }
    
    def send_event(self, seq: int, event: str, body: Dict = None) -> Dict:
        self.seq += 1
        evt = {
            "type": "event",
            "seq": self.seq,
            "event": event
        }
        if body:
            evt["body"] = body
        return evt
    
    def send_to_client(self, sock, msg: Dict):
        """Send DAP message to VS Code"""
        json_str = json.dumps(msg)
        header = f"Content-Length: {len(json_str)}\r\n\r\n"
        sock.send(header.encode() + json_str.encode())


if __name__ == "__main__":
    server = DebugServer(port=5678)
    server.start()
