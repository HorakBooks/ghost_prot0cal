# Ghost Protocol — Game Design Document

**Project:** VOID_SK0LL (Bureau: Ghost Protocol)  
**Platform:** Flipper Zero + Mobile (Phone/Web)  
**Genre:** Cyberpunk Tactical RPG  
**Scope:** Hybrid dual-device gameplay with remote operator framing  

---

## 1. EXECUTIVE SUMMARY

**Ghost Protocol** is a cyberpunk RPG where the player is a *remote operator* hijacking android hosts inside corporate facilities. The **Flipper Zero** displays low-bandwidth telemetry (a signal map), while a **mobile phone** (web app) reconstructs narrative intelligence and schematics from extracted data packets.

The game bridges real-world and digital: the player scans devices in their apartment to unlock upgrades, then possesses android hosts, explores via signal telemetry, extracts encrypted data via turn-based hacking combat, and uses an NFC dump to transfer packets to the phone for analysis and story progression.

---

## 2. CORE VISION & FRAMING

### 2.1 The Reframe

**Before (literal):**  
"You are a netrunner infiltrating a facility."

**After (remote operation):**  
"You are an illegal Bureau operator remotely hijacking android hosts. Your Flipper is a compromised signal console. Your phone reconstructs the truth from extracted data."

### 2.2 Design Philosophy

- **Flipper = Signal Telemetry**
  - ASCII grid = signal map compression
  - Enemies = threat signatures  
  - Fog = signal loss zones
  - Combat = remote command execution

- **Phone = Bureau Analysis OS**
  - Rich visuals, schematics, full dialogue
  - Decodes encrypted data packets
  - Story delivery + lore + strategy hints

- **Apartment = Real-World Hub**
  - Optional but rewarding
  - Scan home devices for upgrades
  - Never required for progression

---

## 3. SYSTEMS OVERVIEW

### 3.1 Telemetry Grid (Flipper Exploration)

**What it is:**  
A top-down ASCII grid (21×7 tiles, as implemented in explore_map.h) representing signal nodes in a facility. Player moves with arrow keys, encounters trigger events.

**Tile Types:**
- `.` — Walkable floor (signal clear)
- `#` — Wall / signal obstruction
- `@` — Player character (android host)
- `E` — Enemy encounter (threat signature)
- `N` — NPC / signal beacon
- `D` — Data item / signal anomaly
- `>` — Exit / next area

**Movement:**  
Cardinal directions (up/down/left/right). Collision stops movement at walls. Stepping on event tiles triggers combat, dialogue, or item pickup.

### 3.2 Host System

The player's android host has:
- **Type:** Maintenance, Security, or Courier (each has different stats)
- **HP:** Health (restored by items or returning to apartment)
- **Access Level:** 0–3 (affects which doors unlock, enemies encountered)
- **Current Mood:** Compromised flag (affects story)

Host type determines:
- Combat ability pool (security has more offensive abilities)
- Environmental interactions (maintenance can hack doors)
- NPC reactions (courier is less suspicious)

### 3.3 Combat System (Reinterpreted)

**What it means:**  
Turn-based *remote command execution* over unstable signal. Not visual combat — hacking routines against threat signatures.

**Combat Abilities:**
- **ICE Breaker** — Defensive hack (8-14 DMG, bypasses enemy DEF, costs 2 EN)
- **EMP Burst** — Overload (4-8 DMG, stuns enemy, costs 3 EN)
- **Neural Spike** — System attack (12-20 DMG, costs 5 EN)

**Combat Result:**  
Victory → drop **Data Packet** (encrypted intelligence from that enemy). Defeat → lose HP; can retry or return to apartment to heal.

### 3.4 Data Packet System

After each combat, the defeated enemy drops a packet:

```
{
  packet_id: "DRN-K7",        // Unique identifier
  encryption_level: 2,         // 0–3, higher = more rewards
  grants_flag: FLAG_COURIER,   // Story flag unlocked after decode
  analyzed: false              // Becomes true after phone analysis
}
```

