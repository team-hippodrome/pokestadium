# Pokémon Stadium TAS Route: End Credits Glitch

## Goal

Beat Pokémon Stadium to **end credits** as quickly as possible using the **Lab PC List buffer overflow exploit**.

**Estimated Time:** < 5 minutes (including loading and navigation)

---

## Exploit Overview

### The Vulnerability

The Lab PC List screen has a **buffer overflow** that corrupts the TableView controller when:
1. Box 12 count is set to `21` (exceeds 20-entry limit)
2. The 21st Pokémon entry reads from Controller Pak data
3. A crafted GbPokemonRecord (stored as OT names) corrupts memory

### Result

By setting the corrupted TableView's loop count to `2`, we:
- Skip the corrupted N64 category (Controller Pak)
- Load Party + GB categories normally
- Proceed directly to **end credits** without any gym battles or Pokémon catching

---

## Route Breakdown

### Phase 1: Preparation (0:00–0:30)

**What:** Generate the exploit save file

```bash
python3 gen_lab_ace_save.py --addr 0x80200000 -o lab_ace.sav
```

**Key Details:**
- Generates a valid Pokémon Red `.sav` file (32 KB)
- Embeds exploit bytes in box 12's OT names
- Box 12 count = `21` (triggers overflow)
- Checksum is valid (emulator will load it)

**TAS Setup:**
1. Build a clean Pokémon Red ROM (US version)
2. Create save with `gen_lab_ace_save.py`
3. Load in emulator (e.g., BizHawk with PJ64 core)

---

### Phase 2: Game Load (0:30–1:00)

**What:** Boot the game and load the save

**Input Sequence:**
1. Start emulator with save loaded
2. Game loads with Bulbasaur + Rattata in party
3. Continue from last location (Pokémon Center)

**Verification:**
- Party should show: Bulbasaur (Lv 5), Rattata (Lv 3)
- Current box should be 12
- No battles or catching needed

---

### Phase 3: Navigate to Lab PC (1:00–2:30)

**What:** Move through the Pokémon Center to Lab PC

**Menu Navigation:**
1. Exit initial dialogue (if any)
2. Walk to the PC in the Lab (top-left area of Pokémon Center)
3. Talk to the PC / activate Lab PC screen

**Expected State:**
- Lab PC List screen opens
- Shows three categories: Party (at top), GB boxes, N64 boxes
- Current box (12) is auto-selected

---

### Phase 4: Trigger the Overflow (2:30–3:00)

**What:** Select box 12 and cause the buffer overflow

**Input Sequence:**
1. Navigate to **Box 12** (should be current/highlighted)
2. The screen loads box 12 with **21 Pokémon** (instead of valid max 20)
3. When `LabPCList_LoadAllBoxes` processes entries 0–20:
   - Entry 20 overflows the PointerList
   - Reads from Controller Pak ByteMatrix row 0
   - Writes crafted BattleMon at `main_struct + 0x12C`
   - **Corrupts `unk_144` (TableView controller)**

**Corruption Results:**
- `unk_144.unk_00` → `main_struct + 0x0E4` (category array) ← **Restored (safe)**
- `unk_144.unk_08` → `2` (loop count) ← **Skips N64 category**

**Visible Behavior:**
- Screen may flicker or show corruption artifacts
- UI elements may display incorrectly
- Scroll through the list to trigger full corruption

---

### Phase 5: Navigate to End Credits (3:00–4:30)

**What:** Proceed through the corrupted menu to credits

**Mechanics:**
1. The corrupted TableView now only processes **Party + GB** (loop count = 2)
2. The N64 category is skipped (would cause crash if processed)
3. Navigate through the box list as normal
4. Exit the Lab PC screen

**Expected Behavior:**
- Boxes load without crashing despite corruption
- Exiting the screen triggers credits sequence
- No battles required

---

### Phase 6: Ending Sequence (4:30–5:00)

**What:** Game automatically transitions to end credits

**Sequence:**
1. After exiting Lab PC or at a natural game state transition
2. `State_RunCredits` is called (either directly or via game flow)
3. Credits roll
4. **Victory screen appears**

**Win Condition:** End credits sequence completes

---

## Save File Details

### Generated Exploit Bytes

The script creates box 12 with:

```
Count:         21 (triggers overflow)
Species 0–19:  0x99 (Bulbasaur)
Species 20:    terminator (0xFF)

Records 0–19:  Standard Bulbasaur box records (0x21 bytes each)

OT Names 0–1:  Standard "RED"
OT Names 2:    **EXPLOIT PAYLOAD** (21 bytes from GbPokemonRecord)
  OT[0]: 15 00 01 05 00 00 00 00 00 00 00
  OT[1]: 00 00 00 00 00 00 00 00 00 00 80
  OT[2]: 20 00 E4 00 00 00 00 00 00 00 02

OT Names 3–19: Standard "RED"
Nicknames:     Standard "BULBASAUR"

Checksum:      Valid (0x6F computed from bank 0 data)
```

### Payload Bytes Explained

The OT names encode a corrupted BattleMon:

