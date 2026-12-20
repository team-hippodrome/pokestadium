# VS Code Debugger Setup for PJ64 Emulator

This setup allows you to debug the Pokémon Stadium exploit in VS Code using the PJ64 emulator's JSON-RPC debug protocol.

## How It Works

The **pj64-debug-adapter.py** bridges VS Code's Debug Adapter Protocol (DAP) to PJ64's JSON-RPC protocol (port 9123):

```
VS Code Debugger UI 
        ↓
   DAP Protocol
        ↓
pj64-debug-adapter.py (bridge)
        ↓
   JSON-RPC
        ↓
   PJ64 (port 9123)
```

## Setup

1. **Ensure PJ64 is running** with the debug protocol enabled:
   ```bash
   /Users/dplewis/Documents/GitHub/pj64-pokestadium-debug/build/bin/pj64-stadium \
     /Users/dplewis/Documents/GitHub/michiiik-pokestadium/build/pokestadium-us.z64
   ```

2. **Start debugging in VS Code**:
   - Open Debug view (Ctrl+Shift+D or Cmd+Shift+D)
   - Select "PJ64 Emulator (Debug)" from dropdown
   - Click Play (or press F5)

3. **Use VS Code debugger controls**:
   - **Step Into** (F11) - Step one CPU instruction
   - **Continue** (F5) - Resume execution
   - **Pause** (Ctrl+F6) - Pause execution
   - **Breakpoints** - Click line numbers or use Ctrl+Shift+B
   - **Watch Variables** - Add CPU register names (a0, a1, s0, etc.) or memory addresses (0x801B4820)
   - **Call Stack** - Shows current function and PC
   - **Variables** - Inspect CPU registers in real-time

## Features

### Supported Operations
- ✓ Set/clear breakpoints
- ✓ Continue execution
- ✓ Pause execution
- ✓ Step into (single-step CPU instructions)
- ✓ View CPU registers (a0-a3, s0-s7, t0-t9, v0-v1, etc.)
- ✓ Inspect memory at addresses
- ✓ Disassembly view
- ✓ Evaluate expressions (register names or hex addresses)

### Not Yet Supported
- Step over (would need symbol info to detect function calls)
- Conditional breakpoints
- Memory breakpoints
- Watch expressions with arithmetic

## Watching the Exploit Execution

### To trace the exploit:

1. **Set breakpoint at LabPCList_BuildListScreen**:
   - You can manually set it via PJ64 UI before starting debug session
   - Or use the PJ64 debugger window alongside VS Code

2. **Add Watch Expressions** in VS Code's Debug panel:
   - `a0` - Current argument (struct pointer)
   - `s0` - Saved struct pointer
   - `0x801B4820` - Main struct address
   - `0x801B4904` - unk_0E4 (category array)
   - `0x801B4964` - unk_144 (TableView controller)

3. **Step through the function**:
   - Press F11 to step one instruction at a time
   - Watch register values change in real-time
   - See what functions are called

4. **Use Disassembly**:
   - Right-click in editor → "Go to Disassembly"
   - Set breakpoints directly on MIPS instructions
   - See exact PC position at each step

## Example Workflow

```
1. Start debug session (F5)
   → Adapter connects to PJ64 on port 9123
   → VS Code shows Call Stack with current function

2. Add watch expressions:
   - a0 (first argument)
   - s0 (struct pointer)
   - 0x801B4820 (struct base address)

3. Continue (F5) → navigate game to Lab PC List
   → Breakpoint at LabPCList_BuildListScreen hits
   → Debug session pauses
   → Variables panel shows current register values

4. Step through (F11):
   → Watch s0 value: 0x801B4820
   → See function prologue instructions
   → Observe struct initialization

5. Continue to overflow point:
   → Navigate through function
   → Watch for the overflow write at unk_12C
   → See the corrupted struct fields

6. Continue to end:
   → Game proceeds to end credits (if exploit successful!)
```

## Troubleshooting

### "Cannot connect to PJ64"
- Ensure PJ64 is running: `ps aux | grep pj64`
- Check port 9123 is listening: `netstat -an | grep 9123`
- Restart PJ64 if needed

### Debugger shows "unknown" for functions
- Symbols are loaded from the ROM but may not be available for all addresses
- Use disassembly view to see MIPS instructions

### Watch expressions show "unknown"
- Register names are case-sensitive (a0, not A0)
- Memory addresses must be in hex format (0xABCDEF12)

### Step seems slow
- CPU stepping is per-instruction, which can be many steps per high-level operation
- Use Continue + breakpoints to jump to interesting functions

## Implementation Details

The debug adapter implements the following DAP requests:

- `initialize` - Setup debug capabilities
- `launch` - Connect to PJ64
- `setBreakpoints` - Set breakpoints (currently just tracked locally)
- `threads` - Report single CPU thread
- `stackTrace` - Get current PC and function symbol
- `scopes` - Provide register and memory scopes
- `variables` - Read registers or memory at address
- `continue` - Resume emulation
- `pause` - Pause emulation
- `stepIn` / `next` - Single-step CPU instruction
- `disassemble` - Get disassembly for region
- `evaluate` - Inspect register value or memory address
- `disconnect` - Cleanup and exit

For details on PJ64's JSON-RPC protocol, see the emulator documentation.

## Configuration Files

- **`.vscode/launch.json`** - VS Code debug launch configuration
- **`package.json`** - VS Code extension metadata and debugger registration
- **`pj64-debug-adapter.py`** - The debug adapter bridge implementation

You can modify paths in launch.json if your PJ64 or ROM locations differ.