**Purpose:**  
- Collect up to 8 packets
- Dump via NFC to phone
- Phone decodes packet → unlocks story flags, schematics, dialogue
- Return to Flipper with new knowledge

### 3.5 Scanner System (Reinterpreted)

**NFC** — Data packet dump  
Trigger: Menu button in Flipper explore/combat  
Action: Creates URL to phone app with packet payload  
Result: Phone decodes packet, shows story content, returns flag

**Sub-GHz** — Credential extraction  
Trigger: Event tile or story checkpoint  
Action: Captures access credentials (faction codes, door keys)  
Result: Unlocks new facility areas, NPC dialogue

**Infrared** — Environmental signal  
Trigger: Special tiles or NPC interactions  
Action: Extracts environmental hints (camera locations, guard patterns)  
Result: Provides tactical advantage, reveals hidden items

### 3.6 Alert Level System

Global escalation meter (0–3):
- **Level 0:** Normal encounters
- **Level 1:** +1 extra enemy per encounter
- **Level 2:** Enemies have +2 HP, +1 defense
- **Level 3:** Boss-tier enemy spawns, time pressure

Alert rises when:
- Player takes damage
- Combat lasts >3 turns
- Certain dialogue choices
- Entering restricted areas

Alert resets when:
- Returning to apartment
- Major story checkpoint
- Extracting critical packet

---

## 4. GAME LOOP (UPDATED)

```
START
  ↓
APARTMENT (optional)
  └─ Scan devices for upgrades/signals
  ↓
POSSESS HOST
  └─ Select android type (Maintenance/Security/Courier)
  ↓
EXPLORE (Flipper telemetry grid)
  ├─ Move via arrow keys
  ├─ Encounter enemies / NPCs / items
  └─ Progress through facility
  ↓
ENCOUNTER EVENT
  ├─ Combat → Remote command execution
  ├─ NPC Dialogue → Story branching
  └─ Item pickup → Inventory
  ↓
COMBAT → VICTORY
  └─ Collect DataPacket
  ↓
NFC DUMP → PHONE
  └─ Packet decoded on Bureau OS
  ↓
BUREAU ANALYSIS (Phone Web App)
  ├─ View schematics
  ├─ Read NPC dialogue / lore
  ├─ Unlock story flags
  └─ Get strategic hints
  ↓
RETURN TO FLIPPER
  └─ Apply knowledge (unlock doors, new dialogue options)
  ↓
GAME OVER (All packets extracted) or LOOP
```

---

## 5. MILESTONES

### M1–M5 (Complete)
- Title screen, story intro, dialogue system, combat engine, UI polish

### M6: Telemetry Grid + Movement
- Top-down ASCII exploration (21×7 grid)
- Arrow-key movement + collision detection
- Basic enemy encounter (Corp Droid)
- Host possession UI

### M7: Data Packet System
- Drop packets after combat victory
- Inventory tracking (max 8 packets)
- Packet struct with encryption levels

### M8: NFC Dump Mechanic
- Menu button to dump packets
- Transition to phone mockup
- Flag application on return

### M9: Host System
- Possess different android types
- Type-specific abilities in combat
- Access level gating

### M10: Scanner Reinterpretation
- Sub-GHz credential extraction
- IR environmental hints
- NFC packet dump

### M11: Alert Level / Escalation
- Dynamic difficulty scaling
- Escalating enemy encounters
- Time pressure mechanics

### M12: Pause Menu + Save/Load System
**New Scene: ScenePauseMenu**
- Single Back button press → Pause exploration, open menu
- Double Back button press (within 300ms) → Close game
- Menu options: Continue, Save Game, Load Game, Settings
- Save file structure with player stats, area ID, position, playtime

**Save Data:**
```c
typedef struct {
    Player player;           // HP, energy, inventory, abilities
    uint8_t current_area_id;
    uint8_t explore_x;
    uint8_t explore_y;
    uint32_t playtime_seconds;
    char timestamp[20];      // "2026-04-13 11:23"
} SaveFile;
```

