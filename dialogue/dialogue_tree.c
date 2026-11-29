// dialogue_tree.c — All story dialogue for VOID_SK0LL
//
// ============================================================
// C LESSON 10: Static const arrays in flash memory
// ============================================================
// 'static const' arrays are stored in FLASH (1MB), not RAM (256KB).
// This matters on embedded hardware — our full story text can be
// hundreds of bytes but costs zero RAM.
//
// The entire story lives in DIALOGUE_TABLE[].
// To add a scene: add a new DialogueNode to the array.
// To change a line: edit the text string directly.
//
// ============================================================
// C LESSON 11: Compound struct initializers
// ============================================================
// Instead of setting each field one by one, C lets you initialize
// a struct using .fieldname = value syntax:
//
//   DialogueNode node = {
//       .id           = 1,
//       .speaker_name = "ZER0-K",
//       .text         = "Hello, runner.",
//   };
//
// Any field not listed is automatically set to 0 / NULL / false.
// This is safer than positional initialization.
//
// ============================================================
// TEXT FORMAT
// ============================================================
// Write dialogue text as one sentence or paragraph: it is word-
// wrapped to the screen width automatically (~29 chars per line,
// measured in real pixels by ui/text_wrap.c). Max 95 characters.
// Use \n only to force a deliberate line break.
//
// How many lines show at once depends on the choices below it:
//   3 choices -> 2 lines, 2 choices -> 3 lines, 1 choice -> 4 lines.
// Longer text scrolls: Down scrolls the text, then moves into the
// choices; OK pages through unread text before it picks a choice.
//
// CHOICE TEXT: one line, ~29 chars including the "> " prefix.
// ============================================================

#include "dialogue_tree.h"
#include <stddef.h>  // NULL

// -------------------------------------------------------
// NODE IDs — keep these as #defines so they're readable
// anywhere in the codebase
// -------------------------------------------------------
#define NODE_ZERO_K_INTRO    1  // First contact with ZER0-K
#define NODE_THE_JOB         2  // ZER0-K explains the contract
#define NODE_WHO_ARE_YOU     3  // Player asks who ZER0-K is
#define NODE_DATA_CHIP       4  // ZER0-K mentions the NFC data chip
#define NODE_THE_PAY         5  // Player asks about payment
#define NODE_COLD_SHOULDER   6  // Player refuses / works alone
#define NODE_SCAN_SENT       7  // After NFC scan (success or skip)
#define NODE_GUARD_HALT      8  // Guard checkpoint ('H' bump) — DIALOGUE_NODE_GUARD
#define NODE_GUARD_PASS      9  // Guard accepts the bluff
#define NODE_HIDDEN_BRIEF   10  // ZER0-K hints the real brief is hidden at home
#define NODE_REMOTE_HINT    11  // ZER0-K reveals it's in the player's TV remote
#define NODE_BRIEF_DECODED  12  // After a successful IR scan of the remote
#define NODE_INFORMANT      13  // Informant MERIDIAN offers a data card
#define NODE_CARD_TAKEN     14  // Player accepts the data card (grants flag)
// ---- SAMPLE NPC: DASH (a street-kid lookout) — binary dialogue demo ----
#define NODE_DASH_INTRO     15  // First line (public entry: DIALOGUE_NODE_DASH)
#define NODE_DASH_TIP       16  // DASH offers the patrol-gap tip
#define NODE_DASH_THANKS    17  // Accept path — grants FLAG_STREET_TIP
#define NODE_DASH_WARN      18  // Decline path — cold sign-off

