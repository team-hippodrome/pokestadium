#!/usr/bin/env python3
"""
Manual stepping interface for PJ64 exploit debugging
Run this in VS Code terminal to step through and inspect
"""

import socket
import json
import sys

class PJ64Client:
    def __init__(self):
        self.sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        self.sock.connect(('127.0.0.1', 9123))
        self.msg_id = 0
    
    def cmd(self, method, params=None):
        self.msg_id += 1
        cmd = {"method": method, "id": self.msg_id}
        if params:
            cmd["params"] = params
        self.sock.send(json.dumps(cmd).encode() + b'\n')
        response = self.sock.recv(16384)
        return json.loads(response.decode())
    
    def regs(self):
        """Print all registers"""
        r = self.cmd("cpu.registers")
        if r and "result" in r:
            gpr = r["result"]["gpr"]
            print("\n=== CPU REGISTERS ===")
            for name in sorted(gpr.keys()):
                val = int(gpr[name], 16) if isinstance(gpr[name], str) else gpr[name]
                print(f"  {name:3} = 0x{val:016X}")
    
    def mem(self, addr, size=16):
        """Read and print memory"""
        r = self.cmd("memory.read", {"address": addr, "size": size})
        if r and "result" in r:
            vals = r["result"]["values"]
            print(f"\nMemory at 0x{addr:08X}:")
            for i, v in enumerate(vals):
                print(f"  [0x{addr + i*4:08X}] = 0x{v:08X}")
    
    def step(self, count=1):
        """Step N instructions"""
        for i in range(count):
            self.cmd("cpu.step", {"count": 1})
        print(f"\nStepped {count} instruction(s)")
    
    def cont(self):
        """Continue execution"""
        self.cmd("emu.resume")
        print("Continuing execution...")
    
    def pause(self):
        """Pause execution"""
        self.cmd("emu.pause")
        print("Paused")

def main():
    print("PJ64 Manual Debugger")
    print("Commands:")
    print("  r         - Show all registers")
    print("  m ADDR    - Read memory at address (hex)")
    print("  s [N]     - Step N instructions (default 1)")
    print("  c         - Continue")
    print("  p         - Pause")
    print("  q         - Quit")
    
    client = PJ64Client()
    
    while True:
        try:
            cmd = input("\n> ").strip().split()
            if not cmd:
                continue
            
            if cmd[0] == 'r':
                client.regs()
            elif cmd[0] == 'm':
                addr = int(cmd[1], 16) if len(cmd) > 1 else 0x801B4820
                client.mem(addr)
            elif cmd[0] == 's':
                count = int(cmd[1]) if len(cmd) > 1 else 1
                client.step(count)
            elif cmd[0] == 'c':
                client.cont()
            elif cmd[0] == 'p':
                client.pause()
            elif cmd[0] == 'q':
                break
            else:
                print("Unknown command")
        except KeyboardInterrupt:
            break
        except Exception as e:
            print(f"Error: {e}")

if __name__ == "__main__":
    main()
