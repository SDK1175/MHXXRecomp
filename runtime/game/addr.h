// Main-module addresses the port's own features use, for the build in game/game.h (MHXX 1.5.1).
//
// Every value starts at 0: not found in MHXX yet. A feature runs only when all of its addresses are filled in
// (<FEATURE>_PORTED below); until then it stays off and the log says so. The value MHGU Recomp uses in GU 1.4.0
// is kept beside each one, with what it is: find the same function or global in MHXX 1.5.1's main (same engine,
// so usually the same code with other addresses), check the struct offsets the feature reads as well, and put
// the address here. All are runtime addresses (main at MAIN_BASE, 0x200000), as in the GU sources.
// tools/gen.py has the other half: the instructions replaced at generation time (MHXX_PATCHES).
#pragma once

// LDG(global): the pointer in a game global, or 0 while that global's address isn't known (callers already treat a
// null singleton as "not made yet"). PORT_OFF(FEATURE, "name"): leaves the function (once logged) while FEATURE_PORTED
// is false; PORT_OFF_RET also gives the value to return.
#define LDG(a) ((a) ? LD32(a) : 0u)
#define PORT_OFF_RET(feat, name, ret)                                                                         \
    do {                                                                                                      \
        if (!(feat##_PORTED)) {                                                                               \
            static int port_off_logged_;                                                                      \
            if (!port_off_logged_++) LOG("[port] %s: not ported to MHXX yet (runtime/game/addr.h): off\n", name); \
            return ret;                                                                                       \
        }                                                                                                     \
    } while (0)
#define PORT_OFF(feat, name) PORT_OFF_RET(feat, name, )

// ---- shared singletons
#define A_G_GAMECONTROL                      0x1aadcf8u  // MHXX 1.5.1 (GU's functions' GOT slots, the same places in their MHXX twins). GU 1.4.0: 0x1a8ca48  sGameControl *: +0x30 our player slot
#define A_G_SELECTOR                         0x1aac268u  // MHXX 1.5.1 (GU's functions' GOT slots, the same places in their MHXX twins). GU 1.4.0: 0x1a8ae38  sQuestSelector *: +A_SEL_JOINED the quest's join count (hunters), 4 before it its maximum
#define A_SEL_JOINED                         0xaf50u  // MHXX 1.5.1 (0x5ba864: GU 0x5be1b4's movw #0xd750 is #0xaf50 here). GU 1.4.0: 0xd750
#define A_G_SENEMY                           0x1a737e0u  // MHXX 1.5.1 (GU's functions' GOT slots, the same places in their MHXX twins; the HP row getter's too). GU 1.4.0: 0x1a51fe0  sEnemy *: +0x1c the 10 live enemies
#define A_G_SNETWORK                         0x0u  // GU 1.4.0: 0x1a843f0
#define A_G_SPLAYER                          0x1aa6fa8u  // MHXX 1.5.1 (as sEnemy; +0x1c in its users as in GU's). GU 1.4.0: 0x1a85b58
#define A_G_SQUEST                           0x1aac1c0u  // MHXX 1.5.1 (as sEnemy; +0xa4 in its users as in GU's). GU 1.4.0: 0x1a8ad90  sQuest *: +0xa4 cQuestData * of the quest being played (+0x8 quest number)
#define A_G_SYSTEM                           0x2348764u  // MHXX 1.5.1 (read +0x68 at 0x8717ec, 0x92bea4; checked live 2026-11-06: +0x38 60.0, +0x3c 30.0 target, +0x44 ~30.0 measured). GU 1.4.0: 0x2326764  engine system object *: +0x68 the frame step in 60 fps frames

// ---- runtime/hle/buffcycle.c
#define BUFFCYCLE_PORTED (A_G_SYSTEM)  // (and its tools/gen.py MHXX_PATCHES)

// ---- runtime/hle/camera_jitter.c
#define A_CAMERA_JITTER_FN_LOOKAT            0x21bb30u  // GU 1.4.0: 0x21c33c  look-at: r0 = out view matrix, r1 = camera
#define A_CAMERA_JITTER_FN_PROJECTION        0x21bb4cu  // GU 1.4.0: 0x21c358  projection: r0 = out matrix, r1 = camera
#define A_CAMERA_JITTER_FN_EVENT_LOOKAT      0xb4c428u  // GU 1.4.0: 0xb57a10  the same for event cameras (cutscenes: the meal), their class's own
#define A_CAMERA_JITTER_FN_EVENT_PROJECTION  0xb4c9bcu  // GU 1.4.0: 0xb57fa4
#define A_CAMERA_JITTER_FN_SCREENSHOT_BUFFERS 0xa64270u  // GU 1.4.0: 0xa6f854  sScreenShot's buffers made: r0 = sScreenShot, r1 = how many, r2 / r3 size
#define CAMERA_JITTER_PORTED (A_CAMERA_JITTER_FN_LOOKAT && A_CAMERA_JITTER_FN_PROJECTION && A_CAMERA_JITTER_FN_EVENT_LOOKAT && A_CAMERA_JITTER_FN_EVENT_PROJECTION && A_CAMERA_JITTER_FN_SCREENSHOT_BUFFERS)

// ---- runtime/hle/chat.c
#define A_CHAT_FN_SEND_CHAT                  0x0u  // GU 1.4.0: 0x41e204  (net object, type, name, text[0x78], int on the stack (1)): builds and sends it
#define A_CHAT_FN_NET_INDEX                  0x0u  // GU 1.4.0: 0x427ae4  (sNetwork) -> our player index in the session
#define A_CHAT_FN_NET_ONLINE                 0x0u  // GU 1.4.0: 0x427ba8  (sNetwork) -> in a session (else the index is 0)
#define A_CHAT_FN_NET_OBJECT                 0x0u  // GU 1.4.0: 0x427b3c  (sNetwork, 0x6b) -> the object chat messages are sent through
#define A_CHAT_FN_MY_PLAYER                  0x0u  // GU 1.4.0: 0x476278  (sPlayer) -> our player; +0x13c4 -> its data, +0x514 there: the hunter's name
#define CHAT_PORTED (A_CHAT_FN_SEND_CHAT && A_CHAT_FN_NET_INDEX && A_CHAT_FN_NET_ONLINE && A_CHAT_FN_NET_OBJECT && A_CHAT_FN_MY_PLAYER && A_G_SNETWORK && A_G_SPLAYER)

// ---- runtime/hle/combowin.c
#define COMBOWIN_PORTED (A_G_SYSTEM)  // (and its tools/gen.py MHXX_PATCHES)

// ---- runtime/hle/dummy.c
#define A_DUMMY_FN_COLLISION                 0x0u  // GU 1.4.0: 0x36b15c  the collision manager's update: attacks against targets, every update
#define A_DUMMY_FN_EN_DAMAGE                 0x0u  // GU 1.4.0: 0x29d6f8  (enemy, part, damage, kind): takes the damage from its HP
#define A_DUMMY_FN_EN_SPEED                  0x0u  // GU 1.4.0: 0x2b0870  (enemy, speed s0): its motion's speed
#define DUMMY_PORTED (A_DUMMY_FN_COLLISION && A_DUMMY_FN_EN_DAMAGE && A_DUMMY_FN_EN_SPEED && A_G_GAMECONTROL && A_G_SENEMY && A_G_SPLAYER)

// ---- runtime/hle/emjump.c
#define EMJUMP_PORTED (A_G_SYSTEM)  // (and its tools/gen.py MHXX_PATCHES)

// ---- runtime/hle/emtrace.c
#define A_EMTRACE_FN_FRAME                   0x0u  // GU 1.4.0: 0xda5824  engine frame start: sleeps to the target, sets the step (+0x68)
#define A_EMTRACE_FN_SET_ACTION              0x0u  // GU 1.4.0: 0x276154  (monster, group, index, mode): starts a monster action
#define A_EMTRACE_FN_HATE_RATE               0x2ba564u  // MHXX 1.5.1 (called 4 times from 0x2bacd4). GU 1.4.0: 0x2bb828
#define EMTRACE_PORTED (A_EMTRACE_FN_FRAME && A_EMTRACE_FN_SET_ACTION && A_EMTRACE_FN_HATE_RATE && A_G_SENEMY && A_G_SPLAYER && A_G_SYSTEM)

// ---- runtime/hle/hatestep.c
#define A_HATESTEP_FN_HATE                   0x2bacd4u  // MHXX 1.5.1 (called once, from the monster update 0x2a4240; +0x1428 the status block, scores +0x254 + 4 * i += (int)(rate * step +0x1c), rate from 0x2ba564 = this - 0x770 as in GU). GU 1.4.0: 0x2bbf98  (monster): the update of its attention scores
#define A_HATESTEP_FN_NOTICE                 0x2b9ae8u  // MHXX 1.5.1 (called once, from 0x2a4238; the same code as GU's: status +0x2bc reset flag, meters +0x29c.. 0..20000). GU 1.4.0: 0x2badac  (monster): the update of its noticing meters
#define HATESTEP_PORTED (A_HATESTEP_FN_HATE && A_HATESTEP_FN_NOTICE)

// ---- runtime/hle/shellstep.c (from GU's by runtime/game/gu2xx.h: both inside code shared instruction for instruction)
#define A_SHELLSTEP_FN_W04_UPDATE            0x667714u  // MHXX 1.5.1 (GU range 0x46b3cc + 0x69dc = MHXX 0x466260). GU 1.4.0: 0x66c880  (shell): a bowgun shell's update (uShellPlw04_000, vtable slot 9; MHXX's vtable 0x19826f0)
#define A_SHELLSTEP_FN_W10_UPDATE            0x674410u  // MHXX 1.5.1 (GU range 0x4780d4 + 0x37e0 = MHXX 0x472f68). GU 1.4.0: 0x67957c  (shell): a Bow arrow's update (uShellPlw10_000, vtable slot 9; MHXX's vtable 0x1983740)
#define SHELLSTEP_PORTED (A_SHELLSTEP_FN_W04_UPDATE && A_SHELLSTEP_FN_W10_UPDATE)

// ---- runtime/hle/fastload.c (MHXX 1.5.1 found 2026-11-12 from main.bin, by GU's layout: the town code is GU - 0xb160,
// the sound code GU - 0x51d8)
#define A_FASTLOAD_FN_TOWN_LEAVE             0x8b25c0u  // MHXX 1.5.1 (switch on +5, state 9 counts +0xe4 down by the step). GU 1.4.0: 0x8bd720  town area, mode 4
#define A_FASTLOAD_FN_STREAM_STOP            0x6decf4u  // MHXX 1.5.1. GU 1.4.0: 0x6e3ecc  (sound, stream slot, kind, fade ms)
#define A_FASTLOAD_STOP_TOWN1                0x6d97c0u  // MHXX 1.5.1: 0x6d9714's three calls with 1500 ms (GU 0x6de8f4: 0x6dea34)
#define A_FASTLOAD_STOP_TOWN2                0x6d9854u
#define A_FASTLOAD_STOP_TOWN3                0x6d98ecu
#define A_FASTLOAD_STOP_ZONE                 0x6d9030u  // MHXX 1.5.1: in 0x6d8e68, 1000 ms. GU 1.4.0: 0x6de210 (in 0x6de048)
#define A_FASTLOAD_FN_MUSIC_FADE             0x6d9c68u  // MHXX 1.5.1 (+0x1c += step, against 60 / 90). GU 1.4.0: 0x6dee48  (sound, 1) -> 1 when stopped
#define A_FASTLOAD_RET_TOWN                  0x8b27acu  // MHXX 1.5.1 (the town's mode 4, state 4, after 0x5f37a0). GU 1.4.0: 0x8bd90c
#define A_FASTLOAD_RET_ZONE                  0x894e2cu  // MHXX 1.5.1 (in 0x894cd4, which calls the zone stop 0x6d8e68). GU 1.4.0: 0x89fcc0
#define FASTLOAD_PORTED (A_FASTLOAD_FN_TOWN_LEAVE && A_FASTLOAD_FN_STREAM_STOP && A_FASTLOAD_FN_MUSIC_FADE && A_G_SYSTEM)

// ---- runtime/hle/hpscale.c
#define A_HPSCALE_FN_NANDO_ROW               0x2b97e8u  // MHXX 1.5.1 (the GU-to-MHXX code map; the same code). GU 1.4.0: 0x2baaac  (monster, column) -> the monster's row of the difficulty table
#define HPSCALE_PORTED (A_HPSCALE_FN_NANDO_ROW && A_G_GAMECONTROL && A_G_SELECTOR && A_G_SENEMY && A_G_SPLAYER && A_G_SQUEST)

// ---- runtime/hle/inflate.c
#define A_INFLATE_FN_INFLATE_FAST            0x1417520u  // GU 1.4.0: 0x1422ce8  (z_stream *strm, unsigned start: avail_out when inflate() was entered)
#define A_INFLATE_FN_ADLER32                 0x1416facu  // GU 1.4.0: 0x1422774  (adler, buf, len) -> adler
#define A_INFLATE_MSG_LITLEN                 0x177aa7cu  // GU 1.4.0: 0x17860b5  "invalid literal/length code"
#define A_INFLATE_MSG_DISTCODE               0x177aa98u  // GU 1.4.0: 0x17860d1  "invalid distance code"
#define A_INFLATE_MSG_DISTFAR                0x177aaaeu  // GU 1.4.0: 0x17860e7  "invalid distance too far back"
#define INFLATE_PORTED (A_INFLATE_FN_INFLATE_FAST && A_INFLATE_FN_ADLER32 && A_INFLATE_MSG_LITLEN && A_INFLATE_MSG_DISTCODE && A_INFLATE_MSG_DISTFAR)

// ---- runtime/hle/itembar.c
#define A_ITEMBAR_FN_ITEM_BAR                0x4f4e98u  // GU 1.4.0: 0x4f7f38  the player's item bar handler (r0 = the player)
#define A_ITEMBAR_FN_PL_IS_LOCAL             0x478f14u  // GU 1.4.0: 0x47bcd0  (player) 1: the handler goes on
#define A_ITEMBAR_FN_PL_BUSY                 0x478b5cu  // GU 1.4.0: 0x47b918  (player) 0: the handler goes on
#define A_ITEMBAR_FN_ITEM_NEXT               0x4850d8u  // GU 1.4.0: 0x4880fc  (player, slot, 0 right / 1 left): the next slot holding an item
#define ITEMBAR_PORTED (A_ITEMBAR_FN_ITEM_BAR && A_ITEMBAR_FN_PL_IS_LOCAL && A_ITEMBAR_FN_PL_BUSY && A_ITEMBAR_FN_ITEM_NEXT)

// ---- runtime/hle/kotrace.c
#define A_KOTRACE_FN_KO_HIT                  0x0u  // GU 1.4.0: 0x29db54  (monster, ?, part, KO value): a hit's KO into +0x4d2
#define A_KOTRACE_FN_KO_APPLY                0x0u  // GU 1.4.0: 0x2a2e18  (monster, amount): into the buildup; 1 when the KO starts
#define A_KOTRACE_FN_KO_START                0x0u  // GU 1.4.0: 0x2a2f0c  (monster): stunned for the entry's duration
#define A_KOTRACE_FN_KO_RAISE                0x0u  // GU 1.4.0: 0x2a2f80  (monster): the threshold for the next KO
#define A_KOTRACE_FN_DECAY                   0x0u  // GU 1.4.0: 0x2a398c  (monster): every status's decay, each update
#define KOTRACE_PORTED (A_KOTRACE_FN_KO_HIT && A_KOTRACE_FN_KO_APPLY && A_KOTRACE_FN_KO_START && A_KOTRACE_FN_KO_RAISE && A_KOTRACE_FN_DECAY && A_G_SYSTEM)

// ---- runtime/hle/mashrate.c
#define A_MASHRATE_FN_MASH                   0x47c56cu  // MHXX 1.5.1 (13 callers, as GU; the same offsets: +0x13cc bit 0 local, +0x13f8 & 0x5f0 new buttons, +0x1406 a new stick direction). GU 1.4.0: 0x47f590  (player) -> 1: mashed this update
#define A_MASHRATE_MASH_BITS                 0xff05f0u  // MHXX 1.5.1: as GU (0x47c56c tests the same 0x5f0 buttons; the stick in +0x13fc / +0x1400 bits 16-23, 0x47bd1c). GU 1.4.0: 0xff05f0  (the stick's directions, the buttons 0x47f590 counts)
#define MASHRATE_PORTED (A_MASHRATE_FN_MASH && A_MASHRATE_MASH_BITS)

// ---- runtime/hle/mousecam.c
#define A_MOUSECAM_FN_CAMERA_STICK           0x224d7cu  // GU 1.4.0: 0x2255cc  uQuestCamera's right stick handler: r0 = the camera, r1 = the invert bits
#define MOUSECAM_PORTED (A_MOUSECAM_FN_CAMERA_STICK)

// ---- runtime/hle/movelog.c
#define A_MOVELOG_FN_SET_CMDTBL              0x0u  // GU 1.4.0: 0x4e9b7c  (player, id, start frame)
#define A_MOVELOG_FN_SET_CMDTBL2             0x0u  // GU 1.4.0: 0x4e9c50  (player, id, start frame, mode)
#define A_MOVELOG_FN_SET_ACTION              0x0u  // GU 1.4.0: 0x4831e0  (player, act_st, act_no, act_param)
#define A_MOVELOG_FN_DO_ACTION               0x0u  // GU 1.4.0: 0x4ab670  (player, act_st, act_no, act_param)
#define A_MOVELOG_FN_PL_INPUT                0x0u  // GU 1.4.0: 0x47ca28  (player): its input update, every update
#define MOVELOG_PORTED (A_MOVELOG_FN_SET_CMDTBL && A_MOVELOG_FN_SET_CMDTBL2 && A_MOVELOG_FN_SET_ACTION && A_MOVELOG_FN_DO_ACTION && A_MOVELOG_FN_PL_INPUT && A_G_SYSTEM)

// ---- runtime/hle/presence.c
#define A_PRESENCE_MON_PAIRS                 0x0u  // GU 1.4.0: 0x1797ea4
#define A_PRESENCE_MON_UI                    0x0u  // GU 1.4.0: 0x182e7f8
#define PRESENCE_PORTED (A_PRESENCE_MON_PAIRS && A_PRESENCE_MON_UI && A_G_GAMECONTROL && A_G_SELECTOR && A_G_SPLAYER && A_G_SQUEST)

// ---- runtime/hle/quickhunt.c
#define A_QUICKHUNT_FN_TOWN_IDLE             0x0u  // GU 1.4.0: 0x8bd0fc  town area update, mode 1 (r0: the area)
#define QUICKHUNT_PORTED (A_QUICKHUNT_FN_TOWN_IDLE && A_G_SELECTOR)

// ---- runtime/hle/urgentcredit.c
#define A_URGENTCREDIT_FN_URGENT             0x5ab000u  // GU 1.4.0: 0x5ae75c  (sQuest) -> an Urgent quest
#define A_URGENTCREDIT_FN_UNLOCKED           0x745e98u  // GU 1.4.0: 0x74af8c  (quest number, 0xff, 0) -> unlocked in this save
#define A_URGENTCREDIT_FN_PERMIT             0x5ab00cu  // GU 1.4.0: 0x5ae768  (sQuest) -> a Special Permit (Deviant) quest
#define A_URGENTCREDIT_LR_CLEAR              0x585720u  // GU 1.4.0: 0x588dc0  the clear-flag function's call of FN_PERMIT returns here
#define A_REWARDBOX_FN_UPDATE                0x585848u  // GU 1.4.0: 0x588ee8  the quest rewards screen's update (screen, mode)
#define A_REWARDBOX_G_PAD                    0x1a5af6cu // GU 1.4.0: 0x1a3931c  sFestaPad * (as the update loads it)
#define REWARDBOX_PORTED (A_REWARDBOX_FN_UPDATE && A_REWARDBOX_G_PAD)
#define A_ATKSTEP_FN_UPDATE                  0x36678cu  // GU 1.4.0: 0x36919c  (attack) the generic attack update
#define ATKSTEP_PORTED (A_ATKSTEP_FN_UPDATE && A_G_SYSTEM)
#define URGENTCREDIT_PORTED (A_URGENTCREDIT_FN_URGENT && A_URGENTCREDIT_FN_UNLOCKED)

// ---- runtime/hle/vi.c
#define VI_PORTED (A_G_SYSTEM)

// ---- runtime/hle/villagehub.c
#define A_VILLAGEHUB_FN_QUEST_FILTER         0x5b4804u   // MHXX 1.5.1 (GU's code: the GU-to-MHXX code map; UI rows: the next function after 0x777628, the same fields). GU 1.4.0: 0x5b8090  (list, quest number, counter type) -> listed?
#define A_VILLAGEHUB_FN_CATEGORY_BUILD       0x5b4d4cu   // MHXX 1.5.1 (GU's code: the GU-to-MHXX code map; UI rows: the next function after 0x777628, the same fields). GU 1.4.0: 0x5b85d8  sQuestSelector: categories from the list
#define A_VILLAGEHUB_FN_CATEGORY_FILL        0x5b79e4u   // MHXX 1.5.1 (GU's code: the GU-to-MHXX code map; UI rows: the next function after 0x777628, the same fields). GU 1.4.0: 0x5bb318  sQuestSelector: category contents
#define A_VILLAGEHUB_FN_CATEGORY_GET         0x5b901cu   // MHXX 1.5.1 (GU's code: the GU-to-MHXX code map; UI rows: the next function after 0x777628, the same fields). GU 1.4.0: 0x5bc96c  (selector, slot) -> category
#define A_VILLAGEHUB_FN_UI_ROWS              0x977ba4u   // MHXX 1.5.1 (GU's code: the GU-to-MHXX code map; UI rows: the next function after 0x777628, the same fields). GU 1.4.0: 0x983074  uUIQuestCounter: the star rows of a rank
#define A_VILLAGEHUB_FN_UI_UPDATE            0x976accu   // MHXX 1.5.1 (GU's code: the GU-to-MHXX code map; UI rows: the next function after 0x777628, the same fields). GU 1.4.0: 0x981e34  uUIQuestCounter vtable slot 9
#define A_VILLAGEHUB_FN_UI_DRAW              0x976848u   // MHXX 1.5.1 (GU's code: the GU-to-MHXX code map; UI rows: the next function after 0x777628, the same fields). GU 1.4.0: 0x981bb0  uUIQuestCounter vtable slot 18
#define A_VILLAGEHUB_FN_LIST_LOAD            0x5b474cu   // MHXX 1.5.1 (GU's code: the GU-to-MHXX code map; UI rows: the next function after 0x777628, the same fields). GU 1.4.0: 0x5b7fd8  sQuestSelector: start the list job
#define A_VILLAGEHUB_FN_LIST_DONE            0x5b47e4u   // MHXX 1.5.1 (GU's code: the GU-to-MHXX code map; UI rows: the next function after 0x777628, the same fields). GU 1.4.0: 0x5b8070  sQuestSelector: the list job has finished
#define A_VILLAGEHUB_FN_CATEGORIES           0x5b6fc4u   // MHXX 1.5.1 (GU's code: the GU-to-MHXX code map; UI rows: the next function after 0x777628, the same fields). GU 1.4.0: 0x5ba8fc  sQuestSelector: build the categories anew (at a stage's start)
#define A_VILLAGEHUB_FN_QUEST_LOOKUP         0x5b6bf0u   // MHXX 1.5.1 (GU's code: the GU-to-MHXX code map; UI rows: the next function after 0x777628, the same fields). GU 1.4.0: 0x5ba50c  (selector, quest number) -> its rQuestData (DLC, loaded, or in the list)
#define A_VILLAGEHUB_FN_QUEST_UNLOCKED       0x745e98u   // MHXX 1.5.1 (GU's code: the GU-to-MHXX code map; UI rows: the next function after 0x777628, the same fields). GU 1.4.0: 0x74af8c  (quest number, 0xff, 0) -> unlocked in this save (the counters' check)
#define A_VILLAGEHUB_G_RESOURCES             0x2348a64u  // MHXX 1.5.1 (GU's functions' GOT slots, the same places in their MHXX twins). GU 1.4.0: 0x2326a64  the resource manager * (vtable +0x30: getResource(dti, path, mode))
#define A_VILLAGEHUB_DTI_QUESTDATA           0x1aabfc8u  // MHXX 1.5.1 (GU's functions' GOT slots, the same places in their MHXX twins). GU 1.4.0: 0x1a8ab98  rQuestData
#define A_VILLAGEHUB_DTI_ARCHIVE             0x2346df0u  // MHXX 1.5.1 (the DTI constructor at 0xd2f6d4, "rArchive"). MHXX only: the Village quests' archive quest\\vq, loaded in the villages, not the Hub
#define VILLAGEHUB_PORTED (A_VILLAGEHUB_FN_QUEST_FILTER && A_VILLAGEHUB_FN_CATEGORY_BUILD && A_VILLAGEHUB_FN_CATEGORY_FILL && A_VILLAGEHUB_FN_CATEGORY_GET && A_VILLAGEHUB_FN_UI_ROWS && A_VILLAGEHUB_FN_UI_UPDATE && A_VILLAGEHUB_FN_UI_DRAW && A_VILLAGEHUB_FN_LIST_LOAD && A_VILLAGEHUB_FN_LIST_DONE && A_VILLAGEHUB_FN_CATEGORIES && A_VILLAGEHUB_FN_QUEST_LOOKUP && A_VILLAGEHUB_FN_QUEST_UNLOCKED && A_VILLAGEHUB_G_RESOURCES && A_VILLAGEHUB_DTI_QUESTDATA && A_G_GAMECONTROL && A_G_SELECTOR)

// ---- runtime/hle/abort.c
#define A_ABORT_FATAL_EXIT_RET               0x0u  // GU 1.4.0: 0xa3e1c8
#define ABORT_PORTED (A_ABORT_FATAL_EXIT_RET)

// ---- runtime/net/emsync.c
#define A_EMSYNC_TRIED                       0  // small monster sync: its fields not checked on MHXX yet (sEnemy / sPlayer are found for HP scaling)
#define EMSYNC_PORTED (A_EMSYNC_TRIED && A_G_GAMECONTROL && A_G_SENEMY && A_G_SPLAYER)

// ---- runtime/forge.c (offsets from main's .text, not runtime addresses: + MAIN_BASE 0x200000 gives the address)
#define A_FORGE_OFF_APP_RUN                  0xb7b344u  // MHXX 1.5.1: 0xd7b344 (the main loop: until +0x2420's +0x34, the frame start 0xdb2b6c then vtable[7] of the two system objects; GU - 0xb5e8, 2026-11-12). GU 1.4.0: 0xb8692c  sApp::run
#define A_FORGE_OFF_UPDATE                   0x3d6be0u  // MHXX 1.5.1: 0x5d6be0, the system object's vtable[7], once a frame from 0xd7b388 (fntrace, 2026-11-06). GU 1.4.0: 0x3da8fc  the frame update (this: dt at +0x68)
#define A_FORGE_OFF_SYSTEM_CTOR              0x87c22cu  // MHXX 1.5.1: 0xa7c22c (vtable, the mutex at +4, +0x18 = 0; 0x3c before the destructor as in GU, each called from every singleton; GU - 0xb5e4). GU 1.4.0: 0x887810  cSystem::cSystem / ~cSystem: every singleton
#define A_FORGE_OFF_SYSTEM_DTOR              0x87c268u  // MHXX 1.5.1: 0xa7c268. GU 1.4.0: 0x88784c
#define A_FORGE_OFF_MOUNT_SAVE               0x86d7bcu  // MHXX 1.5.1: 0xa6d7bc (locks +4 when +0x18 or the job-safe byte, the mount count at +0xf1c, 0 when mounted: the layout forge.c uses; GU - 0xb5e4). GU 1.4.0: 0x878da0  sSavedata's mount
#define A_FORGE_OFF_JOB_SAFE                 0x214241cu  // MHXX 1.5.1: 0x234241c (the byte the mount reads with +0x18, set by 0xa7c2dc; GU + 0x22000 as the system object). GU 1.4.0: 0x212041c
#define FORGE_PORTED (A_FORGE_OFF_APP_RUN && A_FORGE_OFF_UPDATE && A_FORGE_OFF_SYSTEM_CTOR && A_FORGE_OFF_SYSTEM_DTOR && A_FORGE_OFF_MOUNT_SAVE && A_FORGE_OFF_JOB_SAFE)

// ---- runtime/hle/kbdtrace.c (MHXX's own; found in MHXX 1.5.1's main, 2026-11-06)
#define A_KBDTRACE_FN_KBD_UPDATE             0xa56ff0u  // the inline keyboard driver's update (this; state at +0x2ec8)
#define A_KBDTRACE_FN_KBD_SETUP              0xa57b0cu  // its keyboard setup: Initialize, the callbacks, the image buffer
#define A_KBDTRACE_FN_SOFTKBD_CTOR           0xa5697cu  // the full-screen keyboard object's constructor (MakePreset...)
#define A_KBDTRACE_FN_SOFTKBD_JOB            0xa56bd8u  // its job: SetInitialText, ShowKeyboard, the result
#define A_KBDTRACE_FN_ENTRY_UPDATE           0x755a40u  // a text entry's update (step at +0x1c)
#define A_KBDTRACE_FN_MGR_OPEN               0xa6068cu  // the keyboard manager's open request (manager, keyboard, ?)
#define A_KBDTRACE_FN_FACTORY                0xa60514u  // the keyboard manager's factory (manager, kind) -> keyboard
#define KBDTRACE_PORTED (A_KBDTRACE_FN_FACTORY && A_KBDTRACE_FN_ENTRY_UPDATE && A_KBDTRACE_FN_MGR_OPEN && A_KBDTRACE_FN_KBD_UPDATE && A_KBDTRACE_FN_KBD_SETUP && A_KBDTRACE_FN_SOFTKBD_CTOR && A_KBDTRACE_FN_SOFTKBD_JOB)

// ---- runtime/services/bonus.c: the save file layout (not addresses), checked by hand for MHXX
#define BONUS_PORTED 0