**Features:**
- Multiple save slots (up to 4)
- Quick-save on area transition
- Load game from title screen or pause menu
- Persistent progress tracking
- Double-tap safety (prevent accidental exit)

### M13: Apartment Layer
- Real-world device scanning
- Upgrade unlocks (HP, EN, abilities)
- Optional story content

### M14: Phone Bureau OS (External)
- Web app for packet decoding
- Schematics, full dialogue, lore
- Mobile-responsive design

---

## 6. DESIGNING ASCII EXPLORATION LEVELS

### 6.1 Tile Reference

```
.   Walkable floor
#   Wall / obstruction
@   Player (starting position)
E   Enemy encounter
N   NPC / story beacon
D   Data item / signal anomaly
>   Exit to next area
!   Hazard (signal disruption, damage on entry)
$   Treasure (health item, energy restore)
```

### 6.2 Map Format (Text-Based Definition)

Create a `.txt` or `.h` file for each level:

```
FACILITY_LEVEL_01 (21 wide × 7 tall — examples below shown narrower for readability)

##########
#.......#
#.E...N.#
#.......#
#...#...#
#.E.#.E.#
#@......#
##########
```

**Rules:**
- Exactly 21 tiles wide, 7 tiles tall (MAP_W × MAP_H in explore_map.h — every row must be exactly 21 chars)
- Must have one `@` (player start)
- Must have at least one `>` (exit) or `E` (end encounter)
- Walls `#` must form valid corridors (no isolated islands)
- Max 4 enemies per level (keeps Flipper memory low)

### 6.3 Entity Placement Rules

**Enemy Encounters (E):**
- Spread 2+ tiles apart (avoid clustering)
- Never directly blocking exit
- Distribute by difficulty (early easier, later harder)

**NPCs (N):**
- Place in "safe zones" (surrounded by `.`)
- Never block critical path
- One NPC per 2–3 levels

**Items (D, $):**
- Hidden corners, off main path (optional, rewarding exploration)
- Max 2 per level

**Exits (>):**
- One per level at the end
- Clear line of sight to `@` or near final encounter

### 6.4 Level Design Workflow

**Step 1: Sketch in Figma (or paper)**
```
21×7 grid with tiles drawn
Mark start (@), encounters (E), NPCs (N), exit (>)
Draw walls (#) for corridors
Test pathfinding: can player reach exit without softlock?
```

**Step 2: Convert to ASCII String**
```
##########
#.......#
#.E...N.#
#.......#
#...#...#
#.E.#.E.#
#@......#
##########
```

**Step 3: Add to Code (`explore/explore_map.h`)**
```c
static const char* LEVEL_01_TILES[] = {
    "##########",
    "#.......#",
    "#.E...N.#",
    "#.......#",
    "#...#...#",
    "#.E.#.E.#",
    "#@......#",
    "##########",
};

typedef struct {
    uint8_t x, y;
    uint8_t enemy_type;     // 0=Corp Droid, 1=Drone, 2=Sentry
    uint8_t alert_bonus;    // raises alert when encountered
} LevelEntity;

static const LevelEntity LEVEL_01_ENTITIES[] = {
    {2, 2, ENEMY_CORP_DROID, 1},
    {2, 5, ENEMY_CORP_DROID, 1},
    {6, 5, ENEMY_SURVEILLANCE_DRONE, 2},
    {6, 2, ENEMY_NPC_ZERO_K, 0},   // NPC, not enemy
};
```

### 6.5 Example Levels

**Level 01: Entry Vestibule (Tutorial)**
```
##########
#@.......#
#.......>#
#.......#
#.......#
#.......#
#.......#
##########
```
One long corridor, empty, teaches movement.

