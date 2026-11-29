# Mission Authoring Guide — Bureau: Gh0st Protocol

**How to build one self-contained mission file that the engine plays.**

This is the practical manual. If you want the *why* behind the structure,
see `ARCHITECTURE.md`. If you just want to make a mission, start here and
copy `MISSION_TEMPLATE.md`.

---

## 0. The one rule that keeps this from breaking

A mission file holds **content (data)**, never **behavior (code)**.

- ✅ *This* map, *these* enemy stats, *this* dialogue, *these* pickups.
- ❌ Never a copy of the combat loop, the renderer, or dialogue drawing.

The **engine** (`combat/`, `dialogue/`, `explore/`, the scene views)
provides the *verbs* — how combat works, how a map draws, how dialogue
branches. Your mission file provides the *nouns* — the specific content
plugged into those verbs. Fix a mechanic once, in the engine; add content
freely, one mission file at a time.

**Three homes for everything** (memorize this):

| Thing | Lives in | Example |
|---|---|---|
| Unique mission content | the mission file (flash `const`) | this mission's map + its NPC's lines |
| Constant identity | shared content (flash `const`) | ZER0-K's name/portrait |
| Anything that *changes* | the **save file** (`story_flags`) | "is ZER0-K allied?", "vault mapped?" |

A mission **reads** flags to decide what to show, and **writes** flags on
completion. That write is the story thread to the next mission.

---

## 1. The mission contract (`mission.h`)

Every mission file `#include`s this and exposes exactly one `Mission`. These
types are the *engine additions* this format needs — add them to a real
`mission.h` when you wire the engine. (Types marked *(exists)* are already
in the codebase and are reused as-is.)

```c
#pragma once
#include "game_state.h"                 // Player, DialogueNode, story flags (exists)
#include "explore/explore_map.h"        // MapArea, NpcSpawn (exists)
#include "dialogue/dialogue_tree.h"     // DialogueNode, DialogueChoice (exists)

// Which kit a mission needs. The start menu shows/greys entries from this.
typedef enum {
    MissionFlipper = 0,   // base game — no module required
    MissionDrone,         // needs the Video Game Module
    MissionWiFi,          // needs the WiFi dev board
} MissionType;

// ---- COMIC CUTSCENE ------------------------------------------------------
// One panel = one full-screen beat. Advance with OK, back up with Back.
typedef struct {
    const uint8_t* image;      // 1-bit XBM, 128x64 full screen (NULL = text-only)
    uint16_t       img_w, img_h;
    const char*    caption;    // narration box; '\n' splits lines (<=21 ch/line)
    const char*    speaker;    // speech-bubble name (NULL = no bubble)
    const char*    speech;     // speech-bubble text (<=21 ch/line)
} ComicPanel;

typedef struct {
    const ComicPanel* panels;
    uint8_t           panel_count;   // keep to 3-6 for pacing
} Cutscene;

// ---- PER-MISSION ENEMY STAT BLOCK ---------------------------------------
// The mission's own enemies. A map tile references one by index.
typedef struct {
    const char* name;              // "AUGNET Sentry"
    uint8_t     hp_max;
    uint8_t     attack_min, attack_max;
    uint8_t     defense;           // flat reduction (ICE Breaker bypasses)
    const uint8_t* portrait;       // XBM (NULL = no portrait)
    uint16_t    portrait_w, portrait_h;
} EnemyTemplate;

// ---- MAP PICKUPS (loot / items / intel) ---------------------------------
typedef struct {
    uint8_t     x, y;              // tile position (must match its tile in the map)
    char        tile;              // visual: 'C' chip '$' medkit 'D' data 'I' intel
    uint32_t    grants_flag;       // flag set on pickup (0 = none)
    const char* pickup_msg;        // explore status line, <=23 chars
} MapItem;

// ---- END SCREEN ----------------------------------------------------------
typedef struct {
    const char* title;             // "MISSION COMPLETE" / "EXTRACTION FAILED"
    const char* summary;           // 1-2 short outcome lines ('\n' to split)
    const char* reward_line;       // "+120cr  ICE Breaker Mk II"
} EndScreen;

// ---- THE MISSION --------------------------------------------------------
typedef struct {
    // IDENTITY
    const char* id;                // "m01_vault" — unique, stable
    const char* title;             // shown in the mission menu
    MissionType type;

    // AVAILABILITY (gating on the save)
    uint32_t    require_flags;     // ALL must be set to unlock (0 = always)
    uint32_t    forbid_flags;      // NONE may be set (0 = ignore)

    // OPENING
    const Cutscene* intro_comic;   // comic intro (NULL = skip)
    uint8_t         briefing_node; // ZER0-K briefing dialogue node id (0 = skip)

    // WORLD
    const MapArea*  areas;         // this mission's maps
    uint8_t         area_count;
    uint8_t         start_area;    // index into areas[] where the player begins

    // CONTENT
    const EnemyTemplate* enemies;  uint8_t enemy_count;
    const MapItem*       items;    uint8_t item_count;
    const DialogueNode*  dialogue; uint8_t dialogue_count;

    // CLOSING
    uint32_t         grants_flags; // flags SET on completion (the story write)
    const EndScreen* end_screen;
    const Cutscene*  outro_comic;  // comic outro (NULL = skip)
    uint8_t          debrief_node; // ZER0-K debrief dialogue node id (0 = skip)
    const char*      next_mission; // id this unlocks (NULL = campaign end)
} Mission;

// The engine looks missions up here (registry in mission_registry.c).
const Mission* mission_get(const char* id);
```

