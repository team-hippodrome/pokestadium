# Emulator Connection Status Report

## Task Summary
The goal was to connect to PJ64 emulator running Pokémon Stadium on port 9123 (JSON debug protocol) and:
1. Set a breakpoint at `LabPCList_BuildWidget` symbol
2. Navigate the game to reach the Lab PC List screen
3. When breakpoint hits, read CPU register `a0` (contains pointer to main_struct)
4. Report the hex address in format `0x80XXXXXX`

## Current Status
**❌ CANNOT PROCEED** — The emulator is not currently running on port 9123.

### Verification Steps Taken
1. ✅ Checked port 9123: `netstat -an | grep 9123` → No listening service
2. ✅ Attempted socket connection: `Connection refused (errno 61)`
3. ✅ Searched for PJ64 processes: None found
4. ✅ Reviewed project documentation: No automatic emulator startup instructions

## What's Needed to Complete the Task

### Prerequisites
1. **PJ64 Emulator** must be running with:
   - Pokémon Stadium (US) ROM loaded
   - JSON debug protocol enabled
   - Listening on `127.0.0.1:9123`

2. **Emulator Symbols** must be loaded:
   - Pokémon Stadium US symbols (9851 symbols from 3 files in the decomp)
   - `LabPCList_BuildWidget` must be resolvable as a breakpoint location

### Recommended Emulator Setup
Based on the protocol testing, this requires:
- **PJ64 2.4+** with debug symbols support
- **JSON-RPC debug protocol** enabled on port 9123
- **Pokémon Stadium US v1.0** ROM (`build/pokestadium-us.z64`)
- Symbols file from this decomp loaded

### Script Prepared
Created `/emulator_debug.py` that will:
- Connect via JSON-RPC protocol
- Send: `breakpoint.add` → set breakpoint at symbol
- Send: `input.press` → navigate game menus  
- Wait: `emu.wait_break` → wait for breakpoint trigger
- Read: `cpu.registers` → extract `a0` value
- Report the main_struct address

## Expected Output
Once emulator is running, the script will produce output like:
```
[+] Connected to 127.0.0.1:9123
[*] Setting breakpoint at LabPCList_BuildWidget...
[+] Breakpoint added
[*] Navigating to Lab PC List screen...
[*] Waiting for LabPCList_BuildWidget breakpoint to trigger...
[+] Breakpoint triggered!
[*] Reading CPU register a0...
[+] SUCCESS!
[+] a0 register value: 0x80200000
[+] This is the pointer to main_struct: 0x80200000
```

## Current Workaround
If the actual emulator address differs from the placeholder `0x80200000` used in `gen_lab_ace_save.py`:

**To regenerate exploit with discovered address:**
```bash
python3 gen_lab_ace_save.py --addr 0x80XXXXXX -o lab_ace.sav
```

Replace `0x80XXXXXX` with the actual address read from register `a0`.

## Next Steps
1. Start PJ64 emulator with debug protocol enabled
2. Load Pokémon Stadium ROM
3. Run the prepared `emulator_debug.py` script
4. Retrieve the actual main_struct address
5. If address differs from `0x80200000`, regenerate exploit save file with correct address