**Level 02: Security Hub (1 Enemy)**
```
##########
#@...N..#
#...#...#
#.E.#...#
#...#...#
#.......#
#.......>
##########
```
One Corp Droid, one NPC (ZER0-K providing hints).

**Level 03: Server Room (Multi-Enemy, Branching)**
```
##########
#@......#
#..#E.#.#
#..#.....
#E.#...N#
#..#.E.##
#..#...>#
##########
```
3 enemies, forced to navigate around central obstruction.

---

## 7. DESIGNING CHOICE-BASED DIALOGUE

### 7.1 Dialogue Tree Structure

Each dialogue tree is a **graph** where nodes are **scenes** and edges are **choices**.

```
Node 0 (Root)
├─ Text: "ZER0-K: You in, V0ID?"
├─ Choices:
│  ├─ [0] "Ready. What's the contract?"
│  │  └─ → Node 1 (Brief)
│  └─ [1] "Not interested."
│     └─ → Node 2 (Rejection)

Node 1 (Brief)
├─ Text: "ZER0-K: Facility on the east side. Three guards."
├─ Choices:
│  ├─ [0] "Stealth approach?"
│  │  └─ → Node 3 (Stealth branch)
│  ├─ [1] "Direct assault?"
│  │  └─ → Node 4 (Assault branch)
│  └─ [2] "What's the pay?"
│     └─ → Node 5 (Negotiation)

Node 3 (Stealth)
├─ Text: "ZER0-K: You'll need to disable the alarm first."
├─ Story Flags Set: FLAG_STEALTH_PATH
├─ Choices: [End scene, back to exploration]
```

### 7.2 Dialogue Node Format (Code)

```c
typedef struct {
    uint16_t node_id;
    const char* speaker;              // "ZER0-K", "GUARD", "PHONE"
    const char* text;                 // Main dialogue text
    uint32_t story_flags_set;         // Flags to activate (bitmask)
    uint32_t story_flags_require;     // Flags required to see this node
    uint8_t choice_count;
    DialogueChoice choices[4];        // Up to 4 choices
} DialogueNode;

typedef struct {
    const char* text;                 // Choice button text
    uint16_t next_node_id;            // Where this choice leads
    uint32_t flags_set_on_choice;     // Flags set when chosen
} DialogueChoice;
```

### 7.3 Story Flags (Bitmask)

Flags are **uint32_t** bitmasks. Each bit represents a story state:

```c
#define FLAG_ALLIED_ZERO_K      (1 << 0)   // Player allied with handler
#define FLAG_STEALTH_PATH       (1 << 1)   // Chose stealth approach
#define FLAG_COMBAT_AGGRESSIVE  (1 << 2)   // Chose direct combat
#define FLAG_EXTRACTED_SENTRY   (1 << 3)   // Defeated security sentry
#define FLAG_FACILITY_LOCKED    (1 << 4)   // Facility doors sealed
#define FLAG_BETRAYED           (1 << 5)   // ZER0-K revealed as mole
```

**Usage in Dialogue:**
```c
{
    node_id: 10,
    speaker: "ZER0-K",
    text: "ZER0-K: You've gone deeper than expected.",
    story_flags_set: 0,
    story_flags_require: FLAG_EXTRACTED_SENTRY,  // Only show if sentry defeated
    choice_count: 2,
    choices: [
        {
            text: "Who else knows about this?",
            next_node_id: 11,
            flags_set_on_choice: 0
        },
        {
            text: "Are you working for them?",
            next_node_id: 12,
            flags_set_on_choice: FLAG_BETRAYED  // Sets betrayal flag
        },
    ]
}
```

### 7.4 Writing Dialogue for the Flipper

**Constraints:**
- FontSecondary = ~21 chars per line
- Max 3–4 lines visible at once (screen is 64px tall)
- One scrollable paragraph = ~40–60 chars total

**Good Dialogue (Flipper-native):**
```
ZER0-K: Corp's moving faster
than expected.

Where are you?
```
(23 chars per line, 2 paragraphs, fast to read)