// -------------------------------------------------------
// THE DIALOGUE TABLE
// Every conversation node in the game.
// Lookup is done by .id using dialogue_get_node().
// -------------------------------------------------------
static const DialogueNode DIALOGUE_TABLE[] = {

    // ======================================================
    // NODE 1 — ZER0-K: FIRST CONTACT
    // The opening conversation. Player can ask about the job
    // or ask who ZER0-K is.
    // ======================================================
    {
        .id           = NODE_ZERO_K_INTRO,
        .speaker_name = "ZER0-K",
        .text         = "V0IDER. You made it. SkyTone has Nilonz locked. I have work.",
        .choice_count = 2,
        .choices = {
            {
                .next_node_id  = NODE_THE_JOB,
                .choice_text   = "> What's the job?",
                .required_flag = 0,      // always available
                .grants_flag   = 0,
            },
            {
                .next_node_id  = NODE_WHO_ARE_YOU,
                .choice_text   = "> Who are you?",
                .required_flag = 0,
                .grants_flag   = 0,
            },
        },
    },

    // ======================================================
    // NODE 2 — ZER0-K: THE JOB
    // The contract details. Player can accept or ask about pay.
    // ======================================================
    {
        .id           = NODE_THE_JOB,
        .speaker_name = "ZER0-K",
        .text         = "Corp facility, Sec 9. Extract the AUGNET access codes. Simple.",
        .choice_count = 2,
        .choices = {
            {
                .next_node_id  = NODE_DATA_CHIP,
                .choice_text   = "> I'm in.",
                .required_flag = 0,
                .grants_flag   = FLAG_ALLIED_ZERO,  // sets the alliance flag
            },
            {
                .next_node_id  = NODE_THE_PAY,
                .choice_text   = "> What's the pay?",
                .required_flag = 0,
                .grants_flag   = 0,
            },
        },
    },

    // ======================================================
    // NODE 3 — ZER0-K: WHO ARE YOU?
    // ZER0-K deflects. Player gets redirected to the job.
    // ======================================================
    {
        .id           = NODE_WHO_ARE_YOU,
        .speaker_name = "ZER0-K",
        .text         = "Someone who pays. Don't ask questions you can't unask.",
        .choice_count = 2,
        .choices = {
            {
                .next_node_id  = NODE_THE_JOB,
                .choice_text   = "> Fine. The job.",
                .required_flag = 0,
                .grants_flag   = 0,
            },
            {
                .next_node_id  = NODE_COLD_SHOULDER,
                .choice_text   = "> Walk away.",
                .required_flag = 0,
                .grants_flag   = 0,
            },
        },
    },

    // ======================================================
    // NODE 4 — ZER0-K: THE DATA CHIP
    // Triggers an NFC scan (Milestone 7).
    // For now, choosing to scan auto-sets FLAG_DATA_CHIP.
    // The "No time" path skips the bonus entirely.
    // ======================================================
    {
        .id           = NODE_DATA_CHIP,
        .speaker_name = "ZER0-K",
        .text         = "One more thing. There's a data chip in the terminal.",
        .choice_count = 2,
        .choices = {
            {
                .next_node_id    = NODE_SCAN_SENT,
                .choice_text     = "> Scan it. [NFC]",
                .required_flag   = 0,
                .grants_flag     = FLAG_DATA_CHIP,   // TODO(M7): replace with real NFC scan
                .leads_to_scan   = false,            // set true in Milestone 7
                .scan_type       = ScanTypeNFC,
            },
            {
                .next_node_id  = 0,  // 0 = end conversation
                .choice_text   = "> No time. Move.",
                .required_flag = 0,
                .grants_flag   = 0,
            },
        },
    },

    // ======================================================
    // NODE 5 — ZER0-K: THE PAY
    // Player asked about money. ZER0-K turns it back on them.
    // ======================================================
    {
        .id           = NODE_THE_PAY,
        .speaker_name = "ZER0-K",
        .text         = "Enough to disappear. Isn't that what you want, V0IDER?",
        .choice_count = 2,
        .choices = {
            {
                .next_node_id  = NODE_DATA_CHIP,
                .choice_text   = "> Deal.",
                .required_flag = 0,
                .grants_flag   = FLAG_ALLIED_ZERO,
            },
            {
                .next_node_id  = NODE_COLD_SHOULDER,
                .choice_text   = "> I work alone.",
                .required_flag = 0,
                .grants_flag   = 0,
            },
        },
    },

    // ======================================================
    // NODE 6 — ZER0-K: COLD SHOULDER
    // Player refused or walked away. ZER0-K signs off coldly.
    // next_node_id = 0 ends the conversation.
    // ======================================================
    {
        .id           = NODE_COLD_SHOULDER,
        .speaker_name = "ZER0-K",
        .text         = "Your loss, runner. SkyTone will chew you up alone.",
        .choice_count = 1,
        .choices = {
            {
                .next_node_id  = 0,   // end conversation
                .choice_text   = "> ...",
                .required_flag = 0,
                .grants_flag   = 0,
            },
        },
    },

    // ======================================================
    // NODE 7 — ZER0-K: AFTER SCAN
    // Shown after the data chip scan (success).
    // ======================================================
    {
        .id           = NODE_SCAN_SENT,
        .speaker_name = "ZER0-K",
        .text         = "Intel received. +20 creds, runner. Now move.",
        .choice_count = 2,
        .choices = {
            {
                .next_node_id  = 0,   // end conversation
                .choice_text   = "> Copy that.",
                .required_flag = 0,
                .grants_flag   = 0,
            },
            {
                .next_node_id  = NODE_HIDDEN_BRIEF,
                .choice_text   = "> The full brief?",
                .required_flag = 0,
                .grants_flag   = 0,
            },
        },
    },

    // ======================================================
    // NODE 10 — ZER0-K: THE HIDDEN BRIEF
    // The real contract details were too hot to transmit.
    // ZER0-K planted them somewhere only the player can reach.
    // ======================================================
    {
        .id           = NODE_HIDDEN_BRIEF,
        .speaker_name = "ZER0-K",
        .text         = "Not on this channel. I stashed the full brief at your place.",
        .choice_count = 2,
        .choices = {
            {
                .next_node_id  = NODE_REMOTE_HINT,
                .choice_text   = "> Where, exactly?",
                .required_flag = 0,
                .grants_flag   = 0,
            },
            {
                .next_node_id  = 0,   // end conversation
                .choice_text   = "> Paranoid much?",
                .required_flag = 0,
                .grants_flag   = 0,
            },
        },
    },

    // ======================================================
    // NODE 11 — ZER0-K: IT'S IN YOUR REMOTE
    // Triggers the IR scan. The player must physically find
    // a real remote control and beam it at the Flipper.
    // On success the conversation resumes at NODE_BRIEF_DECODED.
    // On skip/timeout it returns here so they can retry.
    // ======================================================
    {
        .id           = NODE_REMOTE_HINT,
        .speaker_name = "ZER0-K",
        .text         = "Your TV remote. I burned the dossier into its IR chip.",
        .choice_count = 2,
        .choices = {
            {
                .next_node_id  = NODE_BRIEF_DECODED,
                .choice_text   = "> Scan it. [IR]",
                .required_flag = 0,
                .grants_flag   = 0,     // FLAG_JOB_INTEL is granted by the scan itself
                .leads_to_scan = true,
                .scan_type     = ScanTypeIR,
            },
            {
                .next_node_id  = 0,   // end conversation
                .choice_text   = "> Later.",
                .required_flag = 0,
                .grants_flag   = 0,
            },
        },
    },

    // ======================================================
    // NODE 12 — ZER0-K: BRIEF DECODED
    // Only reachable after a successful IR scan.
    // ======================================================
    {
        .id           = NODE_BRIEF_DECODED,
        .speaker_name = "ZER0-K",
        .text         = "Now you know what we're really after. Tell no one. Move.",
        .choice_count = 1,
        .choices = {
            {
                .next_node_id  = 0,   // end conversation
                .choice_text   = "> Understood.",
                .required_flag = 0,
                .grants_flag   = 0,
            },
        },
    },

    // ======================================================
    // NODE 13 — INFORMANT MERIDIAN: OFFER THE DATA CARD
    // Triggered by bumping the 'N' informant tile in explore.
    // ======================================================
    {
        .id           = NODE_INFORMANT,
        .speaker_name = "MERIDIAN",
        .text         = "Psst. You're V0IDER. ZER0-K's runner. I have something.",
        .choice_count = 2,
        .choices = {
            {
                .next_node_id  = NODE_CARD_TAKEN,
                .choice_text   = "> What is it?",
                .required_flag = 0,
                .grants_flag   = 0,
            },
            {
                .next_node_id  = 0,   // end conversation
                .choice_text   = "> Not now.",
                .required_flag = 0,
                .grants_flag   = 0,
            },
        },
    },

    // ======================================================
    // NODE 14 — INFORMANT: HAND OVER THE CARD
    // Grants FLAG_HAS_DATACARD. The player jacks it into the
    // apartment terminal ('K' tile) to inject the clue via USB.
    // ======================================================
    {
        .id           = NODE_CARD_TAKEN,
        .speaker_name = "MERIDIAN",
        .text         = "A data card. Clues ZER0-K won't share. Jack it in at home.",
        .choice_count = 1,
        .choices = {
            {
                .next_node_id  = 0,   // end conversation
                .choice_text   = "> Take the card.",
                .required_flag = 0,
                .grants_flag   = FLAG_HAS_DATACARD,
            },
        },
    },

    // ======================================================
    // SAMPLE NPC — DASH (a street-kid lookout)
    // A worked example of a binary-choice conversation. Every
    // node offers exactly two options; each beat is one screen.
    // Beat 1 hooks the player, beat 2 branches into an accept
    // path (grants a flag) and a decline path (cold sign-off).
    // Copy this shape for new NPCs.
    // ======================================================
    {
        .id           = NODE_DASH_INTRO,
        .speaker_name = "DASH",
        .text         = "You're ZER0-K's runner? SkyTone's got eyes on you.",
        .choice_count = 2,
        .choices = {
            { .next_node_id = NODE_DASH_TIP, .choice_text = "> Says who?",  .required_flag = 0, .grants_flag = 0 },
            { .next_node_id = 0,             .choice_text = "> Move along.", .required_flag = 0, .grants_flag = 0 },
        },
    },
    {
        .id           = NODE_DASH_TIP,
        .speaker_name = "DASH",
        .text         = "A friend. Patrols swap at 3AM. North fence drops then.",
        .choice_count = 2,
        .choices = {
            { .next_node_id = NODE_DASH_THANKS, .choice_text = "> I owe you.", .required_flag = 0, .grants_flag = FLAG_STREET_TIP },
            { .next_node_id = NODE_DASH_WARN,   .choice_text = "> A trap?",    .required_flag = 0, .grants_flag = 0 },
        },
    },
    {
        .id           = NODE_DASH_THANKS,
        .speaker_name = "DASH",
        .text         = "Pay it forward. Stay ghost, runner.",
        .choice_count = 1,
        .choices = {
            { .next_node_id = 0, .choice_text = "> ...", .required_flag = 0, .grants_flag = 0 },
        },
    },
    {
        .id           = NODE_DASH_WARN,
        .speaker_name = "DASH",
        .text         = "Your call. Don't say I didn't warn you, runner.",
        .choice_count = 1,
        .choices = {
            { .next_node_id = 0, .choice_text = "> ...", .required_flag = 0, .grants_flag = 0 },
        },
    },

    // ======================================================
    // NODE 8 — GUARD: CHECKPOINT
    // Triggered by bumping a human NPC ('H') on the explore map.
    // The guard thinks the player is just another android unit.
    // ======================================================
    {
        .id           = NODE_GUARD_HALT,
        .speaker_name = "GUARD",
        .text         = "Halt. Checkpoint. State your access level, unit.",
        .choice_count = 2,
        .choices = {
            {
                .next_node_id  = NODE_GUARD_PASS,
                .choice_text   = "> [Bluff] Level 3.",
                .required_flag = 0,
                .grants_flag   = 0,
            },
            {
                .next_node_id  = 0,   // end conversation
                .choice_text   = "> Back away.",
                .required_flag = 0,
                .grants_flag   = 0,
            },
        },
    },

    // ======================================================
    // NODE 9 — GUARD: BLUFF ACCEPTED
    // The guard buys it. Androids don't lie, right?
    // ======================================================
    {
        .id           = NODE_GUARD_PASS,
        .speaker_name = "GUARD",
        .text         = "...Verified. Move along, unit. Stay off floor 9.",
        .choice_count = 1,
        .choices = {
            {
                .next_node_id  = 0,   // end conversation
                .choice_text   = "> ...",
                .required_flag = 0,
                .grants_flag   = 0,
            },
        },
    },

};

