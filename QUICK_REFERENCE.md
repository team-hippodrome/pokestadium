# Quick Reference - Pokémon Stadium Lab PC Exploit Debugger

## 🚀 Start Debugging in 30 Seconds

```bash
# Terminal 1: Make sure PJ64 is running (should already be)
lsof -i :9123  # Should show LISTEN

# Terminal 2 (if you want CLI debugger, skip for VS Code):
cd /Users/dplewis/Documents/GitHub/michiiik-pokestadium
python3 exploit-debugger.py
```

**OR for VS Code GUI:**

1. Main VS Code window: Ctrl+Shift+D
2. Click "Run and Debug"
3. Select "Extension"
4. Click Play ▶️
5. Wait for new window to open
6. In new window: F5
7. Select "PJ64 Pokémon Stadium"
8. Click Play ▶️

## 📍 Key Addresses (Lab PC Exploit)

| Address | Purpose | Notes |
|---------|---------|-------|
| **0x8014F8CC** | LabPCList_BuildListScreen | Best breakpoint - s0 = struct ptr |
| **0x801B4820** | Lab PC struct at runtime | Should be in s0 register |
| **0x801B4904** | Corruption target (unk_144) | Where tableview ptr gets written |
| **0x80200000** | Old incorrect address (don't use) | Was placeholder |

## 🎮 In-Game Setup

1. Start new game (loads at Lab PC screen)
2. Load lab_ace.sav via Transfer Pak
3. Box 12 should show 21 Pokémon (overflow indicator)
4. Navigating screen triggers LabPCList_BuildListScreen

## 🐛 Debugging Commands

### VS Code GUI
| Action | Key |
|--------|-----|
| Step Into | F11 |
| Step Over | F10 |
| Continue | F5 |
| Pause | Ctrl+Shift+D |
| Inspect Register | Hover → Variables panel |
| View Disassembly | Ctrl+Shift+P → "Disassemble" |

### CLI Debugger (exploit-debugger.py)
```
> r s0           # Read register s0
> m 0x801b4820   # Read memory at address
> s 5             # Step 5 instructions
> c               # Continue
> b 0x8014F8CC    # Set breakpoint
> q               # Quit
```

## 🧪 Verification Checklist

```bash
# 1. PJ64 running?
lsof -i :9123
# → Should show LISTEN

# 2. DAP working?
python3 pj64-dap.py
# → Should print "[Main] Connected to PJ64"

# 3. Extension compiled?
ls vscode-extension/out/extension.js
# → Should exist

# 4. Quick test all components:
bash /tmp/test_dap_connection.sh
# → All should show ✓
```

## 📊 Expected Exploitation Flow

```
Game loads lab_ace.sav
    ↓
Player navigates to Lab PC screen
    ↓
LabPCList_BuildListScreen called (0x8014F8CC)
    ↓
s0 = 0x801B4820 (struct pointer)
    ↓
Entry 20 of Box 12 loaded (exceeds max 20)
    ↓
Overflow writes to unk_144 at 0x801B4904
    ↓
Corrupted tableview pointer + loop count written
    ↓
BattleMon::FlattenEntries processes corrupted data
    ↓
Skips to next category (bypasses N64 category)
    ↓
Game proceeds to end credits
    ↓
TAS complete! ✅
```

## 🛠️ Common Tasks

### "I want to see what's at address 0x801B4904"
**VS Code:** Variables panel → Memory → Add "0x801B4904"
**CLI:** `> m 0x801b4904`

### "I want to step through BattleMon::FlattenEntries"
**VS Code:** Set breakpoint at function start, F11 to step into
**CLI:** `> b <address>` then `> s 1` repeatedly

### "What's in register s0 right now?"
**VS Code:** Hover over variable or look at Variables panel
**CLI:** `> r s0`

### "Save debugging session for later"
Take a screenshot! VS Code shows full state.
Or use CLI and pipe to file: `python3 exploit-debugger.py > session.log`

## 🚨 If Debugger Won't Connect

1. **Restart PJ64:**
   ```bash
   # Kill it
   killall -9 pj64
   # Wait 2 seconds
   sleep 2
   # Open it again
   open "/Users/dplewis/Documents/GitHub/pj64-pokestadium-debug"
   ```

2. **Use CLI debugger instead:**
   ```bash
   python3 exploit-debugger.py
   ```

3. **Full nuclear restart:**
   ```bash
   killall -9 pj64 Code
   sleep 2
   open "/Users/dplewis/Documents/GitHub/pj64-pokestadium-debug"
   sleep 5
   code /Users/dplewis/Documents/GitHub/michiiik-pokestadium
   ```

## 📚 Documentation Files

- **[DEBUGGER_READY.md](DEBUGGER_READY.md)** - Setup status overview
- **[VSCODE_SETUP.md](VSCODE_SETUP.md)** - Detailed VS Code extension setup
- **[DEBUGGER_TROUBLESHOOTING.md](DEBUGGER_TROUBLESHOOTING.md)** - Fix connection issues
- **[main_struct_analysis.md](src/fragments/lab_pc_list/main_struct_analysis.md)** - Struct layout details
- **[gen_lab_ace_save.py](gen_lab_ace_save.py)** - Generates exploit save

## 💡 Pro Tips

1. **Set breakpoint BEFORE starting execution** in VS Code
2. **Use CLI debugger for simple tasks**, VS Code GUI for step-by-step tracing
3. **Memory watch expressions persist** - add once, see updates
4. **Register values shown in hex automatically** in both CLI and GUI
5. **Step slowly** (F10 = step over, F11 = step into) to follow exploit

---

**Everything is ready. Your next action:** 
- For VS Code: Ctrl+Shift+D (you're in the right repo)
- For CLI: `python3 exploit-debugger.py`

Good luck with the TAS! 🎮✨