**Bad Dialogue (Too long for Flipper):**
```
ZER0-K: The facility infrastructure
is more complex than our initial
reconnaissance indicated and I'm
concerned that the security protocols
may have been upgraded.
```
(Needs scrolling, breaks immersion on tiny screen)

**Rule:** If dialogue is longer than 80 chars, move it to the phone. Example:

**Flipper screen:**
```
ZER0-K: Sentry's access level
changed. You need a workaround.

[A] Hack the door
[B] Ask the phone
```

**Phone screen (when player chooses [B]):**
```
ZER0-K - FULL BRIEF
"The security sentry you encountered was
upgraded with new access protocols last week.
Standard hacking won't work. However, if you
can extract the main server's crypto key from
the south corridor, you can forge a fake
credential and bypass the sentry entirely..."
```

### 7.5 Branching Examples

**Example 1: Simple Binary Branch (Stealth vs. Combat)**

```
Node 0 (Arrival)
├─ "You're at the facility. How do you enter?"
├─ [A] "Sneak past the guards" → Node 1
└─ [B] "Create a distraction" → Node 2

Node 1 (Stealth Success)
├─ Text: "You avoid detection. Now in the lobby."
├─ Sets: FLAG_STEALTH_PATH
└─ End (return to exploration)

Node 2 (Combat Incoming)
├─ Text: "Guards converge on your position. Combat imminent."
├─ Sets: FLAG_COMBAT_AGGRESSIVE, alert_level += 2
└─ → Trigger enemy encounter (2 Corp Droids)
```

**Example 2: Conditional Dialogue (Gated by Prior Choice)**

```
Node 5 (Reunion with ZER0-K, Later)
├─ Text: "ZER0-K appears on comms."
├─ Choices vary based on story_flags_require:
│
├─ IF (story_flags & FLAG_STEALTH_PATH):
│  └─ "You move like a ghost. Impressive."
│     → Node 6a (Praise branch)
│
└─ IF (story_flags & FLAG_COMBAT_AGGRESSIVE):
   └─ "You're loud. Efficient, but loud."
      → Node 6b (Criticism branch)
```

### 7.6 Dialogue Writing Workflow

**Step 1: Outline the Tree (on paper or Figma)**
```
Start
├─ Ally or Betray?
│  ├─ Ally → Safe path
│  │  ├─ Stealth
│  │  ├─ Technical hack
│  │  └─ Bribe
│  └─ Betray → Risky path
│     └─ Combat + escape
```

**Step 2: Write Node Content**
- Speaker name
- Short, punchy text (Flipper-native)
- 2–4 choices per node
- Flags set and required

**Step 3: Map to Code**
```c
static const DialogueNode DIALOGUE_TREE[] = {
    // Node 0
    {
        .node_id = 0,
        .speaker = "ZER0-K",
        .text = "You're at the facility.\nHow do you enter?",
        .story_flags_set = 0,
        .story_flags_require = 0,
        .choice_count = 2,
        .choices = {
            {.text = "Sneak", .next_node_id = 1, .flags_set = FLAG_STEALTH},
            {.text = "Fight", .next_node_id = 2, .flags_set = FLAG_COMBAT},
        }
    },
    // Node 1
    {
        .node_id = 1,
        .speaker = "PHONE",
        .text = "Stealth engaged.\nNo alerts detected.",
        .story_flags_set = FLAG_STEALTH_PATH,
        .story_flags_require = 0,
        .choice_count = 1,
        .choices = {
            {.text = "[Continue]", .next_node_id = 3, .flags_set = 0},
        }
    },
    // ... etc
};
```

**Step 4: Test & Iterate**
- Walk through each path
- Verify all flags apply correctly
- Check for broken branches (orphaned nodes)
- Ensure text fits on screen

### 7.7 Dialogue Best Practices