// Total number of nodes — auto-calculated from array size
#define DIALOGUE_NODE_COUNT \
    ((int)(sizeof(DIALOGUE_TABLE) / sizeof(DIALOGUE_TABLE[0])))

// ============================================================
// LOOKUP FUNCTION
// ============================================================
// Linear search through the table by .id.
// With < 20 nodes this is fast enough — no need for a hash map.
//
// C LESSON: returning a pointer to a const struct
// We return 'const DialogueNode*' — a pointer to the node
// inside the flash array. The caller can READ it but not
// WRITE to it (const enforces this at compile time).
// ============================================================
const DialogueNode* dialogue_get_node(uint8_t node_id) {
    for(int i = 0; i < DIALOGUE_NODE_COUNT; i++) {
        if(DIALOGUE_TABLE[i].id == node_id) {
            return &DIALOGUE_TABLE[i];  // & = address of this element
        }
    }
    return NULL;  // not found — caller must check for NULL
}

// ============================================================
// CHOICE AVAILABILITY CHECK
// ============================================================
bool dialogue_choice_available(const DialogueChoice* choice, uint32_t story_flags) {
    if(choice->required_flag == 0) return true;          // no requirement
    return (story_flags & choice->required_flag) != 0;   // flag must be set
}

// ============================================================
// APPLY CHOICE EFFECTS
// ============================================================
// C LESSON 11: Bitmask flag setting
// |= sets a bit without touching any other bits:
//   story_flags |= FLAG_ALLIED_ZERO
// is the same as:
//   story_flags = story_flags | FLAG_ALLIED_ZERO
// ============================================================
void dialogue_apply_choice(const DialogueChoice* choice, Player* player) {
    if(choice->grants_flag != 0) {
        player->story_flags |= choice->grants_flag;
    }
    // Grant bonus credits for NFC scan path
    if(choice->grants_flag == FLAG_DATA_CHIP) {
        player->credits += 20;
    }
}
