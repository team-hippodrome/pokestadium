# VS Code Debugger Setup - Complete Checklist

## ✅ What's Ready

- ✅ PJ64 is running with debugger port 9123 open
- ✅ pj64-dap.py handler is working and connects to PJ64
- ✅ VS Code extension is compiled and registered

## 🔧 Installation Steps (DO IN ORDER)

### Step 1: Verify Prerequisites
```bash
# Check PJ64 is running
python3 << 'EOF'
import socket
sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
result = sock.connect_ex(('127.0.0.1', 9123))
print("✓ PJ64 running" if result == 0 else "✗ PJ64 not running")
sock.close()
EOF
```

### Step 2: Compile Extension
```bash
cd /Users/dplewis/Documents/GitHub/michiiik-pokestadium/vscode-extension
npm install
npm run compile
```

Expected output:
```
> pj64-debugger@1.0.0 compile
> tsc -p ./
```

### Step 3: Open VS Code's Debug View
In VS Code, press: **Ctrl+Shift+D**

You should see:
- Left sidebar now shows "Run and Debug"
- A button "Run and Debug" or list of run configurations

### Step 4: Launch Extension Development Environment
Click the **"Run and Debug"** button, then select **"Extension"** from dropdown.

Expected:
- Dropdown shows options like "Extension", "Extension Tests", etc.
- Select "Extension" 
- Click the Play button (▶)

This will:
1. Compile the extension
2. Launch a **new VS Code window** with the extension installed
3. Close after 5 seconds OR keep running (depending on VS Code version)

### Step 5: Debug in the New Window
In the **new VS Code window that opened**:

1. Press **F5** (or Ctrl+Shift+D → Run and Debug → PJ64 Pokémon Stadium → Play)
2. Select **"PJ64 Pokémon Stadium"** from the dropdown
3. Click the Play button (▶)

Expected:
- VS Code output shows "Starting debug adapter..."
- Variables panel appears on the left
- You can see CPU Registers

### Step 6: Verify Connection
If it works:
- The "Debug Console" at the bottom should show PJ64 responses
- Variable view should show register values
- Breakpoints should work

## 🐛 Troubleshooting

### "No debugger configuration found"
- Make sure you're in the **new VS Code window** (not the main one)
- That window should have the extension installed
- Press F5 to trigger debug

### "Connection refused" / "Could not connect to PJ64"
- Verify PJ64 is running: `ps aux | grep -i pj64`
- Verify debugger port: `lsof -i :9123`
- Check PJ64 console shows "Debugger enabled"
- Restart PJ64

### "Extension could not be activated"
- Delete `/Users/dplewis/Documents/GitHub/michiiik-pokestadium/vscode-extension/out`
- Run `npm run compile` again
- Close all VS Code windows
- Restart VS Code
- Retry steps 3-4

### "DAP protocol error"
- Run `/tmp/test_dap_connection.sh` to verify components
- Check VS Code's "Debug Console" output for error messages
- Look for error logs in `/Users/dplewis/Documents/GitHub/michiiik-pokestadium/pj64-dap.log`

## 📱 Using the Debugger

Once connected:

| Action | Key/Method |
|--------|------------|
| **Step Into** | F11 or Click Step In |
| **Step Over** | F10 or Click Step Over |
| **Continue** | F5 or Click Continue |
| **Pause** | Ctrl+Shift+D or Click Pause |
| **Show Registers** | Left panel → Variables → CPU Registers |
| **Read Memory** | Debug Console: type `0x801B4820` |

## 🧪 Quick Test

If you don't want to use the full extension setup, test the DAP directly:

```bash
cd /Users/dplewis/Documents/GitHub/michiiik-pokestadium
python3 pj64-dap.py
```

Then manually send DAP protocol messages (Advanced).

## 📋 Expected Debug Flow

```
You press F5 in new VS Code window
                 ↓
Extension (pj64-debugger) activates
                 ↓
Extension calls: python3 pj64-dap.py
                 ↓
pj64-dap.py connects to PJ64 on port 9123
                 ↓
VS Code sends "initialize" command
                 ↓
pj64-dap.py sends "initialized" event
                 ↓
VS Code ready for debugging
                 ↓
You step, inspect registers, set breakpoints
                 ↓
pj64-dap.py sends JSON-RPC commands to PJ64
                 ↓
PJ64 steps CPU, reads memory, etc.
                 ↓
Results come back to VS Code
```

---

## 🚀 Next Steps

After getting the debugger working:

1. **Set breakpoint at LabPCList_BuildListScreen** (0x8014F8CC)
2. **Navigate to Lab PC screen** in PJ64
3. **Watch the Lab PC overflow happen in the debugger**
4. **Inspect memory** to verify corruption bytes are written

This will confirm your exploit is working correctly!
