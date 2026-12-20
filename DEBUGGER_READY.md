# Pokémon Stadium TAS Debugger - Setup Complete ✅

## 🎯 Current Status

| Component | Status | Details |
|-----------|--------|---------|
| **PJ64 Emulator** | ✅ Running | Port 9123 open, debugger enabled |
| **Exploit Save** | ✅ Generated | gen_lab_ace_save.py with correct address 0x801B4820 |
| **DAP Handler** | ✅ Ready | pj64-dap.py connects to PJ64 |
| **VS Code Extension** | ✅ Compiled | vscode-extension/out/extension.js ready |
| **Debug Config** | ✅ Ready | .vscode/launch.json configured |

## 🚀 To Start Debugging Now

### Quick Path (Recommended)

1. **Open VS Code main window** where this repo is loaded
2. Press **Ctrl+Shift+D** (opens Debug view)
3. Click **"Run and Debug"** button
4. Select **"Extension"** from dropdown
5. Press Play (▶ button) - opens **new VS Code window**

In the **new window**:
6. Press **F5** 
7. Select **"PJ64 Pokémon Stadium"**
8. Press Play

✅ **Debugger is now connected!**

### What You Can Do

**In the Debug view (left sidebar):**
- **CPU Registers** - Expand to see $v0, $a0, $a1, $s0, $sp, etc.
- **Memory** - Add watch expressions (e.g., `0x801B4820`)
- **Call Stack** - Shows current function

**In the Code Editor:**
- Set breakpoint by clicking line number
- Hover over variables to inspect
- Disassembly view shows machine code

**Controls:**
- F10: Step Over
- F11: Step Into  
- F5: Continue
- Ctrl+Shift+D: Pause

## 📊 Exploit Verification Workflow

```
1. Load lab_ace.sav in PJ64 (via Transfer Pak)
   
2. Set breakpoint at LabPCList_BuildListScreen (0x8014F8CC)
   
3. Navigate to Lab PC screen in-game
   
4. Breakpoint hits → VS Code shows:
   - PC = 0x8014F8CC
   - Registers visible
   - Code highlighted
   
5. Step through the function
   - Watch s0 register = pointer to Lab PC struct
   - Should be 0x801B4820
   
6. Continue until overflow occurs
   - Box 12 count = 0x15 (21 entries, overflows at 20)
   - Entry 20 corrupts unk_144 field
   
7. Inspect memory at 0x801B4904 (corruption target)
   - Should see tableview pointer in upper 2 bytes
   - Loop count 0x02 in lower 2 bytes
   
8. Step through BattleMon::FlattenEntries
   - Should skip corrupted category pointer
   - Proceed to end credits
   
9. Game reaches end credits
   - TAS complete! ✅
```

## 🔍 Useful Debug Commands

**In Debug Console** (Ctrl+Shift+P → Debug Console):

```
// Check if connected
> status

// Read registers
> r s0
> r a0
> r sp

// Read memory
> memory 0x801B4820
> memory 0x801B4904

// Set breakpoint
> breakpoint 0x8014F8CC

// Step
> step
> continue
```

## 📁 Key Files

- **[gen_lab_ace_save.py](gen_lab_ace_save.py)** - Generates exploit save with corruption bytes
- **[pj64-dap.py](pj64-dap.py)** - Debug Adapter Protocol handler
- **[vscode-extension/](vscode-extension/)** - VS Code extension source
- **[.vscode/launch.json](.vscode/launch.json)** - Debug configuration
- **[main_struct_analysis.md](src/fragments/lab_pc_list/main_struct_analysis.md)** - Struct layout documentation

## 🐛 If Debugger Doesn't Connect

1. **Verify PJ64 is running:**
   ```bash
   lsof -i :9123
   ```
   Should show PJ64 listening.

2. **Test DAP directly:**
   ```bash
   cd /Users/dplewis/Documents/GitHub/michiiik-pokestadium
   python3 << 'EOF'
   import socket
   sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
   result = sock.connect_ex(('127.0.0.1', 9123))
   print("✓ OK" if result == 0 else "✗ FAILED")
   sock.close()
   EOF
   ```

3. **Recompile extension:**
   ```bash
   cd vscode-extension && npm run compile
   ```

4. **Check VS Code Output:**
   - View → Output → PJ64 Pokémon Stadium
   - Look for error messages

## 📖 Next: Running the Exploit

Once debugger is working:

1. **Generate fresh save:**
   ```bash
   python3 gen_lab_ace_save.py
   ```
   Creates `lab_ace.sav`

2. **Load in PJ64:**
   - Transfer Pak → Load `lab_ace.sav`
   - Or direct save file replacement

3. **Start a new game:**
   - You'll be at Lab PC with Box 12 containing 21 Pokémon

4. **Watch the overflow:**
   - Set breakpoint at LabPCList_BuildListScreen
   - Step through to see structure corruption

5. **Verify end credits:**
   - Continue execution
   - Should skip to end credits sequence

---

**Everything is ready! Press F5 to start debugging.**
