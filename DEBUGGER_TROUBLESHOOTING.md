# VS Code Debugger - Troubleshooting Guide

## Problem: "Debugger didn't connect"

This can happen for several reasons. Follow the checklist below.

### 1. Is PJ64 Running? 🏃

```bash
lsof -i :9123
```

Should show something like:
```
pj64    12345  user    123u  IPv4  0x1234567890   0t0  TCP localhost:9123 (LISTEN)
```

**If NO:**
- Start PJ64
- Load your ROM (pokestadium-us.z64)
- Debugger should automatically enable (default)
- Check PJ64 console shows "Debugger enabled"

### 2. Is DAP Handler Working? 🔌

```bash
cd /Users/dplewis/Documents/GitHub/michiiik-pokestadium
python3 pj64-dap.py
```

Should output to stderr:
```
[Main] Connected to PJ64
[DAP] Starting Debug Adapter Protocol handler
```

Then press Ctrl+C to exit.

**If ERROR "Could not connect to PJ64":**
- PJ64 is not listening on 9123
- Try restarting PJ64
- Check if running: `ps aux | grep -i pj64`

### 3. Is VS Code Extension Compiled? 📦

```bash
ls -la vscode-extension/out/extension.js
```

Should exist and be ~20KB.

**If NOT:**
```bash
cd vscode-extension
npm install
npm run compile
```

### 4. Are You in the Right VS Code Window? 🪟

This is the most common mistake!

**There are TWO windows:**

**Main Window** (where repo is open):
- Shows repo files
- Has `.vscode/launch.json` visible
- Press Ctrl+Shift+D here
- Click "Run and Debug"
- Select "Extension"
- Click Play

**New Window** (automatically opens):
- Blank or shows repo again
- Has extension installed
- Press Ctrl+Shift+D or F5 here
- Select "PJ64 Pokémon Stadium"
- Click Play
- **THIS is where debugging happens**

**Common mistake:** Trying to debug in the Main Window instead of the New Window.

### 5. Check Debug Output 📋

In the **New Window** (with extension):
1. Press Ctrl+Shift+U (Output panel)
2. Select "PJ64 Pokémon Stadium" from dropdown
3. Look for error messages

Should see:
```
[DAP] initialize (seq=1)
[DAP] launch (seq=2)
[DAP] PJ64 connected, sending initialized event
...
```

**If you see errors:**
- Note the exact error
- Restart: Close both VS Code windows, start over

### 6. Try the Simple Debugger 🛠️

If VS Code extension is too complicated, use the simple interactive debugger:

```bash
cd /Users/dplewis/Documents/GitHub/michiiik-pokestadium
python3 exploit-debugger.py
```

This provides an interactive command-line interface:
```
> r s0
$s0 = 0x801b4820

> m 0x801b4820
[0x801b4820] = 0x87654321

> b 0x8014F8CC
[✓] Breakpoint set at 0x8014F8CC

> c
Continuing...
```

This works without needing the VS Code extension.

## Common Error Messages

### "Cannot find module 'vscode'"
- Run `npm install` in vscode-extension/
- Recompile: `npm run compile`

### "PJ64 not responding"
- DAP can't reach PJ64 on port 9123
- Verify PJ64 is running: `lsof -i :9123`
- Try restarting PJ64

### "Failed to connect to debugger"
- Make sure you're in the **New VS Code window**
- Try refreshing: Close Extension window, run again from Main window

### "No variables shown"
- Debugger may not be fully connected
- Try continuing (F5) first to let it initialize
- Check Output panel for errors

### Extension window closes immediately
- This is normal for some VS Code versions
- Just run again: Ctrl+Shift+D → Extension → Play
- Look for it in taskbar (might be minimized)

## Full Restart Procedure 🔄

If everything is stuck:

```bash
# 1. Kill PJ64
killall -9 pj64 2>/dev/null || true

# 2. Close all VS Code windows
killall -9 Code 2>/dev/null || true

# 3. Wait a moment
sleep 2

# 4. Restart PJ64 with ROM
open "/Users/dplewis/Documents/GitHub/pj64-pokestadium-debug"

# 5. Wait for it to load
sleep 5

# 6. Open VS Code in repo
cd /Users/dplewis/Documents/GitHub/michiiik-pokestadium
code .

# 7. Try again: Ctrl+Shift+D → Extension → Play
```

## Verifying Everything Works 🧪

Run the test script:

```bash
bash /tmp/test_dap_connection.sh
```

Expected output:
```
[1] Testing PJ64 connection on port 9123...
✓ PJ64 is RUNNING on port 9123

[2] Testing pj64-dap.py handler...
✓ pj64-dap.py is WORKING
  → Successfully connected to PJ64 and responded to initialize

[3] Testing VS Code extension...
✓ Extension compiled (out/extension.js exists)
✓ Extension debugger type registered (pj64)
```

If all show ✓, then everything is working. The issue must be in how you're launching.

## Still Stuck? 🆘

1. Use the simple debugger as a workaround:
   ```bash
   python3 exploit-debugger.py
   ```

2. OR try the Python trace tool for automatic verification:
   ```bash
   python3 trace-exploit.py
   ```

3. Check if the extension even needs to work by running exploit through emulator directly

## Recommended Fallback Flow

If VS Code Extension won't work:

1. **Use Python CLI debugger:**
   ```bash
   python3 exploit-debugger.py
   ```

2. **Set breakpoint and step through:**
   ```
   > b 0x8014F8CC
   > c
   # Trigger in-game...
   > s 10
   > r s0
   > m 0x801b4904
   ```

3. **Verify exploit execution:**
   ```bash
   python3 trace-exploit.py
   ```

This gives you all the debugging power without needing VS Code's complex extension system.
