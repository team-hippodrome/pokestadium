#!/usr/bin/env python3
"""
Interactive PJ64 Debugger CLI - Easy debugging without VS Code extension issues
Usage: python3 pj64-debug-cli.py
"""
import socket
import json
import time
import sys

class PJ64Debugger:
    def __init__(self):
        self.sock = None
        self.msg_id = 0
        self.breakpoints = {}
        self.last_pc = None
    
    def connect(self, host="127.0.0.1", port=9123):
        try:
            self.sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
            self.sock.connect((host, port))
            self.sock.settimeout(2)
            print(f"✓ Connected to PJ64 on {host}:{port}")
            return True
        except Exception as e:
            print(f"✗ Failed to connect: {e}")
            return False
    
    def send_command(self, method, params=None):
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
        except Exception as e:
            print(f"Error: {e}")
        
        return {}
    
    def show_help(self):
        print("""
╔════════════════════════════════════════════════════════════╗
║           PJ64 Pokémon Stadium Debugger CLI                ║
╚════════════════════════════════════════════════════════════╝

BREAKPOINTS:
  bp <name>           Set breakpoint on function (e.g., 'bp Main')
  bp <addr>           Set breakpoint on address (e.g., 'bp 0x80002F58')
  bpls                List all breakpoints
  bpclear             Clear all breakpoints

EXECUTION:
  c, continue         Resume emulation
  pause               Pause emulation
  s, step             Step 1 instruction
  s <n>               Step N instructions
  r, reset            Soft reset emulator

INSPECTION:
  status              Show current PC and state
  pc                  Show current PC and symbol
  regs                Show CPU registers
  mem <addr>          Read 4 bytes from address (e.g., 'mem 0x801B4820')
  mem <addr> <size>   Read N bytes from address
  disasm              Disassemble from PC
  disasm <addr>       Disassemble from address
  disasm <addr> <n>   Disassemble N instructions

QUICK TESTS:
  test-main           Set breakpoint at Main() and soft reset
  test-util           Set breakpoint at Util_InitMainPools and soft reset
  test-labpc          Set breakpoint at LabPCList_BuildListScreen
  wait-bp             Wait for any breakpoint to hit (timeout: 10s)

INFO:
  help                Show this help
  q, quit             Exit debugger

TIPS:
  • Use 'bp Main' to set breakpoint on a function
  • Use 'c' to continue and 'wait-bp' to wait for it to hit
  • Use 'disasm' to see what's executing
  • Use 'mem <addr>' to inspect memory
        """)
    
    def set_breakpoint(self, target):
        """Set breakpoint on function name or address"""
        # Try to interpret as function name first
        result = self.send_command("symbols.lookup", {"name": target})
        
        if result.get("ok") and result.get("result"):
            address = result["result"].get("runtime") or result["result"].get("nominal")
            print(f"  Found symbol '{target}' at {address}")
            bp_result = self.send_command("breakpoint.add", {"address": address})
            
            if bp_result.get("ok"):
                self.breakpoints[target] = address
                print(f"  ✓ Breakpoint set at {address}")
                return True
            else:
                print(f"  ✗ Failed to set breakpoint")
                return False
        else:
            # Try as direct address
            if target.startswith("0x"):
                bp_result = self.send_command("breakpoint.add", {"address": target})
                if bp_result.get("ok"):
                    self.breakpoints[target] = target
                    print(f"  ✓ Breakpoint set at {target}")
                    return True
                else:
                    print(f"  ✗ Failed to set breakpoint at {target}")
                    return False
            else:
                print(f"  ✗ Unknown symbol or address: {target}")
                return False
    
    def show_status(self):
        """Show current PC and emulator state"""
        result = self.send_command("status")
        if result.get("ok"):
            info = result["result"]
            pc = info.get("pc", {})
            address = pc.get("address", "unknown")
            symbol = pc.get("symbol", "unknown")
            runstate = info.get("runState", "unknown")
            print(f"  PC: {address} ({symbol})")
            print(f"  State: {runstate}")
            self.last_pc = address
            return True
        return False
    
    def show_disasm(self, address=None, count=10):
        """Disassemble from address"""
        params = {}
        if address:
            params["address"] = address
        if count:
            params["count"] = count
        
        result = self.send_command("disasm", params)
        if result.get("ok"):
            disasm = result["result"]
            for line in disasm.get("disasm", []):
                print(f"    {line}")
            return True
        return False
    
    def show_registers(self):
        """Show CPU registers"""
        result = self.send_command("cpu.registers")
        if result.get("ok"):
            regs = result["result"]
            pc = regs.get("pc", {})
            print(f"  PC: {pc.get('address')} ({pc.get('symbol', 'unknown')})")
            
            gpr = regs.get("gpr", {})
            print(f"\n  General Purpose Registers:")
            for i in range(0, 32, 4):
                for j in range(4):
                    reg_num = i + j
                    if reg_num < 32:
                        reg_name = f"r{reg_num}"
                        if reg_name in gpr:
                            value = gpr[reg_name]
                            print(f"    {reg_name:3s}: {value}", end="  ")
                print()
            return True
        return False
    
    def read_memory(self, address, size=4):
        """Read memory"""
        result = self.send_command("memory.read", {"address": address, "length": size})
        if result.get("ok"):
            hex_data = result["result"].get("hex", "")
            print(f"  [{address}]: {hex_data}")
            return True
        return False
    
    def wait_for_breakpoint(self, timeout_ms=10000):
        """Wait for a breakpoint to hit"""
        print(f"  Waiting for breakpoint (timeout: {timeout_ms}ms)...")
        result = self.send_command("emu.wait_break", {"timeout_ms": timeout_ms})
        
        if result.get("ok"):
            info = result["result"]
            address = info.get("address", "unknown")
            symbol = info.get("symbol", "unknown")
            print(f"  🎯 Breakpoint hit at {address} ({symbol})")
            self.last_pc = address
            return True
        else:
            print(f"  ✗ Timeout waiting for breakpoint")
            return False
    
    def run_interactive(self):
        """Main interactive loop"""
        self.show_help()
        
        while True:
            try:
                cmd = input("\npj64> ").strip()
                
                if not cmd:
                    continue
                
                parts = cmd.split()
                command = parts[0].lower()
                args = parts[1:] if len(parts) > 1 else []
                
                if command in ['q', 'quit', 'exit']:
                    print("Exiting...")
                    break
                
                elif command == 'help':
                    self.show_help()
                
                elif command in ['bp', 'breakpoint']:
                    if args:
                        self.set_breakpoint(args[0])
                    else:
                        print("Usage: bp <function_name or address>")
                
                elif command == 'bpls':
                    if self.breakpoints:
                        print("  Breakpoints:")
                        for name, addr in self.breakpoints.items():
                            print(f"    {name:20s} -> {addr}")
                    else:
                        print("  No breakpoints set")
                
                elif command == 'bpclear':
                    self.send_command("breakpoint.clear")
                    self.breakpoints = {}
                    print("  ✓ All breakpoints cleared")
                
                elif command in ['c', 'continue']:
                    self.send_command("emu.resume")
                    print("  Continuing...")
                
                elif command == 'pause':
                    self.send_command("emu.pause")
                    self.show_status()
                
                elif command in ['s', 'step']:
                    count = int(args[0]) if args else 1
                    self.send_command("cpu.step", {"count": count})
                    self.show_status()
                
                elif command in ['r', 'reset']:
                    self.send_command("emu.reset", {"soft": True})
                    print("  Soft reset initiated")
                
                elif command == 'status':
                    self.show_status()
                
                elif command == 'pc':
                    self.show_status()
                
                elif command == 'regs':
                    self.show_registers()
                
                elif command == 'mem':
                    if args:
                        address = args[0]
                        size = int(args[1]) if len(args) > 1 else 4
                        self.read_memory(address, size)
                    else:
                        print("Usage: mem <address> [size]")
                
                elif command == 'disasm':
                    address = args[0] if args else None
                    count = int(args[1]) if len(args) > 1 else 10
                    self.show_disasm(address, count)
                
                elif command == 'wait-bp':
                    self.wait_for_breakpoint()
                
                elif command == 'test-main':
                    print("Setting breakpoint at Main()...")
                    self.set_breakpoint("Main")
                    print("Soft resetting...")
                    self.send_command("emu.reset", {"soft": True})
                    print("Waiting for breakpoint...")
                    self.wait_for_breakpoint()
                
                elif command == 'test-util':
                    print("Setting breakpoint at Util_InitMainPools()...")
                    self.set_breakpoint("Util_InitMainPools")
                    print("Soft resetting...")
                    self.send_command("emu.reset", {"soft": True})
                    print("Waiting for breakpoint...")
                    self.wait_for_breakpoint()
                
                elif command == 'test-labpc':
                    print("Setting breakpoint at LabPCList_BuildListScreen()...")
                    self.set_breakpoint("LabPCList_BuildListScreen")
                    print("Soft resetting...")
                    self.send_command("emu.reset", {"soft": True})
                    print("Note: Navigate to Lab PC in-game to hit this breakpoint")
                
                else:
                    print(f"Unknown command: {command}. Type 'help' for help.")
            
            except KeyboardInterrupt:
                print("\nExiting...")
                break
            except Exception as e:
                print(f"Error: {e}")

def main():
    debugger = PJ64Debugger()
    
    if not debugger.connect():
        sys.exit(1)
    
    debugger.run_interactive()

if __name__ == "__main__":
    main()