The play order the engine runs for a mission:

```
intro_comic → briefing_node → EXPLORE (areas + items + enemies + npc dialogue)
            → [mission objective met] → grants_flags written to save
            → end_screen → outro_comic → debrief_node → unlock next_mission
```

---

## 2. Section-by-section: what to write

Fill these in the order they play. Each maps to one field (or table) above.

### 2.1 Briefing from ZER0-K

Two pieces: an optional **comic intro** (`intro_comic`) for mood, then a
**briefing dialogue node** (`briefing_node`) where ZER0-K states the job and
the player can ask questions.

- Keep briefing text Flipper-native: `<=21` chars/line, 3 lines/screen.
- End the briefing on a choice that drops into exploration
  (`next_node_id = 0` ends dialogue → engine enters the map).
- Set a flag here if you want later missions to know the player was briefed.

```c
// Briefing node lives in THIS mission's dialogue[] table.
{ .id = M01(1), .speaker_name = "ZER0-K",
  .text = "Vault run. Sec 9.\nGet in, pull the\nAUGNET key, get out.",
  .choice_count = 2,
  .choices = {
    { .choice_text = "> On it.",        .next_node_id = 0 },      // → explore
    { .choice_text = "> The layout?",   .next_node_id = M01(2) },
  }},
```

`M01(n)` is a numbering macro (see §3) so mission node IDs never collide.

### 2.2 Maps

Missions own their maps as a `MapArea[]` (existing type). Rules:

- **Exactly 21 wide × 7 tall.** Every row is 21 chars — a short row reads
  past the string in flash. (Verify before commit.)
- Player start is `start_area` + that area's `spawn_x/spawn_y` (the `@` is
  drawn from live position, *not* placed in the tile data).
- Tiles: `#` wall · `.` floor · `+` area exit · `|`/`-` interior passage ·
  entities `T H A E S C N K W` · items use their `MapItem.tile`.
- Connect areas with `exit_n/s/e/w` (area index or `NO_EXIT`).
- Max `MAX_NPCS` (6) NPCs per area; keep enemies to ~4/area for memory.

### 2.3 Content found in the map (items / inventory)

Placed loot is the `items[]` table. Each entry sits on a tile and, on
pickup, optionally sets a flag and clears itself to floor.

- **Inventory is flags + counters, not an object list.** A key = a flag
  (`grants_flag`). Currency = `player.credits`. Consumables/packets use the
  `Player` fields already defined in `game_state.h`.
- Keep `pickup_msg` `<=23` chars (it shows on the explore status line).
- Hide the good stuff off the main path — reward exploration, never block it.