**DO:**
- One idea per message (short sentences)
- Use speaker names (ZER0-K, PHONE, NPC)
- Set meaningful flags (don't over-branch)
- Test all paths

**DON'T:**
- Write paragraphs (Flipper can't display them)
- Use unclear pronouns (player might lose context)
- Branch too deeply (>3 levels gets hard to track)
- Leave unused nodes (clean up orphans)

---

## 8. TECHNICAL ARCHITECTURE

### 8.1 File Structure

```
ghost_protocol/
├── ghost_protocol.c              (main loop + scene dispatch)
├── game_state.h                  (core structs: Host, DataPacket, etc.)
├── application.fam
│
├── dialogue/
│   ├── dialogue_tree.h
│   └── dialogue_tree.c
│
├── combat/
│   ├── combat_engine.h
│   └── combat_engine.c
│
├── explore/                      (NEW)
│   ├── explore_map.h             (tile definitions, levels)
│   ├── explore_movement.c        (input handling, collision)
│   └── explore_events.c          (enemy/NPC encounters)
│
└── phone/                        (EXTERNAL, not in firmware)
    └── Bureau OS web app
```

### 8.2 Game State Struct (Updated)

```c
typedef struct {
    // Current host
    HostType current_host_type;
    uint8_t current_host_hp;
    uint8_t current_host_max_hp;
    uint8_t access_level;

    // Exploration
    uint8_t map_x, map_y;          // Player position on grid
    uint8_t current_level;         // Which level (0–10+)

    // Packets
    DataPacket packets[8];
    uint8_t packet_count;

    // Escalation
    uint8_t alert_level;           // 0–3

    // Story
    uint32_t story_flags;          // Bitmask of unlocked flags

    // Combat
    CombatState combat;

    // Dialogue
    uint16_t current_dialogue_node;

} GameState;
```

---

## 9. DESIGN RULES & CONSTRAINTS

### Flipper Display (128×64)

- **Top half (0–31px):** Exploration map OR dialogue OR combat
- **Bottom half (32–63px):** UI controls, menus, ability lists
- **Font:** FontSecondary = ~21 chars width, ~6px height
- **Max text lines visible:** 3–4 lines before scroll required

### Performance

- Levels: 21×7 ASCII grid (147 bytes per level)
- Max entities: 8 per level (4 enemies + 4 items/NPCs)
- Dialogue tree: Max 50 nodes per conversation
- Total app size: <100 KB (Flipper constraint)

### Real-World Gameplay (Apartment)

- Optional, never required
- Scanning device = roll for random signal
- Max 1 signal per play session (prevents farming)
- Reward: +10 HP, +1 EN, or story hint

---

## 10. NEXT STEPS

1. **Finalize Level 1–3 designs** (sketch in Figma or on paper)
2. **Write core dialogue tree for M6** (possession → first exploration)
3. **Code M6: Telemetry grid + movement**
4. **Test with real Flipper hardware**

---

## APPENDIX: FLAG REFERENCE

| Flag | Meaning | Set By | Used For |
|------|---------|--------|----------|
| `FLAG_ALLIED_ZERO_K` | ZER0-K is your ally | M4 dialogue | Dialogue branches, story ending |
| `FLAG_STEALTH_PATH` | Chose stealth approach | Dialogue choice | Enemy spawning, guard patrol hints |
| `FLAG_COMBAT_AGGRESSIVE` | Chose direct combat | Dialogue choice | Alert level boost, reinforcements |
| `FLAG_EXTRACTED_SENTRY` | Defeated security sentry | M6 combat victory | Access level unlock, boss recognition |
| `FLAG_FACILITY_LOCKED` | Facility sealed by Bureau | Event trigger | Game-over condition check |
| `FLAG_DATA_CHIP_RETRIEVED` | Core data extracted | M7+ | Victory condition, phone bureau unlock |
| `FLAG_BETRAYED` | ZER0-K is enemy | Dialogue/event | Alternate ending, hostile NPC spawns |

---

**Last Updated:** 2026-04-09  
**Editor:** User  
**Status:** Living Document — Edit as design evolves

