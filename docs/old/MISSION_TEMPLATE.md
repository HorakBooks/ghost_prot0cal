# Mission Template — copy this to build a new mission

Copy the code block below into `missions/mXX_yourname.c`, then find every
`EDIT:` and fill it in. Read `MISSION_AUTHORING_GUIDE.md` alongside it — each
section here maps to a numbered section there.

> Kept in Markdown on purpose so the Flipper build doesn't compile it before
> `mission.h` exists. Paste it into a real `.c` file when the engine contract
> is wired.

```c
// mXX_yourname.c — ONE self-contained mission (DATA ONLY, no engine logic).
//
// Play order the engine runs:
//   intro_comic → briefing_node → EXPLORE → grants_flags → end_screen
//                → outro_comic → debrief_node → next_mission
//
// Fill every EDIT:. Delete sections you don't use (set the field to NULL/0).

#include "mission.h"

// ============================================================
// 0. NODE-ID NAMESPACE  (§3 — prevents cross-mission collisions)
// ============================================================
// EDIT: pick a unique 100-block per mission. Mission 3 -> 300.
#define MX(n) (300 + (n))

// ============================================================
// 1. BRIEFING + NPC DIALOGUE  (§2.1, §2.6)
// ============================================================
// This mission's whole dialogue tree: ZER0-K's briefing, every NPC's
// conversation, and ZER0-K's debrief. All node IDs use MX(n).
static const DialogueNode MX_DIALOGUE[] = {

    // ---- ZER0-K BRIEFING (briefing_node) ----
    { .id = MX(1), .speaker_name = "ZER0-K",
      .text = "EDIT: the job in 3\nshort lines. Get in,\ndo X, get out.",
      .choice_count = 2,
      .choices = {
        { .choice_text = "> On it.",      .next_node_id = 0 },        // 0 = to EXPLORE
        { .choice_text = "> Details?",    .next_node_id = MX(2) },
      }},
    { .id = MX(2), .speaker_name = "ZER0-K",
      .text = "EDIT: one extra\nbeat of detail, then\nback to work.",
      .choice_count = 1,
      .choices = {
        { .choice_text = "> Understood.", .next_node_id = 0 },
      }},

    // ---- NPC #1 (opened from the map npcs[] table) ----
    { .id = MX(10), .speaker_name = "EDIT_NAME",
      .text = "EDIT: first line.\n<=21 chars per line,\n3 lines max.",
      .choice_count = 2,
      .choices = {
        { .choice_text = "> Ask something", .next_node_id = MX(11) },
        { .choice_text = "> Leave",         .next_node_id = 0 },
      }},
    { .id = MX(11), .speaker_name = "EDIT_NAME",
      .text = "EDIT: reply. Set a\nflag here if it\nmatters later.",
      .choice_count = 1,
      .choices = {
        { .choice_text = "> ...", .next_node_id = 0, .grants_flag = 0 /*EDIT*/ },
      }},

    // ---- ZER0-K DEBRIEF (debrief_node) — branch on how it went (§2.8) ----
    { .id = MX(90), .speaker_name = "ZER0-K",
      .text = "EDIT: reaction to the\nrun. Point at what's\nnext.",
      .choice_count = 1,
      .choices = {
        { .choice_text = "> Next.", .next_node_id = 0 },
      }},
};

// ============================================================
// 2. MAPS  (§2.2)  — every row EXACTLY 21 chars
// ============================================================
static const MapArea MX_AREAS[] = {
    {
        .tiles = {
            "#####################",
            "#...................#",
            "#....H.........I....#",   // EDIT: H=npc, I=item, A/E/S=enemy, etc.
            "#...................#",
            "#.........A.........#",
            "#...................#",
            "#####################",
        },
        .exit_n = NO_EXIT, .exit_s = NO_EXIT, .exit_e = NO_EXIT, .exit_w = NO_EXIT,
        .spawn_x = 10, .spawn_y = 1,
        .name = "EDIT: AREA NAME",
        // §2.5 — map each 'H' tile to a dialogue node above.
        .npc_count = 1,
        .npcs = {
            { .x = 5, .y = 2, .node_id = MX(10) },
        },
    },
    // EDIT: add more areas and connect them with exit_n/s/e/w = area index.
};

// ============================================================
// 3. ENEMIES  (§2.4)  — stats only; the combat engine runs the fight
// ============================================================
static const EnemyTemplate MX_ENEMIES[] = {
    { .name = "EDIT Enemy", .hp_max = 14, .attack_min = 2, .attack_max = 4,
      .defense = 2, .portrait = NULL, .portrait_w = 0, .portrait_h = 0 },
    // EDIT: a boss? high hp_max + defense + a portrait XBM.
};

// ============================================================
// 4. MAP ITEMS / LOOT  (§2.3)  — position must match a tile above
// ============================================================
static const MapItem MX_ITEMS[] = {
    { .x = 15, .y = 2, .tile = 'I', .grants_flag = 0 /*EDIT*/,
      .pickup_msg = "EDIT <=23 chars" },
};

// ============================================================
// 5. COMIC CUTSCENES  (§2.9)  — 3-6 panels, advance with OK
// ============================================================
static const ComicPanel MX_INTRO_PANELS[] = {
    { .image = NULL, .img_w = 0, .img_h = 0,
      .caption = "EDIT: title card\ntext" },
    { .image = NULL /*EDIT: &YOUR_XBM*/, .img_w = 128, .img_h = 64,
      .speaker = "ZER0-K", .speech = "EDIT: a line\nhere." },
};
static const Cutscene MX_INTRO = { MX_INTRO_PANELS, 2 };

static const ComicPanel MX_OUTRO_PANELS[] = {
    { .image = NULL, .img_w = 0, .img_h = 0,
      .caption = "EDIT: closing\nbeat" },
};
static const Cutscene MX_OUTRO = { MX_OUTRO_PANELS, 1 };

// ============================================================
// 6. END SCREEN  (§2.7)
// ============================================================
static const EndScreen MX_END = {
    .title       = "MISSION COMPLETE",
    .summary     = "EDIT: outcome in\n1-2 short lines.",
    .reward_line = "EDIT: +Ncr  reward",
};

// ============================================================
// 7. THE MISSION  — ties it all together and is what the engine reads
// ============================================================
const Mission MX_MISSION = {
    // IDENTITY
    .id    = "mXX_yourname",          // EDIT: unique, stable
    .title = "EDIT: MENU TITLE",
    .type  = MissionFlipper,          // EDIT: MissionDrone / MissionWiFi if a module mission

    // AVAILABILITY (§gating)
    .require_flags = 0,               // EDIT: flags that must be set to unlock
    .forbid_flags  = 0,               // EDIT: flags that must NOT be set

    // OPENING
    .intro_comic   = &MX_INTRO,       // or NULL to skip
    .briefing_node = MX(1),           // or 0 to skip

    // WORLD
    .areas      = MX_AREAS,
    .area_count = sizeof(MX_AREAS) / sizeof(MX_AREAS[0]),
    .start_area = 0,

    // CONTENT
    .enemies        = MX_ENEMIES,
    .enemy_count    = sizeof(MX_ENEMIES) / sizeof(MX_ENEMIES[0]),
    .items          = MX_ITEMS,
    .item_count     = sizeof(MX_ITEMS) / sizeof(MX_ITEMS[0]),
    .dialogue       = MX_DIALOGUE,
    .dialogue_count = sizeof(MX_DIALOGUE) / sizeof(MX_DIALOGUE[0]),

    // CLOSING
    .grants_flags = 0,                // EDIT: flags SET on completion (the story write)
    .end_screen   = &MX_END,
    .outro_comic  = &MX_OUTRO,        // or NULL
    .debrief_node = MX(90),           // or 0
    .next_mission = NULL,             // EDIT: "mYY_next" or NULL to end the campaign
};
```

## After you fill it in

1. Save as `missions/mXX_yourname.c`.
2. In `mission_registry.c` add `extern const Mission MX_MISSION;` and a
   pointer to it in the registry table.
3. Run the **Pre-flight checklist** in the guide (§5) — especially "every map
   row is 21 chars" and "every 'H'/item tile has a matching table entry".
4. Playtest the whole chain: intro → briefing → explore → end → debrief.
