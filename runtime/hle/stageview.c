// The hunt camera stuck in a fixed view after a cut-in at high frame rates. Reported: a monster breaking the ledge in
// the Ancestral Steppe's area 7 (stage 11) takes the camera to show it, and the camera then stays looking down at the
// area for the rest of the hunt; on emulators too, only above 30 fps.
// The common script's camera helper (MHXX 1.5.1 0x5d30a8, GU 0x5d6df0; r1: its state, s16: 0 idle, 10 showing, 100
// done; r3: the script's view; [fp + 8] end now) runs every update while a cut-in is set up: when the script says
// "show" it pushes the view on the stage camera's stack (count at stage camera +0x39c) and sets state 10; when the
// script stops saying so, it pops one view and sets 100. It doesn't check
// that its view is already up, so each update the script says "show" pushes another view. At 30 fps that is one
// update (one push, one pop); at 240 fps the same time is 4 updates: 4 pushes, 1 pop, and the 3 views left keep the
// camera on the cut-in's view for good (the quest camera drives itself only with an empty stack).
// Fix (tools/gen.py MHXX_PATCHES, 0x5d312c (GU 0x5d6e74), the first instruction of the push): in state 10 the push is
// skipped and the helper goes on to its end (0x5d327c, GU 0x5d6fc4), as when the script asks for nothing new, so the
// view is pushed once. The MHXX helper is GU's instruction for instruction (0x5d30a8..0x5d32e4, branches aside). At 30 fps
// the same as the original. MHGU_NO_STAGEVIEW=1: the original (for comparing).
// From MHGU Recomp 0e4e158 (found there with MHGU_CAMTRACE in GU's quest 924); for MHXX reported in issue #5.
#include <stdlib.h>

#include "../hle.h"

int stageview_skip_push(uint32_t state) {
    static int off = -1;
    if (off < 0) {
        const char *e = getenv("MHGU_NO_STAGEVIEW");
        off = e && *e == '1';
    }
    return !off && LD16(state) == 10;
}
