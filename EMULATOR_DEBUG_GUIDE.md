# Emulator Debug Guide — Reading main_struct Address

## Overview

This guide explains how to use the emulator debugger to read the actual `main_struct` address from Pokémon Stadium at runtime. This address is crucial for validating that the Lab PC List buffer overflow exploit is correctly configured.

## Background

The Lab PC List exploit (`gen_lab_ace_save.py`) contains a placeholder main_struct address:
- **Placeholder:** `0x80200000`
- **Purpose:** This address is used to calculate the tableview pointer corruption that hijacks the LabPCList_FlattenEntries function

To verify the exploit works correctly, we need to:
1. Run the game in an emulator with debugging enabled
2. Set a breakpoint at `LabPCList_BuildWidget` (where the exploit triggers)
3. Read CPU register `a0` at the breakpoint (contains main_struct pointer)
4. Compare with the placeholder value or update the exploit if different

## Prerequisites

### Required Software
- **PJ64 2.4+** (ProjectReleaseJCDEMUlator) with JSON debug protocol support
- **Pokémon Stadium US v1.0** ROM file
- **Python 3.7+** with socket module

### Required Files
- Pokémon Stadium decomp with symbols (`build/pokestadium-us.z64`)
- Symbols file from this repository (LabPCList_BuildWidget must be resolvable)

### PJ64 Configuration
1. Launch PJ64 with debugging enabled
2. Enable JSON debug protocol on port 9123
3. Load the Pokémon Stadium ROM
4. Load symbols from the decomp
5. Ensure `LabPCList_BuildWidget` is resolvable as a symbol

## Running the Debugger

### Basic Usage
```bash
python3 emulator_debug.py
```

### Custom Host/Port
```bash
python3 emulator_debug.py --host 127.0.0.1 --port 9123
```

### Script Flow
The script performs the following steps:

1. **Connect** → Establish JSON-RPC connection to emulator
2. **Verify** → Check emulator is running and ROM is loaded
3. **Breakpoint** → Set breakpoint at LabPCList_BuildWidget symbol
4. **Navigate** → Send controller inputs to reach Lab PC List screen
5. **Wait** → Wait for breakpoint to trigger (up to 120 seconds)
6. **Read** → Read CPU register a0 when breakpoint hits
7. **Report** → Display the main_struct address

### Expected Output
```
[+] Connected to 127.0.0.1:9123
[*] Verifying connection...
[+] Emulator is running
    ROM: build/pokestadium-us.z64
[*] Adding breakpoint at LabPCList_BuildWidget...
[>] breakpoint.add
[<] OK
[*] Navigating to Lab PC List screen...
[>] input.press
[<] OK
...
[*] Waiting for breakpoint (timeout: 120000ms)...
[>] emu.wait_break
[+] Breakpoint triggered!
[*] Reading register a0...
[>] cpu.registers
[<] OK

[+] ═══════════════════════════════════════════
[+] SUCCESS!
[+] main_struct address: 0x80200000
[+] ═══════════════════════════════════════════

To regenerate exploit with correct address:
  python3 gen_lab_ace_save.py --addr 0x80200000 -o lab_ace.sav
```

## Interpreting Results

### Expected Address Range
- Valid addresses are in RDRAM: `0x80000000` - `0x80FFFFFF`
- Likely range for main_struct: `0x80200000` - `0x80300000`

### If Address Matches Placeholder
- Address: `0x80200000`
- Status: ✅ Exploit is correctly configured
- Action: No changes needed to `gen_lab_ace_save.py`

### If Address Differs
- Example: `0x80250000` instead of `0x80200000`
- Status: ⚠️ Placeholder incorrect; exploit needs regeneration
- Action: Regenerate save file with actual address:
  ```bash
  python3 gen_lab_ace_save.py --addr 0x80250000 -o lab_ace.sav
  ```

## Troubleshooting

### "Connection refused: 127.0.0.1:9123"
**Problem:** Emulator is not listening on port 9123
**Solutions:**
- Verify PJ64 is running
- Check JSON debug protocol is enabled
- Confirm port 9123 is not blocked by firewall
- Try restarting emulator with debug enabled

### "Failed to add breakpoint"
**Problem:** LabPCList_BuildWidget symbol not resolvable
**Solutions:**
- Verify symbols are loaded in PJ64
- Confirm symbol name is correct (case-sensitive)
- Rebuild symbols from decomp if needed
- Check ROM version matches symbols (must be US v1.0)

### "Breakpoint did not trigger"
**Problem:** Game never reached LabPCList_BuildWidget function
**Solutions:**
- Navigation sequence may need adjustment for current menu state
- Try pressing buttons manually to reach Lab PC List
- Verify exploit trigger requirements are met (Box 12 must be active)
- Check game is not frozen or in pause menu

### "Failed to read a0 register"
**Problem:** Could not extract a0 value from register response
**Solutions:**
- Try running script again when breakpoint hits clearly
- Check emulator is responding to debug commands
- Verify a0 is correct register name (may vary by CPU architecture)

## Technical Details

### Register a0
- **N64 MIPS ABI:** First argument register
- **In LabPCList_BuildWidget:** Contains pointer to main_struct
- **Format:** 32-bit unsigned integer
- **Display:** Hex format (0x80XXXXXX)

### Main Struct Layout
- **Offset 0x00E4:** Category array (unk_0E4)
- **Offset 0x0144:** TableView controller (unk_144)
- **Offset 0x0144.0x00:** Category pointer
- **Offset 0x0144.0x08:** Loop iteration count

### JSON-RPC Protocol
- **Host:** 127.0.0.1
- **Port:** 9123
- **Method:** breakpoint.add, input.press, emu.wait_break, cpu.registers, status
- **Format:** Newline-delimited JSON

## Post-Verification Steps

Once you have the main_struct address:

1. **Document it:** Save the address in EXPLOIT_VERIFICATION.md
2. **Update if needed:** If address differs, regenerate `lab_ace.sav`:
   ```bash
   python3 gen_lab_ace_save.py --addr 0x80XXXXXX -o lab_ace.sav
   ```
3. **Test exploit:** Load the generated .sav file in Stadium and verify exploit triggers
4. **Measure TAS:** Time the speedrun to end credits using TAS tools

## References

- **EXPLOIT_VERIFICATION.md:** Detailed exploit chain and byte layout
- **gen_lab_ace_save.py:** Save file generator (uses main_struct address)
- **main_struct_analysis.md:** Memory layout documentation
- **TAS_ROUTE_END_CREDITS.md:** Speedrun strategy using exploit
