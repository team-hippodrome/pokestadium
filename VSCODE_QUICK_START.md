# Quick Start: VS Code Debugger for PJ64

## Prerequisites

1. **PJ64 must be running** with debugger enabled on port 9123
   - You should see "Debugger enabled" in PJ64 console
   - Load your ROM and save file

2. **VS Code extension compiled**:
   ```bash
   cd vscode-extension
   npm install
   npm run compile
   ```

## Install Extension to VS Code

**Option 1: Run in Development Mode (Recommended)**
```bash
# In VS Code, press: Ctrl+Shift+D
# Click "Run and Debug"
# Select "Extension" from the dropdown
# Press Play (F5)
```

This opens a new VS Code window with the extension installed.

**Option 2: Package and Install**
```bash
npm install -g vsce
cd vscode-extension
vsce package
code --install-extension pj64-debugger-1.0.0.vsix
```

## Debug Your Exploit

In the new VS Code window (with extension):

1. **Press F5** to start debugging
2. Select **"PJ64 Pokémon Stadium"** from dropdown
3. Click **Play** button
4. VS Code will connect to PJ64

## Using the Debugger

| Action | Key |
|--------|-----|
| Step Into | F11 |
| Step Over | F10 |
| Continue | F5 |
| Pause | Ctrl+Shift+D |

**Variables View** (left side):
- **CPU Registers**: Shows $0, $at, $v0, $a0, $a1, $a2, $a3, $t0-$t9, $s0-$s7, $gp, $sp, $fp, $ra
- **Memory**: (can be expanded to read arbitrary addresses)

**Disassembly View** (bottom, if opened):
- Shows machine code at current PC
- Can set breakpoints

## Troubleshooting

### "Could not connect to PJ64"
- Verify PJ64 is running with debugger port 9123 open
- Check: `netstat -an | grep 9123` should show LISTEN

### "Extension not found"
- Make sure to run from the new VS Code window opened by "Run and Debug"
- Restart VS Code completely if still issues

### "DAP protocol error"
- Check the DAP debug output: View → Output → PJ64 Pokémon Stadium
- Verify JSON-RPC connection to emulator is working

## Direct DAP Testing (No Extension)

If you just want to test without installing an extension:

```bash
python3 pj64-dap.py < /dev/null
```

Then manually send DAP messages (advanced).

## Architecture

```
VS Code Debugger UI
        ↓
pj64-debugger Extension (TypeScript)
        ↓
pj64-dap.py (Debug Adapter Protocol handler)
        ↓
PJ64 JSON-RPC on port 9123
```
