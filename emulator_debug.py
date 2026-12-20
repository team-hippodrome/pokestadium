#!/usr/bin/env python3
"""
PJ64 JSON Debug Protocol Client — Read main_struct Address

Connects to PJ64 emulator JSON debug protocol (default: 127.0.0.1:9123) and:
1. Sets a breakpoint at LabPCList_BuildWidget symbol
2. Navigates through Pokémon Stadium menus to reach Lab PC List
3. Waits for breakpoint to trigger
4. Reads CPU register a0 (contains main_struct pointer)
5. Reports the address in hex format (0x80XXXXXX)

Usage:
    python3 emulator_debug.py [--host HOST] [--port PORT]

Requirements:
    - PJ64 2.4+ with JSON debug protocol enabled
    - Pokémon Stadium (US) ROM loaded
    - Symbols from decomp loaded (LabPCList_BuildWidget resolvable)
    - Emulator listening on specified host:port

Output:
    - Log messages to stdout
    - Final address to stdout in format: "0x80XXXXXX"
"""

import socket
import json
import time
import sys
import argparse


class PJ64Debugger:
    """Client for PJ64 JSON-RPC debug protocol."""
    
    def __init__(self, host='127.0.0.1', port=9123):
        self.host = host
        self.port = port
        self.socket = None
        self.msg_id = 0
        self.recv_buffer = b''
    
    def connect(self):
        """Connect to PJ64 debug server."""
        self.socket = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        self.socket.connect((self.host, self.port))
        self.socket.settimeout(5.0)
        print(f"[+] Connected to {self.host}:{self.port}")
    
    def close(self):
        """Close connection."""
        if self.socket:
            self.socket.close()
            print("[*] Closed connection")
    
    def recv_response(self):
        """Receive a JSON-RPC response."""
        while True:
            try:
                # Check for newline-delimited JSON
                if b'\n' in self.recv_buffer:
                    line, self.recv_buffer = self.recv_buffer.split(b'\n', 1)
                    return json.loads(line)
                
                # Read more from socket
                chunk = self.socket.recv(4096)
                if not chunk:
                    return None
                self.recv_buffer += chunk
                
            except socket.timeout:
                if self.recv_buffer:
                    try:
                        return json.loads(self.recv_buffer)
                    except:
                        pass
                return None
            except json.JSONDecodeError:
                continue
    
    def send_command(self, method, params=None):
        """Send JSON-RPC command and receive response."""
        self.msg_id += 1
        cmd = {
            "jsonrpc": "2.0",
            "id": self.msg_id,
            "method": method
        }
        if params:
            cmd["params"] = params
        
        json_str = json.dumps(cmd)
        print(f"[>] {method}")
        self.socket.sendall(json_str.encode() + b'\n')
        
        response = self.recv_response()
        if response:
            if response.get("error"):
                print(f"[!] Error: {response['error']}")
            else:
                print(f"[<] OK")
            return response
        return None
    
    def get_status(self):
        """Get emulator status."""
        return self.send_command("status")
    
    def add_breakpoint(self, symbol_name):
        """Add breakpoint at symbol."""
        print(f"[*] Adding breakpoint at {symbol_name}...")
        result = self.send_command("breakpoint.add", {"symbol": symbol_name})
        return result and result.get("result") is not None
    
    def wait_break(self, timeout_ms=120000):
        """Wait for breakpoint to trigger."""
        print(f"[*] Waiting for breakpoint (timeout: {timeout_ms}ms)...")
        result = self.send_command("emu.wait_break", {"timeout": timeout_ms})
        if result and result.get("result", {}).get("hit"):
            print(f"[+] Breakpoint triggered!")
            return True
        return False
    
    def press_input(self, button, duration=150):
        """Press controller button."""
        return self.send_command("input.press", {"button": button, "duration": duration})
    
    def get_cpu_registers(self):
        """Get CPU registers."""
        return self.send_command("cpu.registers")
    
    def get_a0_register(self):
        """Get a0 register value."""
        result = self.get_cpu_registers()
        if result and result.get("result"):
            regs = result["result"]
            return regs.get("a0")
        return None


def navigate_to_lab_pc(debugger):
    """Navigate game to Lab PC List screen."""
    print("[*] Navigating to Lab PC List screen...")
    
    # This sequence may need adjustment based on current game state
    navigation = [
        ("A", 150),     # Select first menu option
        ("wait", 500),
        ("A", 150),     # Continue
        ("wait", 500),
        ("A", 150),     # Select Lab PC
        ("wait", 1000),
    ]
    
    for action, delay in navigation:
        if action == "wait":
            print(f"[*] Waiting {delay}ms...")
            time.sleep(delay / 1000.0)
        else:
            debugger.press_input(action, delay)
            time.sleep(0.5)


def main():
    """Main execution."""
    parser = argparse.ArgumentParser(
        description="Read main_struct address from PJ64 emulator"
    )
    parser.add_argument("--host", default="127.0.0.1", help="Emulator host")
    parser.add_argument("--port", type=int, default=9123, help="Emulator port")
    args = parser.parse_args()
    
    debugger = PJ64Debugger(args.host, args.port)
    
    try:
        # Connect
        print(f"[*] Connecting to {args.host}:{args.port}...")
        debugger.connect()
        time.sleep(1)
        
        # Verify connection
        print("[*] Verifying connection...")
        status = debugger.get_status()
        if not status:
            print("[-] No response from emulator")
            return 1
        
        print(f"[+] Emulator is running")
        if status.get("result", {}).get("rom"):
            print(f"    ROM: {status['result']['rom']}")
        
        time.sleep(1)
        
        # Set breakpoint
        if not debugger.add_breakpoint("LabPCList_BuildWidget"):
            print("[-] Failed to add breakpoint")
            return 1
        
        time.sleep(1)
        
        # Navigate to Lab PC
        navigate_to_lab_pc(debugger)
        
        # Wait for breakpoint
        if not debugger.wait_break(timeout_ms=120000):
            print("[-] Breakpoint did not trigger")
            return 1
        
        # Read a0
        print("[*] Reading register a0...")
        time.sleep(0.5)
        a0_value = debugger.get_a0_register()
        
        if a0_value is not None:
            print(f"\n[+] ═══════════════════════════════════════════")
            print(f"[+] SUCCESS!")
            print(f"[+] main_struct address: {a0_value}")
            print(f"[+] ═══════════════════════════════════════════\n")
            
            # Print for easy copying
            print(f"To regenerate exploit with correct address:")
            print(f"  python3 gen_lab_ace_save.py --addr {a0_value} -o lab_ace.sav")
            
            return 0
        else:
            print("[-] Failed to read a0 register")
            return 1
        
    except ConnectionRefusedError:
        print(f"[-] Connection refused: {args.host}:{args.port}")
        print("[!] Make sure PJ64 is running with JSON debug protocol enabled")
        return 1
    except Exception as e:
        print(f"[-] Error: {e}")
        import traceback
        traceback.print_exc()
        return 1
    finally:
        debugger.close()


if __name__ == "__main__":
    sys.exit(main())