```c
static const MapItem M01_ITEMS[] = {
  { .x=5,  .y=3, .tile='$', .grants_flag=0,             .pickup_msg="Medkit +10 HP" },
  { .x=17, .y=2, .tile='I', .grants_flag=FLAG_D_INTEL,  .pickup_msg="Skimmed intel!" },
};
```

### 2.4 Combat

Enemies are the mission's `enemies[]` stat blocks; a map tile triggers a
fight with one of them. The **combat engine** resolves the fight — you only
supply stats and placement.

- Tune around the player's kit: ICE Breaker bypasses defense, so a
  high-`defense` enemy *forces* it; a glass cannon punishes slow play.
- Put the hardest fight near the objective, not blocking the entrance.
- A boss is just an `EnemyTemplate` with high HP/defense + a portrait.

```c
static const EnemyTemplate M01_ENEMIES[] = {
  { .name="Corp Droid",  .hp_max=14, .attack_min=2, .attack_max=4, .defense=2 },
  { .name="AUGNET Sentry",.hp_max=30, .attack_min=4, .attack_max=7, .defense=5,
    .portrait=SENTRY_XBM, .portrait_w=32, .portrait_h=32 },
};
```

### 2.5 NPC character setup

An NPC is an `'H'` tile plus a row in the area's `npcs[]` table mapping its
position to the dialogue node it opens. Same `'H'` glyph, any number of
distinct people — the table decides who.

```c
.npcs = {
  { .x=8,  .y=4, .node_id = M01(10) },   // NEXUS, the tech
  { .x=13, .y=2, .node_id = M01(20) },   // a nervous guard
},
.npc_count = 2,
```

- Recurring characters (ZER0-K, NEXUS): reference their shared identity;
  only their *this-mission lines* live here.
- New one-off characters: define them entirely in this file.

### 2.6 Dialogue for each NPC

Each NPC's conversation is a little tree of `DialogueNode`s in this
mission's `dialogue[]` table. Reuse the existing node/choice format.

- `<=21` chars/line, `\n` to split; keep a screen to 3 lines + choices.
- 1–3 choices per node; `next_node_id = 0` ends the conversation.
- Gate lines with `required_flag`; set state with `grants_flag`.
- If a line runs long, move the detail to the phone (see the GDD's
  "80-char rule") and keep the Flipper line punchy.
- A choice can launch a scan (`leads_to_scan` + `scan_type`, e.g. WiFi) or a
  fight (`leads_to_combat` + enemy) — that's how NPCs hand off to mechanics.

### 2.7 Mission end screen

`end_screen` is the results card shown when the objective is met. Keep it to
a title, a one/two-line summary, and a reward line.

```c
static const EndScreen M01_END = {
  .title       = "MISSION COMPLETE",
  .summary     = "AUGNET key extracted.\nNo alarms tripped.",
  .reward_line = "+120cr  Vault schematic",
};
```

Write a *failure* variant too if the mission can be failed (detected, drone
lost) — same struct, different title/summary, and a different `grants_flags`
outcome.

### 2.8 Debrief from ZER0-K + the next mission

After the end screen (and optional `outro_comic`), the `debrief_node` is
ZER0-K reacting to how it went and pointing at what's next. Then
`next_mission` names the mission this unlocks.

- Branch the debrief on the flags you just set (`required_flag`): praise a
  clean run, needle a loud one. This is where the story *remembers*.
- `grants_flags` is the mechanical handoff; `next_mission` is the menu
  handoff; the debrief is the *emotional* handoff. Use all three.
- `next_mission = NULL` ends the campaign (or a chapter).

### 2.9 Comic-book cutscenes

Cutscenes (`intro_comic`, `outro_comic`) are arrays of `ComicPanel`s shown
full-screen, advanced with OK. On the Flipper's mono screen a panel is a
1-bit **XBM** image plus an optional caption box and speech bubble.

**Making panel art:**
1. Draw at **128×64, 1-bit** (pure black/white — no grey).
2. Export as **XBM** (most editors, or ImageMagick: `convert panel.png
   panel.xbm`). You get a C byte array.
3. Paste the array into the mission file (or an `assets/` companion) and
   point `ComicPanel.image` at it with the right `img_w/img_h`.