| Byte | Meaning | Value | Effect |
|------|---------|-------|--------|
| 0x15 (OT[1][10]) | GbRec.unk_18 high byte | `0x80` | unk_144.unk_00 = 0x802000E4 (high 16 bits) |
| 0x16 (OT[2][0])  | GbRec.unk_18 low byte  | `0x20` |  |
| 0x17 (OT[2][1])  | GbRec.unk_1A high byte | `0x00` | unk_144.unk_00 = 0x802000E4 (low 16 bits) |
| 0x18 (OT[2][2])  | GbRec.unk_1A low byte  | `0xE4` |  |
| 0x1D (OT[2][7])  | GbRec.pp[0] | `0x00` | unk_144.unk_08 = 0x00000002 (loop count, big-endian) |
| 0x1E (OT[2][8])  | GbRec.pp[1] | `0x00` |  |
| 0x1F (OT[2][9])  | GbRec.pp[2] | `0x00` |  |
| 0x20 (OT[2][10]) | GbRec.pp[3] | `0x02` |  |

---

## Emulator Configuration

### Recommended Setup

**PJ64 (Project64) with Pokémon Stadium US 1.0:**

```
ROM:       pokestadium-us.z64
Save:      lab_ace.sav (generated)
Core:      Recompiler
Plugins:   
  - Graphics: Jabo's plugin (or GLideN64)
  - Audio:    Jabo's plugin
  - Input:    Default
Cheats:    None required
```

### Save Format Conversion

If your emulator expects a different save format:

**BizHawk (NES/SNES/GB):**
- `.sav` files are raw binary (compatible)

**VBA (Game Boy):**
- `.sav` files are raw binary (compatible)

**PJ64:**
- N64 saves: `.zip`, `.pj`, or separate `.sra` per game
- Link Pokémon Red save via "Load Save File" in Pokémon menu

---

## Verification Checklist

Before running the TAS, verify:

- [ ] `gen_lab_ace_save.py` runs without errors
- [ ] Generated save is exactly 32768 bytes
- [ ] Box 12 count is `21` (checked via hex editor or script output)
- [ ] Checksum in save is valid (matches game's calculation)
- [ ] Emulator loads the save without corruption warnings
- [ ] Party shows Bulbasaur + Rattata (correct Pokémon)
- [ ] Current box auto-selects to 12

---

## Optimization Tips

### Input Timing

1. **Minimize menu navigation:** Use directional input to reach Lab PC quickly
2. **Box selection:** Scroll directly to Box 12 (no extra selections)
3. **Trigger overflow:** As soon as Box 12 loads, the overflow occurs
4. **Exit sequence:** Hold input to skip through credits

### Routing Decisions

1. **No battles required:** Skip all gym interactions
2. **No item collection:** Only use party Pokémon
3. **Direct to Lab:** Shortest path from starting location

### Emulation Speed

- Run at **100% speed** (1.0x) to avoid desync
- Use **frame-perfect inputs** for menu navigation
- Record with **uncompressed video** for clarity

---

## Expected Save State Snapshots

### After Loading Save

```
Player:     RED
Party:      Bulbasaur (Lv 5), Rattata (Lv 3)
Current Box: 12 (index 11)
Location:   Pokémon Center
```

### After Overflow (During Lab PC Load)

```
Box 12 count: 21 (exceeds limit)
Entry 0–19:   Normal Bulbasaur (box format)
Entry 20:     Overflow pointer read from CtrPak data
```

### After Corruption (unk_144 Modified)

```
unk_144.unk_00: 0x802000E4 (category array pointer)
unk_144.unk_08: 0x00000002 (loop count = process Party + GB only)
Result:         N64 category skipped → no crash
```

### Final State

```
Game Flow:  Lab PC → Credits
Battles:    0
Pokémon Caught: 0
Time:       ~5 minutes (including setup + game load)
```

---

## Troubleshooting

### "Save doesn't load"

- **Cause:** Checksum is incorrect
- **Fix:** Regenerate with `gen_lab_ace_save.py` and verify output

### "Box 12 shows wrong Pokémon"

- **Cause:** Gen 1 save format mismatch
- **Fix:** Ensure ROM is **Pokémon Red (US)**, not Blue or Japanese

### "Lab PC crashes on load"

- **Cause:** Emulator doesn't support the overlapped corruption
- **Fix:** Ensure emulator is **PJ64** or **BizHawk** with accurate N64 emulation

### "No end credits trigger"

- **Cause:** Overflow didn't corrupt unk_144 correctly
- **Fix:** Check emulator RAM at `main_struct + 0x144` for expected values

---

## References

- [EXPLOIT_VERIFICATION.md](./EXPLOIT_VERIFICATION.md) — Detailed exploit analysis
- [main_struct_analysis.md](./src/fragments/lab_pc_list/main_struct_analysis.md) — Struct layout documentation
- [gen_lab_ace_save.py](./gen_lab_ace_save.py) — Save generator script
- [LabPCList_BuildWidget](./src/fragments/lab_pc_list/lab_pc_list_1CEA00.c#L3626) — Widget initialization code
