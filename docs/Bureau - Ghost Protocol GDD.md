---
title: "Bureau: Ghost Protocol — Game Design Document"
aliases:
  - Ghost Protocol GDD
  - Bureau GDD
  - VOID_SK0LL
tags:
  - gdd
  - flipper-zero
  - ghost-protocol
  - nilonz
  - horakbooks-interactive
status: draft
version: 0.4
platform: Flipper Zero
studio: HorakBooks Interactive
created: 2026-11-29
updated: 2026-11-29
---

# Bureau: Ghost Protocol — Game Design Document

> [!abstract] Pitch
> A cyberpunk infiltration RPG for the Flipper Zero and your phone. **The device is the prop.** You are an illegal Bureau operator, and the Flipper in your hand is a compromised signal console running **Ghost_Protocol**: a covert process that hijacks android hosts inside secure buildings. You never see through the android's eyes. Ghost_Protocol rebuilds the building as a rough terminal map from side channels, and you steer the host through it while raising as little suspicion as possible. Win hacking battles, extract encrypted data, dump it to your phone, and let the **Phone Bureau OS** reconstruct the truth. Get paid, then do it again.

> [!info] Sources merged into this document
> | Source | Date | Authority |
> |---|---|---|
> | **Ben's canon decisions** | 2026-11-29 | **Highest.** GDD v1 is the direction (see [[#3. Canon Decisions]]) |
> | `GAME_DESIGN_DOCUMENT.md` (GDD v1) | 2026-04-09 | **The design direction:** remote operator, hosts, data packets, alert, apartment, Phone Bureau OS, save/load |
> | **Game code**: `HorakBooks/REVER` `origin/main` @ `fb91b1d` | 2026-07-11 | Source of truth for what is *built* (values, tiles, flags). Its story and framing are placeholder |
> | `GHOST_PROTOCOL_DESIGN.html` | 2026-07 | Hardware design rules (Gate / Reward / Beacon), screen budget, characters |
> | `docs/MISSION_AUTHORING_GUIDE.md` + `MISSION_TEMPLATE.md` | 2026-07-11 | Mission file structure and constraints |
> | Copilot concept notes | 2026-11-29 | Android possession, hacking ability list, player tiers, desktop editors, expansion modules |
>
> Where the sources disagree, see [[#3. Canon Decisions]].

---

## 1. At a Glance

| Field | Value |
|---|---|
| Title | Bureau: Ghost Protocol (codename VOID_SK0LL) |
| Studio | HorakBooks Interactive |
| Universe | Nilonz (HorakBooks transmedia setting) |
| Platform | Flipper Zero, official firmware 1.5.1 (API 88.x) + phone web app (Phone Bureau OS); the player's computer for clue drops |
| Display | 128 × 64 px, 1-bit monochrome |
| Controls | D-pad, OK, Back |
| Genre | Cyberpunk remote-infiltration RPG: terminal NetHack-style exploration, turn-based hacking combat, ARG |
| Player | Illegal Bureau operator running **Ghost_Protocol** on a compromised Flipper |
| Core loop | Take the job → possess a host → explore the signal map → hack, extract data packets → dump to phone → decode → get paid → repeat |
| Language / build | C, Flipper SDK via ufbt |
| Build status | Playable prototype: title, intro, ZER0-K dialogue, 4-room facility, 3 enemies + boss, NPCs, IR / NFC beacon / BadUSB hardware moments |

---

## 2. Design Pillars

1. **The device is the prop.** The Flipper is a compromised signal console running Ghost_Protocol. Every screen should feel like covert remote-ops equipment: transmissions, reconstructions, intercepts, decrypts.
2. **Low-fidelity on purpose.** The operator never sees through the android's eyes. The coarse ASCII map *is* the fiction: Ghost_Protocol infers the building from side channels so it doesn't trip security.
3. **Real hardware is the mechanic.** NFC, IR, Sub-GHz and USB are in-character tools used on real objects. This is what makes it a *Flipper* game.
4. **A scan never hard-blocks.** Every hardware moment is a **Gate** (with a costlier fallback), a **Reward** (a bonus on top), or a **Beacon** (a payoff that broadcasts out). Players without the right object can still finish.
5. **The world leaks into reality.** Intel lands on the player's real phone and computer (NFC web pages, typed decrypts, the Phone Bureau OS).
6. **Flipper + phone is the base kit.** The phone is required: the Phone Bureau OS is where packets are decoded and the story moves forward. Accessories and custom modules add missions and secrets, never the main story.
7. **Content is data, not code.** Missions are data files plugged into one engine. Fix a mechanic once; add missions freely.
8. **Readable at 128 × 64.** Short lines, 3 px leading, one idea per screen; long text moves to the phone.

---

## 3. Canon Decisions

### Decided (Ben, 2026-11-29)

> [!success] GDD v1 (`GAME_DESIGN_DOCUMENT.md`) is the direction
> Where the sources disagree on the big picture, the April GDD v1 wins. The built prototype is a starting point, not canon.

| # | Topic | Decision |
|---|---|---|
| 1 | **Player framing** | You are an **illegal Bureau operator remotely hijacking android hosts** inside secure buildings. The Flipper is a **compromised signal console**. The in-world hijacking process is called **Ghost_Protocol**. |
| 2 | **Devices** | Flipper Zero + phone web app (**Phone Bureau OS**). **The phone is required:** story progress runs through it. |
| 3 | **Exploration** | A 21 × 7 ASCII grid you walk around: a terminal, NetHack-style map. The grid is the console's *reconstruction* of the building, not a camera feed (see [[#6. Exploration (Ghost_Protocol Signal Map)]]). |
| 4 | **Story** | Ben writes it. The prototype's story is placeholder. A desktop game editor for writing missions, NPC chats, maps, objects and hardware moments is planned (see [[#15. Desktop Editor Requirements (planned)]]). |
| 5 | **Story flags** | Need a plan that fits the new design. The GDD v1 flags (ALLIED_ZERO_K, STEALTH_PATH, BETRAYED, …) and the code's flags have to be reconciled (see [[#Story flag plan (proposal)]]). |
| 5b | **Missions & DLC** | All missions ship as data files on the SD card, the main campaign included; DLC is a new mission file (see [[#Mission files & DLC (planned approach)]]). |
| 5c | **Distribution** | The full game is free on the Flipper Apps Catalog. DLC lives on the HorakBooks website (Bureau: Ghost_Prot0col section). |
| 5d | **Phone Bureau OS content** | Web pages HorakBooks builds and hosts; each mission's pages are published and tested with the mission. |

### Still open

| # | Topic | Code (built) | Other sources | Proposed |
|---|---|---|---|---|
| 6 | **Setting** | SkyTone owns Nilonz City, year 2229 | Design HTML: MegaCorp / Sector 7 / 2089. GDD v1: none | SkyTone / Nilonz / 2229 |
| 7 | **Names** | Player GHOST, handle V0IDER; handler ZER0-K | GDD v1: V0ID. Design HTML: ZERO-K | Operator handle TBD; keep ZER0-K |
| 8 | **The Bureau** | — | GDD v1: "illegal Bureau operator" | What the Bureau is, and whether the operator belongs to it or uses its tech |
| 9 | **Boss** | Sec. Sentry guards the vault | Design HTML: boss AI **ARCHON** | Decide once the story is written |
| 10 | **Tile set** | `T H A E S C N K \| - +` | GDD v1: `@ E N D > ! $` | Merge: keep the code's tiles, add GDD v1's `D` data, `!` hazard, `$` cache |
| 11 | **Exits** | `+` doors link rooms N/S/E/W | GDD v1: `>` exit tile | `+` doors between rooms; `>` for the mission exit |
| 12 | **Run structure** | One facility, "last run" | GDD v1: "game over when all packets are extracted, or loop" | Campaign of jobs; Ben's story decides |
| 13 | **Milestone numbering** | Code comments: M7 scans … M10 fonts | GDD v1: M6–M14 | Track by feature (see [[#16. Roadmap & Feature Status]]) |

---

## 4. Setting & Story

> [!info] Setting (proposed, see open decision #6)
> **Year 2229.** SkyTone corporation owns Nilonz City, and the corps own everything. SkyTone's city wears a mask of freedom and optimism over a darker reality. Citizens are users; dissent is a terms-of-service violation. Underground, netrunners, fixers and street surgeons keep things moving.

> [!note] Story: Ben is writing it
> The player is an **illegal Bureau operator** who never sets foot in the target building. From a safe location, they run **Ghost_Protocol** on a compromised Flipper to hijack android hosts inside. Everything below the line is the **prototype story** in the current build. It was written for the old on-site netrunner framing, so treat it as raw material, not canon.

**Prototype story (placeholder):** GHOST (handle V0IDER), a rogue netrunner, takes a contract from handler **ZER0-K**: one corp facility, the **AUGNET** core, three security layers. Corp Droids patrol the lower floors, drones sweep the roof, a Sentry guards the vault. It's the last run, then disappear.

**Prototype hooks worth keeping an eye on**
- The Data Card decrypt: target is AUGNET core, floor 9; the vault cipher rotates hourly; insider contact **MERIDIAN**; *do not trust ZER0-K's timeline*.
- DASH's street tip: the north fence drops at 3 AM.
- The guard can be bribed, or bluffed with "Level 3" clearance.
- Endings: **RETREATED** ("You vanished into Nilonz's dark grid") or **FLATLINED** ("Signal lost. V0IDER is gone.").

### Cast

| Character | Role | Where | Notes |
|---|---|---|---|
| **The operator** | Player | Off site, via Ghost_Protocol | Illegal Bureau operator. Handle TBD (prototype: GHOST / V0IDER). Prototype stats: 20 HP, 8 EN, 50 CR. |
| **ZER0-K** | Handler | Briefing, terminals | Cool, professional, possibly hiding something. Player can ally with or refuse. |
| **MERIDIAN** | Insider / informant (`N`) | Facility | Offers the Data Card. |
| **DASH** | Street contact (`H`) | Entry Vestibule (8,4) | Sample data-driven NPC; gives the patrol-gap tip. |
| **GUARD** | Checkpoint NPC | Security Corridor | Bribe or bluff. |
| **ARCHON** | Boss AI (design only) | Vault | Watches everything; not in the code yet. |

### Story flags in the current build (legacy)

These 12 flags are what the prototype uses today. They get replaced by the plan in [[#Story flag plan (proposal)]].

| Flag | Set when |
|---|---|
| `FLAG_ALLIED_ZERO` | Agreed to help ZER0-K |
| `FLAG_PAID_GUARD` | Bribed the checkpoint guard |
| `FLAG_TRIGGERED_ALARM` | Set off a security alarm |
| `FLAG_DATA_CHIP` | NFC scan success: got the data chip |
| `FLAG_ACCESS_CREDS` | Sub-GHz scan: intercepted credentials |
| `FLAG_CORP_BROADCAST` | IR scan: intercepted corporate signal |
| `FLAG_HACKED_TERMINAL` | Hacked the corp terminal |
| `FLAG_BOSS_WARNED` | The boss AI was warned about the player |
| `FLAG_JOB_INTEL` | IR scan: decoded ZER0-K's hidden dossier |
| `FLAG_HAS_CHIP` | Picked up the Signal Chip (NFC beacon) |
| `FLAG_HAS_DATACARD` | Informant gave the Data Card (BadUSB clue) |
| `FLAG_STREET_TIP` | DASH shared the patrol-gap tip |

### Factions (planned)
- **SkyTone**: owner of Nilonz, the ultimate antagonist.
- **AUGNET**: the first target facility / corp division.
- **The Bureau**: the illegal operator network the game is named for (GDD v1). Role in story TBD.
- Hidden factions unlocked through Tier 3 content.

---

## 5. Gameplay Loop

```mermaid
flowchart TD
    A[Apartment hub<br/>optional: scan home devices<br/>for upgrades] --> B[Briefing]
    B --> P[Possess a host<br/>Maintenance · Security · Courier]
    P --> X[Explore the Ghost_Protocol<br/>signal map]
    X --> E{Encounter}
    E -->|NPC| D[Dialogue · story branch]
    E -->|Threat| C[Hacking battle<br/>remote command execution]
    E -->|Item / object| S[Pickup or hardware scan<br/>Gate / Reward / Beacon]
    D --> X
    S --> X
    C -->|Win| K[Encrypted data packet]
    K --> X
    X --> N[NFC dump to phone]
    N --> OS[Phone Bureau OS<br/>decode packets · schematics<br/>lore · hints · story flags]
    OS --> R[Back to the Flipper<br/>new doors, new dialogue]
    R --> X
    X --> O[Objective met · extract]
    O --> G[Debrief · get paid · next job]
    G --> A
```

**Per mission**
1. Optional: visit the apartment and scan home devices for an upgrade or signal (max 1 per session).
2. Briefing on the Flipper, with the long version on the phone.
3. Possess an android host; its type sets abilities, access and how suspicious NPCs are.
4. Explore the signal map tile by tile; bump NPCs, terminals, items and threats.
5. Hacking battles drop encrypted data packets; the alert level rises if you're sloppy.
6. Dump packets to the phone over NFC; the Phone Bureau OS decodes them into story, schematics and flags.
7. Use what you learned back on the Flipper (new doors, new choices), meet the objective, extract.
8. Debrief: credits, story flags, the next job.

---

## 6. Exploration (Ghost_Protocol Signal Map)

> [!abstract] Why the map looks like a terminal
> Ghost_Protocol does **not** drive the android through its main functions: no camera feed, no direct sensor reads, no direct motor control. Using those would light up the building's security. Instead it works through side channels and workarounds, and from those it builds a **base layout** of the interior: walls, doors, objects, people. That reconstruction is the ASCII grid. It is coarse because it is inferred, and that is what lets the operator steer the host with as little suspicion as possible.

Framing (GDD v1): the grid is a compressed signal map, walls are signal obstructions, enemies are threat signatures, fog is signal loss. Areas are **21 × 7 tiles**, drawn at 6 × 8 px per tile, and linked by `+` doors. Play is turn-based and terminal-like, closer to NetHack than to an action game.

> [!question] Design implications to consider (proposals, not decisions)
> - **Fog of war:** tiles start unknown and fill in as Ghost_Protocol reconstructs them around the host.
> - **Going loud:** briefly using the android's real camera or sensors reveals more of the map, but raises the alert level.
> - **Uncertain readings:** some tiles show as `?` until confirmed (person or object?), which makes scouting matter.
> - **Host cover:** acting out of character for the host type (a Courier opening a security door) raises suspicion.

### Tile legend

| Tile | Meaning | Status |
|---|---|---|
| `.` | Floor | Built |
| `#` | Wall | Built |
| `+` | Area exit door (loads the linked room) | Built |
| `\|` `-` | Interior passage (walkable door inside a room) | Built |
| `@` | Player | Built (drawn at runtime) |
| `T` | Terminal (locked until access levels exist) | Built |
| `K` | Jack-in terminal (Data Card → BadUSB clue drop) | Built |
| `H` | Human NPC (dialogue; set per area in the NPC table) | Built |
| `N` | Informant contact (MERIDIAN, offers the Data Card) | Built |
| `C` | Signal Chip pickup (NFC beacon) | Built |
| `A` | Android enemy (Corp Droid) | Built |
| `E` | Drone enemy (Surv. Drone) | Built |
| `S` | Security Sentry (boss) | Built |
| `D` | Data item / signal anomaly | Planned (GDD v1) |
| `!` | Hazard (damage on entry) | Planned (GDD v1) |
| `$` | Cache (HP / EN restore) | Planned (GDD v1) |

### Current facility: AUGNET

| # | Area | Exits | Spawn |
|---|---|---|---|
| 0 | ENTRY VESTIBULE | S → 1 | 10,1 |
| 1 | SECURITY CORRIDOR | N → 0, S → 2 | 10,1 |
| 2 | VAULT APPROACH | N → 1, E → 3 | 10,1 |
| 3 | SECURITY STATION | W → 2 | 1,1 |

**0: ENTRY VESTIBULE**
```
#####################
#...................#
#....T..............#
#.............C.....#
#.......H...........#
#...............K...#
##########+##########
```

**1: SECURITY CORRIDOR**
```
##########+##########
#..|.....H..#.......#
#..#........####-####
#..#..A........N....#
#..#####....####-####
#..#.T.|....#.......#
##########+##########
```

**2: VAULT APPROACH**
```
##########+##########
#...................#
#....T.....E........#
#...................+
#...................#
#...................#
#####################
```

**3: SECURITY STATION**
```
#####################
+...................#
#.......#####.......#
#.......#.T.#.......#
#.......##.##.......#
#.........S.........#
#####################
```

### Level design rules
- Every row is exactly 21 characters; 7 rows per area.
- Up to 6 NPCs per area (`MAX_NPCS`), each mapped by position to a dialogue node, so many people can share the `H` tile.
- About 4 enemies per area at most (memory); spread them 2+ tiles apart and never block an exit.
- NPCs go in safe zones and never block the critical path.
- Up to 2 optional items per area, off the main path.
- Walls must form valid corridors; test every path for softlocks.

---

## 7. Hacking Combat

Turn-based **remote command execution** over an unstable signal. The player picks a hacking routine, spends energy (EN), and the threat signature counter-attacks.

### Player (start)

| Stat | Value |
|---|---|
| HP | 20 |
| EN | 8 |
| Credits | 50 |
| Abilities | ICE Breaker, EMP Burst, Neural Spike |

### Abilities (built)

| Ability | Damage | EN | Effect |
|---|---|---|---|
| ICE Breaker | 8–14 | 2 | Bypasses enemy defense |
| EMP Burst | 4–8 | 3 | Stuns the enemy for 1 turn |
| Neural Spike | 12–20 | 5 | Maximum damage |

### Enemies (built)

| Enemy | Tile | HP | Attack | DEF |
|---|---|---|---|---|
| Corp Droid | `A` | 40 | 5–9 | 2 |
| Surv. Drone | `E` | 25 | 7–12 | 0 |
| Sec. Sentry (boss) | `S` | 60 | 4–7 | 5 |

### Rules (built)
- EN regenerates +1 per turn, up to max.
- After a won fight: +3 HP and +2 EN.
- "NOT ENOUGH ENERGY!" blocks unaffordable abilities.
- Outcomes: ENEMY FLATLINED, YOU ARE FLATLINED, or flee ("Fled into the dark." / "No escape!").
- Layout: portrait on the left, enemy info in the right column.

### Planned expansion
- **More routines (Copilot):** Port Scan, Exploit, Firewall, Decoy, Trace, Packet Flood.
- **More threats:** corporate ICE, defensive AI (ARCHON), automated turrets.
- **Host-type ability pools (GDD v1):** a Security host gets more offensive routines.
- **Data packet drops (GDD v1):** each win drops an encrypted packet (see [[#10. Companion Layer (Phone, Computer, ARG)]]).

> [!question] Ability mapping
> Do the Copilot routines replace or extend the current three? Proposed: Exploit ≈ ICE Breaker, Packet Flood ≈ EMP Burst; **Port Scan** reveals enemy stats, **Firewall** cuts incoming damage, **Decoy** makes the next attack miss, **Trace** lowers the alert level.

### Alert level (planned, GDD v1)

| Level | Effect |
|---|---|
| 0 | Normal encounters |
| 1 | +1 enemy per encounter |
| 2 | Enemies +2 HP, +1 DEF |
| 3 | Boss-tier spawn, time pressure |

- **Rises when:** you take damage, a fight lasts more than 3 turns, certain dialogue choices, or you enter restricted areas (and on `FLAG_TRIGGERED_ALARM`).
- **Resets when:** you return to the apartment, hit a major story checkpoint, or extract a critical packet.

---

## 8. Hosts (core system)

The operator is never physically in the building: **every mission is played through a hijacked android host.** Ghost_Protocol possesses the host and steers it through the reconstructed map. This merges the GDD v1 **Host System** with the Copilot **Android Possession** notes.

| Host type | Strength | Interaction |
|---|---|---|
| **Maintenance** | Hacks doors and terminals | Environmental access |
| **Security** | More offensive combat routines | Passes armed checkpoints |
| **Courier** | Less suspicious | Better NPC reactions |

- **Host stats:** HP (the host's integrity), access level 0–3, and a **compromised** state.
- **Access level 0–3:** gates doors, terminals (`T` is "LOCKED LV0" today) and which threats appear.
- **Benefits of a good host:** restricted zones, employee-only doors, special terminals, passing checkpoints unnoticed.
- **Risks:** a trace / suspicion meter, counter-hacking by security, and losing the host.
- **Compromised:** if security realizes the host is hijacked, the host is burned and the story reacts.
- **Switching hosts (proposal):** jump to another android in range at a cost (time, alert, energy). This could be how players recover from a burned host.

> [!todo] Numbers needed
> Host HP per type, trace meter size and fill rate, what a full trace does (alarm, forced eject, combat), whether host loss ends the mission, and how the operator's own stats (EN, abilities) relate to the host's.

---

## 9. Hardware Integration

### Roles

| Hardware | In-game tool | Pattern | Status | How it plays |
|---|---|---|---|---|
| Infrared (read) | **IR Intercept** | Gate / Reward | ✅ Built | "Point the remote at the Flipper and press any button." Decodes ZER0-K's hidden dossier (`FLAG_JOB_INTEL`). 30 s timeout; skippable. |
| NFC (emulate) | **Signal Chip** | Beacon | ✅ Built | The Flipper becomes an NTAG213 tag; the player's phone taps it and opens horakbooks.com (`FLAG_HAS_CHIP`). |
| USB keyboard | **Data Card** | Lore drop | ✅ Built | At a `K` terminal, plug into a computer, open a text editor, press OK; the decrypt is typed onto the real screen (`FLAG_HAS_DATACARD`). |
| NFC (to phone) | **Packet dump** | Core | Planned (GDD v1) | Send up to 8 encrypted data packets from the Flipper to the Phone Bureau OS, which decodes them into story, schematics and flags. |
| NFC (read) | Keycard / data chip | Gate / Reward | Planned | Tap any contactless card as a keycard (`FLAG_DATA_CHIP`). |
| Sub-GHz (read) | Credential sniffer | Gate | Planned (stub) | Capture an access fob to bypass a guard or turret (`FLAG_ACCESS_CREDS`). Keep it optional. |
| WiFi Dev Board | **Recon Module** | Reward | Planned · Tier 2 | Network intel, extra recon, secret paths. |
| Video Game Module | **Recon Drone Controller** | Reward | Planned · Tier 2 | Drone scouting and mapping; drone missions can use richer cutscene panels. |
| Custom GPIO modules | Radiation Detector, RF Interference Analyzer, Signal Relay, Android Override Adapter, Drone Extensions | Reward | Planned · Tier 3 | Presence unlocks secret missions, factions, gear and endings. |

### The three placement patterns
- 🔒 **Gate:** the scan is the key to progress, but there is always a costlier alternative (fight the Sentry, pay a broker double).
- 🎁 **Reward:** the mission is completable without it; the scan grants a bonus (credits, +damage, a shortcut, a lore reveal).
- 📡 **Beacon:** the player broadcasts outward as a payoff (a chip that opens a briefing site, a clue page, a chapter teaser).

### How a scan is authored
A scan is a special **dialogue choice** (`leads_to_scan = true`, `scan_type = IR / NFC / SubGHz`). On success it sets the granting flag and jumps to `next_node_id`. On skip or timeout the player returns to the offering node, so a scan never softlocks.

> [!note] Mission scan worksheet
> Mission / area · hardware moment · pattern · flag granted · fallback with no object · what the flag unlocks later.

> [!warning] Ethics & firmware
> Modules only need to be *present* to unlock content; nothing performs real-world offensive functions. Hardware-facing APIs (NFC, IR, Sub-GHz) break across firmware updates more often than GUI APIs, so retest them after every firmware release.

### Player tiers

| Tier | Requires | Gets |
|---|---|---|
| **1** | Flipper Zero + phone (Phone Bureau OS) | Full story and all main missions |
| **2** | + official accessories (WiFi Dev Board, Video Game Module) | Extra mission options and systems |
| **3** | + custom GPIO modules | Secret missions, hidden factions, unique gear, alternate endings |

---

## 10. Companion Layer (Phone, Computer, ARG)

### Phone Bureau OS (required; web pages built by HorakBooks)
A set of mobile web pages, built and hosted by HorakBooks, that reconstruct the truth from extracted data: rich visuals, schematics, full dialogue, lore and strategy hints. The phone is required to play. Each mission (main or DLC) has its own pages, published and tested together with the Flipper mission (see [[#Mission files & DLC (planned approach)]]). **Rule:** any dialogue longer than about 80 characters moves to the phone.

### Data packets (planned, GDD v1)
- Each combat win drops an encrypted packet: `packet_id`, `encryption_level` 0–3, `grants_flag`, `analyzed`.
- Carry up to **8**, then **dump via NFC** to the phone.
- The phone decodes them, unlocks story flags, schematics and dialogue, and the knowledge returns to the Flipper (new doors, new choices).

### ARG content (Copilot + built)
- **Built:** the NFC Signal Chip opens horakbooks.com; the Data Card types the AUGNET decrypt into a text editor.
- **Planned:** clues in IR and RF signals, hidden websites, employee emails and documents, data archives, corporate portals; discoverable schematics, security schedules, databases, internal comms.

> [!note] Guideline
> All companion sites and documents belong to fictional organizations (SkyTone, AUGNET) under HorakBooks domains, so nothing can be mistaken for a real company.

---

## 11. Apartment Hub (planned, GDD v1)

The player's real home becomes the safehouse.
- **Optional, never required** for progression.
- Scan home devices: each scan rolls a random signal, max **1 signal per play session** (no farming).
- Rewards: **+10 HP, +1 EN, or a story hint**; upgrades to HP, EN and abilities.
- Returning here resets the alert level and heals.
- The `K` jack-in terminal (Data Card) is the first apartment-style interaction already built.

---

## 12. Progression, Economy & Saving

- **Currency:** credits (CR); start with 50, paid per job, spent on bribes, brokers and gear.
- **Unlocks:** equipment, contacts, missions, storylines, host types.
- **Inventory (built):** Signal Chip, Data Card ("Jack in at a terminal"), Dossier ("AUGNET core, floor 9"), Patrol Intel ("North fence drops 3AM").
- **Story thread:** each mission reads flags to decide what to show and writes flags on completion; that write is the link to the next mission.

### Save / load (planned, GDD v1)
- Up to 4 save slots; quick-save on area transition; load from the title or pause menu.
- Saved: player (HP, EN, inventory, abilities, flags), area, x / y position, playtime, timestamp.
- **Pause:** single Back opens the pause menu (Continue · Save · Load · Settings). Double Back within 300 ms quits (the build currently uses "Hold BACK to quit").

> [!todo] Numbers needed
> Payout per job, bribe and broker prices, gear prices, and access-level thresholds.

---

## 13. Missions, Story Flags & Content Authoring

**The one rule:** a mission file holds **content (data)**, never **behavior (code)**. The engine provides the verbs (combat, map drawing, dialogue); the mission file provides the nouns (this map, these stats, these lines).

**Three homes for everything**

| Thing | Lives in |
|---|---|
| Unique mission content | The mission file (flash `const`) |
| Constant identity (ZER0-K's name, portrait) | Shared content |
| Anything that changes | The save file (flags, counters, inventory; see the flag plan below) |

**A mission contains, in play order:** briefing → maps → items and pickups → combat → NPC setup → NPC dialogue → mission end screen → debrief and next mission → optional comic cutscenes.

**Comic cutscenes:** 3–6 panels, each 128 × 64 1-bit XBM, with either a caption box ("NILONZ CITY. 03:00.") or a speech bubble, rarely both.

### Constraints cheat-sheet

| Thing | Limit |
|---|---|
| Map grid | 21 × 7, every row exactly 21 chars |
| Text line (FontSecondary) | ~29 chars, auto-wrapped by pixel width |
| Dialogue node text | 95 chars (enforced at build time) |
| Choices per node | 1–3 |
| NPCs per area | 6 |
| Enemies per area | ~4 |
| Explore status line | ~23 chars |
| Comic panel | 128 × 64, 1-bit |
| Whole .fap | < 100 KB (story and maps move to SD mission files) |

Full manual: `docs/MISSION_AUTHORING_GUIDE.md` and `docs/MISSION_TEMPLATE.md` in the repo.

### Mission files & DLC (planned approach)

> [!success] Decided (Ben, 2026-11-29)
> - **All missions are data files on the SD card**, the main campaign included, so there is one simple system. The app is the engine (the verbs); mission files are content (the nouns).
> - **The full game is free** on the Flipper Apps Catalog.
> - **DLC is sold or offered on the HorakBooks website**, in a Bureau: Ghost_Prot0col section.
> - **Each mission's Phone Bureau OS pages are web pages HorakBooks builds and hosts.** A DLC's pages are built, published and tested together with its Flipper mission.

**Where the files live**

| Content | Folder on the SD card | How it gets there | Who manages it |
|---|---|---|---|
| **Main campaign** missions | `apps_assets/ghost_protocol/` | Packed inside the app (`fap_file_assets` in `application.fam`) and unpacked automatically the first time the game launches | The app; replaced when the app updates |
| **DLC** missions | `apps_data/ghost_protocol/missions/` | The player downloads it from HorakBooks and copies it over (qFlipper, the Flipper mobile app, or lab.flipper.net) | The player; untouched by app updates |
| **Save file** | `apps_data/ghost_protocol/` | Written by the game | The game |

So installing from the catalog works normally: the player installs the app, launches it once, and the main campaign appears. DLC goes in the data folder because the assets folder is the app's own space and gets replaced on updates.

**How it works**
- **The mission menu lists both folders,** showing or greying each mission by its required flags and kit (Flipper only, Video Game Module, WiFi board).
- **One mission is loaded at a time,** which keeps RAM use low and keeps story text out of the app's code.
- **The editor exports mission files directly:** write a mission, export it, copy it to the SD card, play. The same file goes into the repo (main campaign) or the HorakBooks download (DLC).
- **DLC needs no app update,** as long as it only uses features the engine already has.

**Numbering and flags**
- **Dialogue IDs restart in every mission file.** Missions are never loaded together, so they can't collide. This replaces the mission guide's 101–199 / 201–299 scheme. IDs go 16-bit (up to 65,535) for headroom in big missions.
- **Flags:** the campaign bank keeps a reserved block for DLC, so a DLC mission can't overwrite main-story flags. Mission files refer to flags by name; the registry maps names to slots.
- **Save file:** progress is stored per mission ID, so adding or removing a DLC file never breaks a save.

**Compatibility**
- **Every mission file carries a format version.** If a DLC needs a newer engine feature, the menu says "Requires game update" instead of crashing.

**Phone Bureau OS pages**
- Each mission has its own set of pages on the HorakBooks site (decodes, schematics, lore, hints).
- The Flipper sends the phone to the right page: NFC tap → URL with the mission and packet.
- **Release rule:** a mission (main or DLC) ships only when its Flipper file and its web pages have been tested together.
- **Suggestion:** use unguessable codes in the URLs, so pages are found by playing rather than by browsing the site.

### Publishing on the Flipper Apps Catalog

The catalog's requirements (from its contribution guide):
- **Public, open-source repo.** The app's source code must be in a **public GitHub repository**, under an **open-source license** that allows building and distributing the app. The current repos are private.
- **Builds with uFBT** on the latest Release or Release Candidate firmware.
- **App package:** a 10 × 10 px 1-bit PNG icon, screenshots taken with qFlipper, `README.md`, `changelog.md`, and a `manifest.yml` pull request to the catalog repo pinned to a commit.
- **Review** usually takes 1–2 business days. Every update needs a new version number in `application.fam`.
- **Content rules:** no malware, nothing infringing, nothing that bypasses the Flipper's intended limits.

> [!warning] Decisions needed before publishing
> - **Make the game repo public** and pick a license. Open-source engines with separately licensed story content are common (code under one license, mission files and art under another), but get proper licensing advice for the exact terms.
> - **Paid DLC:** the catalog's contribution guide doesn't mention paid add-ons sold outside the catalog. Ask the catalog moderators before launch whether the free app can point players to DLC on the HorakBooks site.
> - **Main campaign visibility:** because the main campaign is packed into the app, its mission files will be public in the repo. DLC files are not (they only live on the HorakBooks download).

> [!note] Mission authoring guide is now partly out of date
> `docs/MISSION_AUTHORING_GUIDE.md` describes missions as C files compiled into the app (`missions/m01_vault.c` + a registry). The content structure still holds (briefing, maps, items, enemies, NPCs, dialogue, end screen, debrief), but delivery changes to SD files. Update the guide when the loader is built.

### Story flag plan (proposal)

> [!note] The flags follow the story
> Ben is writing the story, so the actual flag list gets written alongside the missions, ideally in the editor. This section is the *system* for organizing flags so missions never fight each other.

**Rules**

1. A flag is a **yes/no fact about the world that later content asks about.** Name it for the state, not the action: `VAULT_MAPPED`, not `DID_IR_SCAN`.
2. **Not everything is a flag:**

| Kind of state | Lives in | Examples |
|---|---|---|
| Yes/no story facts | **Flags** | ZER0-K allied, guard bribed, vault mapped |
| Amounts that go up and down | **Counters** | Alert level 0–3, credits, trace meter, host HP |
| Things you carry | **Inventory** | Data packets (max 8), Signal Chip, Data Card |
| Per-session limits | **Session state** (not saved) | 1 apartment scan per session |

3. **Three banks, split by how long the fact matters:**

| Bank | Lifetime | Holds | Examples |
|---|---|---|---|
| `flags_campaign` (32) | Whole save | Relationships, betrayals, big reveals, mission outcomes later jobs ask about, endings | `ZERO_K_ALLIED`, `ZERO_K_BETRAYED`, `M01_CLEAN_EXTRACTION` |
| `flags_mission` (32) | Cleared when a mission starts | Scratch state inside the current job | `GUARD_BRIBED`, `CREDS_CLONED`, `SENTRY_DOWN`, `PATROL_GAP_KNOWN` |
| `flags_unlocks` (32) | Whole save | Hosts, upgrades, modules, phone pairing | `HOST_COURIER_UNLOCKED`, `MODULE_WIFI_SEEN`, `BUREAU_OS_LINKED` |
| DLC block | Whole save | A reserved range in the campaign bank (or its own bank) for DLC missions | `DLC01_…` |

   When a mission ends, its `grants_flags` copy the outcomes that matter into the campaign bank. That is how one job threads into the next without using up 32 bits after two missions.
4. **One registry.** Every flag is defined once (a `flags.h`, later generated by the editor), with a comment naming the mission or system that owns it.
5. **Data packets carry flags.** A packet's `grants_flag` is set when the Phone Bureau OS *decodes* it, not when it is picked up.

This refines the mission guide's "banks" idea, which split by kit (core / drone / wifi). Splitting by lifetime keeps each bank small; kit-specific flags just carry a comment.

**Reconciling the existing flags**

| Existing flag | From | Proposal |
|---|---|---|
| `FLAG_ALLIED_ZERO` / `FLAG_ALLIED_ZERO_K` | code / GDD v1 | One flag: campaign `ZERO_K_ALLIED` |
| `FLAG_BETRAYED` | GDD v1 | Campaign `ZERO_K_BETRAYED` (fits the prototype hook "don't trust ZER0-K's timeline") |
| `FLAG_STEALTH_PATH` / `FLAG_COMBAT_AGGRESSIVE` | GDD v1 | Drop as choice flags. Stealth vs. loud reads better from the alert level at extraction, saved as an outcome like `M01_CLEAN_EXTRACTION` |
| `FLAG_TRIGGERED_ALARM`, `FLAG_BOSS_WARNED` | code | Replaced by the alert-level counter |
| `FLAG_FACILITY_LOCKED` | GDD v1 | Mission `FACILITY_LOCKDOWN` (e.g. when alert hits 3) |
| `FLAG_EXTRACTED_SENTRY` | GDD v1 | Mission `SENTRY_DOWN` |
| `FLAG_DATA_CHIP_RETRIEVED` | GDD v1 | Mission `OBJECTIVE_SECURED` (every mission has one) |
| `FLAG_PAID_GUARD` | code | Mission `GUARD_BRIBED` |
| `FLAG_ACCESS_CREDS` | code | Mission `CREDS_CLONED` (Sub-GHz) |
| `FLAG_CORP_BROADCAST` | code | Mission `PATROLS_MAPPED` (IR = environmental hints in GDD v1) |
| `FLAG_JOB_INTEL` | code | Mission `DOSSIER_DECODED` |
| `FLAG_HACKED_TERMINAL` | code | Mission `TERMINAL_OWNED` |
| `FLAG_DATA_CHIP` | code | Depends on the story; in GDD v1, NFC becomes the packet dump |
| `FLAG_HAS_CHIP`, `FLAG_HAS_DATACARD` | code | Inventory, not flags |
| `FLAG_STREET_TIP` | code | Mission `PATROL_GAP_KNOWN` |
| *(new)* | GDD v1 systems | Unlocks: `HOST_MAINT_UNLOCKED`, `HOST_SECURITY_UNLOCKED`, `HOST_COURIER_UNLOCKED`, `BUREAU_OS_LINKED`. Campaign: one `Mxx_COMPLETE` per mission |

> [!warning] Technical note (Claude's to handle, no design decision needed)
> Every dialogue screen has an ID number, and the code stores it in a slot that only holds 0–255. With missions as separate SD files (see [[#Mission files & DLC (planned approach)]]), IDs restart in each mission, and the slot gets widened to hold up to 65,535 so even a huge mission fits. Flags get the same treatment: three banks instead of one, plus a DLC block.


---

## 14. UI & Screen Specs

### Typography & layout

| Element | Spec |
|---|---|
| Header | FontPrimary, baseline y = 8, prefixed `> ` (e.g. `> TRANSMISSION`) |
| Header rule | Line at y = 11, full width |
| Body text | FontSecondary (7 px cap height), x = 2 |
| **Body leading** | **10 px baseline-to-baseline (7 px caps + 3 px gap); first baseline y = 21** |
| Max body lines | 4 per screen |
| Bottom rule | Line at y = 62 |
| Action bar | Black box y = 55–63, centered white prompt (`[OK] BEGIN RUN`) |
| Scroll hint | `v` centered at (122, 60) |
| Map tiles | 6 × 8 px |

### Button conventions
- **Up / Down:** scroll text, move the menu cursor
- **D-pad:** move on the map
- **OK:** confirm, use, inject, continue
- **Back:** close, stow, skip, retreat
- **Hold Back:** quit (planned: single Back = pause, double Back = quit)

### Screens

| Screen | Purpose | Leading |
|---|---|---|
| Boot splash | Static + logo cards (2 s each) | — |
| Title | BUREAU / GHOST_PROTOCOL block logo, `> JACK IN_` | — |
| Transmission | Scrolling intro briefing, ends with `[OK] BEGIN RUN` | ✅ 10 px |
| Explore | Map + status line `HP:%d EN:%d \| area` | — |
| Dialogue | Speaker + text + 1–3 choices | Check |
| Combat | Portrait left, enemy column right, ability menu, log | Check |
| IR Intercept | Prompt, SCANNING animation, 30 s timer | 8 px → fix |
| Signal Chip | NFC prompt, `((( o )))` pulse | 8 px → fix |
| Data Card | USB steps, `[OK] Inject [Back] Stop` | 10 px (one 8 px wrapped line) |
| Inventory | Items, CR, `[OK] Use [Back] Close` | Check |
| End | RETREATED / FLATLINED | 8 px → fix |

---

## 15. Desktop Editor Requirements (planned)

A desktop tool so Ben can write and build the game without touching C. Ben may ask Claude to help build it. Its output is the **mission data file** from section 13, so a new mission never needs engine changes.

**What Ben wants to author in it:** mission briefings, NPC chats, maps, objects, and Flipper hardware moments (RF / NFC web links, IR scans, modules).

| Editor | Builds |
|---|---|
| **Mission** | Briefings, objectives, rewards, story branches, conditions, flags read and written |
| **Map** | Paint tiles, doors, walls, NPCs, terminals, objects, security (21 × 7 areas + exits) |
| **NPC / Dialogue** | Characters, dialogue trees (95-char nodes, 1–3 choices) with a live 128 × 64 preview, factions, stats, loot |
| **Hacking Battle** | Routines, threats, stats, AI behavior |
| **Hardware moments** | NFC beacon URLs, IR / Sub-GHz / NFC scans (pattern, flag, fallback), module requirements, tier unlocks |
| **ARG / Phone Bureau OS content** | Secret URLs, data packets and what they decode into, archives, emails, intel pages |
| **Flags** | The single flag registry: every flag, its bank, its owner, and where it's read and set |

> [!tip]
> The flag registry is the spine. Missions, dialogue, packets and scans all connect through flags, so the editor should own the list and generate `flags.h`. `dialogue_pad.html` is obsolete since the game now wraps text itself, but its idea (write text, see it as code) is the seed of the NPC editor.

---

## 16. Roadmap & Feature Status

| Feature | Status |
|---|---|
| Title, boot splash, transmission intro | ✅ Done |
| ZER0-K branching dialogue | ✅ Done |
| Turn-based combat (3 enemies, 3 abilities) | ✅ Done |
| 4-area facility, movement, collision, doors | ✅ Done |
| Sentry boss, guard NPC, quit safety | ✅ Done |
| IR intercept, NFC beacon, BadUSB data card | ✅ Done |
| Data-driven NPC placement (DASH) | ✅ Done |
| Firmware 1.5.1 (API 88) compatibility | ✅ Done (2026-11-29) |
| 10 px leading + word wrap on the transmission screen | ✅ Done (2026-11-29) |
| Dialogue word wrap, dynamic layout, Down-to-scroll | ✅ Done (2026-11-29) |
| 10 px leading on remaining text screens (IR, Signal Chip, End) | ⬜ |
| NFC read scans | ⬜ (stub) |
| Sub-GHz scans | ⬜ (stub) |
| Access levels / terminals | ⬜ |
| Data packets + NFC dump | ⬜ |
| Hosts (core: possess, host types, access, compromised) | ⬜ |
| Signal-map reconstruction (fog of war, uncertain tiles) | ⬜ (proposal) |
| Story flag banks + registry | ⬜ (planned in §13) |
| Alert level | ⬜ |
| Pause menu + save/load | ⬜ |
| Mission file system (SD card files, DLC-ready) | ⬜ (planned in §13) |
| Apartment hub | ⬜ |
| Phone Bureau OS | ⬜ |
| Expanded hacking routines | ⬜ |
| Desktop editors | ⬜ |
| Tier 2 / 3 modules | ⬜ |

**Next up**
- [x] Build from source with ufbt on firmware 1.5.1
- [x] Decide the core framing (remote operator, Ghost_Protocol, phone, ASCII grid)
- [ ] Settle the remaining [[#3. Canon Decisions]] (setting, names, the Bureau, boss)
- [ ] Ben writes the story outline and the first mission
- [ ] Lock the story flag plan (banks, registry, naming)
- [ ] Decide the editor scope, then build the flag registry + dialogue editor first
- [ ] Engine prep: 16-bit node IDs, flag banks, SD-card mission file loader with a format version
- [ ] Host system and signal-map reconstruction
- [ ] Data packets + Phone Bureau OS prototype (first mission's web pages on the HorakBooks site)
- [ ] Catalog prep: public repo + license, 10 × 10 icon, qFlipper screenshots, README, changelog, `fap_version` / description / author / web URL in `application.fam`
- [ ] Ask the catalog moderators about pointing players to DLC on the HorakBooks site

---

## 17. Technical Notes

- **Target:** official firmware 1.5.1, API 88.x. Build with `ufbt`; `ufbt launch` builds, uploads and runs.
- **Code history:** GitHub `HorakBooks/REVER`; latest is `origin/main` @ `fb91b1d` (2026-07-11).
- **Working repo:** `Documents/GITHUB/ghost_prot0cal` (remote `HorakBooks/ghost_prot0cal`) now holds that source, plus the 1.5.1 port, `ui/text_wrap.c` (pixel word wrap) and the dialogue scroll.
- **Framing gap:** the build's intro and dialogue still describe the old on-site netrunner. They get rewritten once Ben's story exists.
- **Prebuilt binary:** `ghost_protocol.fap` is the July build, patched on 2026-11-29 to load on API 88 with the transmission leading fixed; `ghost_protocol_OLD_fw1.4.fap` is the untouched original.
- **Deploy:** `deploy.ps1` uploads `dist/ghost_protocol.fap` (after a build) or the prebuilt one; qFlipper drag-and-drop to `SD Card/apps/Games/` also works.
- **Layout:** `ghost_protocol.c` (main loop + scenes), `game_state.h`, `combat/`, `dialogue/`, `explore/`, `scanners/`, `beacon/`, `badusb/`, `scenes/`, `docs/`.
- **Workflow:** Ben designs → spec → Claude writes C → Ben builds, flashes, tests → errors back → iterate.

---

## 18. Open Questions

- **The Bureau:** what is it, and is the operator a member, a rogue, or someone using stolen Bureau tech?
- **Ghost_Protocol:** who made it, and does anyone else know it exists?
- **The operator:** handle, motivation, and where they work from (the apartment?).
- **Handler:** does ZER0-K stay as the handler? Is betrayal part of the arc?
- **Losing a host:** does a burned host end the mission, or can the operator jump to another?
- **Facilities:** hand-built, procedural (NetHack-style), or both?
- **Publishing:** making the repo public, licensing (code vs. story content), and whether the catalog allows pointing players to DLC on the HorakBooks site (see [[#Publishing on the Flipper Apps Catalog]]).
- **Scans:** which ones sit on the main path (always with a fallback) and which are optional rewards?

---

## Changelog

| Date | Change |
|---|---|
| 2026-11-29 | v0.4: main campaign ships as SD files (packed into the app, unpacked on first launch); DLC in the data folder; full game free on the Flipper Apps Catalog, DLC on the HorakBooks site; Phone Bureau OS = HorakBooks web pages tested with each mission (Ben). Added catalog publishing requirements. |
| 2026-11-29 | v0.3.2: missions as SD-card data files; DLC = new mission files (Ben agreed). Added format versioning, a DLC flag block, per-mission dialogue IDs. |
| 2026-11-29 | v0.3.1: the phone is required (Ben). |
| 2026-11-29 | v0.3: Ben's canon decisions. GDD v1 is the direction: remote Bureau operator, Ghost_Protocol, Flipper + Phone Bureau OS, terminal ASCII signal map reconstructed from side channels, Ben writes the story, editor planned. Hosts are now the core system. Added the story flag plan. Prototype story marked placeholder. |
| 2026-11-29 | v0.2: merged GDD v1, the design HTML, the mission authoring guide and the code (origin/main `fb91b1d`) with the Copilot concept. Filled the tile legend, player stats and flags from the code. Added Canon Decisions. |
| 2026-11-29 | v0.1: first draft from the Copilot notes and the compiled .fap. |