**Panel guidance:**
- 3–6 panels per cutscene. This is punctuation, not a movie.
- Caption box = narration ("NILONZ CITY. 03:00."). Speech bubble =
  character line. Use one or the other per panel, rarely both.
- For **drone missions on the VGM**, panels can be higher-res colour — but
  that art lives on the RP2040 side; the Flipper-side mono panels above are
  the baseline every mission can use.
- Text-only panel: leave `image = NULL` and just set `caption` for a quick
  title card ("ONE WEEK LATER").

```c
static const ComicPanel M01_INTRO_PANELS[] = {
  { .image=NULL, .img_w=0, .img_h=0, .caption="NILONZ CITY\n03:00" },
  { .image=RAIN_ROOF_XBM, .img_w=128, .img_h=64,
    .speaker="ZER0-K", .speech="You're late,\nV0IDER." },
  { .image=DRONE_LAUNCH_XBM, .img_w=128, .img_h=64,
    .caption="The rig hums.\nSignal goes thin." },
};
static const Cutscene M01_INTRO = { M01_INTRO_PANELS, 3 };
```

---

## 3. Flag discipline (do this or missions will fight)

- **Namespace node IDs per mission.** Define one macro at the top:
  `#define M01(n) (100 + (n))` → mission 1's nodes are 101…199, mission 2
  uses `#define M02(n) (200 + (n))`, etc. No two missions ever collide.
- **Partition story flags into banks.** You're already near 32 bits in one
  `uint32_t`. Split by domain — `flags_core`, `flags_drone`, `flags_wifi` —
  so a WiFi mission's flags can't stomp a drone mission's. Add each new
  `FLAG_*` to the bank that owns it, with a comment naming the mission.
- **Name flags for *state*, not *action*:** `FLAG_VAULT_MAPPED`, not
  `FLAG_DID_SCAN`. Later missions ask "is it mapped?", not "did they scan?".

---

## 4. Plugging the mission into the engine

1. Save the file as `missions/m01_vault.c` (copy from `MISSION_TEMPLATE.md`).
2. Add its `extern const Mission M01_VAULT;` and a pointer to it in
   `mission_registry.c`'s table.
3. The start menu iterates the registry, filtered by `type` vs the attached
   kit and by `require_flags`/`forbid_flags` vs the save — available
   missions appear, the rest stay hidden/greyed.
4. Selecting it runs the play order from §1. `next_mission` chains the campaign.

That's the whole loop: **write one file, add one registry line.** The engine
never changes to add a mission.

---

## 5. Pre-flight checklist

- [ ] Every map row is exactly 21 chars; each area has a reachable exit/objective.
- [ ] `start_area` + spawn lands the player on a floor tile, not a wall/entity.
- [ ] Every `'H'` tile has a matching `npcs[]` entry; every item tile has a
      matching `items[]` entry.
- [ ] All dialogue `next_node_id`s resolve (no orphan nodes); long lines
      moved to the phone.
- [ ] Node IDs use this mission's `Mxx(n)` macro; no cross-mission collisions.
- [ ] New `FLAG_*`s added to the correct bank, named for *state*.
- [ ] `grants_flags` set on completion; `next_mission` points somewhere real
      (or `NULL` on purpose).
- [ ] Cutscene art is 128×64 1-bit XBM with correct `img_w/img_h`.
- [ ] Mission is completable by a player who owns **only** the Flipper (unless
      it's explicitly a Drone/WiFi mission).

---

## 6. Constraints cheat-sheet

| Thing | Limit |
|---|---|
| Map grid | 21 × 7, every row exactly 21 chars |
| Text line (FontSecondary) | ~21 chars |
| Dialogue node text | 96 chars total (`DIALOGUE_TEXT_LEN`) |
| Choices per node | 1–3 (`MAX_CHOICES`) |
| NPCs per area | 6 (`MAX_NPCS`) |
| Enemies per area | ~4 (memory) |
| Explore status line | ~23 chars |
| Comic panel | 128 × 64, 1-bit |
| App size | keep the whole `.fap` < 100 KB |
```
