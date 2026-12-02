// itc-nx: Fix black screen on Return to Garage (fast CPU / Switch OC race).
//
// When returning to the Garage from Highway in Quest/Story mode (prev_mode == 1, day > 0,
// *(*(0x826C5B2C) + 0xA3AF4) == 2), sub_82197278 selects initial sub-screen 0
// (gs + 0x27B68 = 0, the "Now Loading" controller: sub_8218E078 -> sub_8218E368 -> sub_8218E420).
//
// While Garage resources load, sub_82197B00 polls sub_82197130(gs) and sends msg 1 per frame,
// driving sub[0] through states 0 -> 1 -> 2. In state 2, sub_8218E420 runs a 60-frame (~2 s)
// sequence before transitioning sub[0]+9604 to state 9 (idle/done). When sub_82197130(gs)
// finishes on or after frame 60 (as on stock Xbox 360 / un-overclocked Switch), sub_82197B00
// sends msg 6 while sub[0]+9604 == 9, triggering sub_8218D9B8 -> 4 -> 7 -> 8 -> sub_8218E5B0
// (msg 10), which opens Garage Main (sub[4]).
//
// On fast CPUs (PC and overclocked Nintendo Switch at 1785 MHz), sub_82197130(gs) completes in
// ~30-35 frames (< 60), so sub_82197B00 sends msg 6 while sub[0]+9604 is still 2. Transition
// (9, 6) never fires, sub_8218E420 finishes at state 9 later inside sub_82197D50, and all 8
// Garage sub-screens remain stuck at state 9 on a black 1-draw/frame screen.

#include <cstring>
#include <cstdint>

#include <rex/cvar.h>
#include <rex/hook.h>
#include <rex/logging.h>

REXCVAR_DEFINE_BOOL(itc_garage_return_fix, true, "ITC/Fixes",
                    "Hold Garage activation in sub_82197B00 until sub[0] finishes its 60-frame "
                    "loading state (fixes Return to Garage black screen on fast CPUs / Switch OC).");

REX_EXTERN(__imp__sub_82197B00);
REX_EXTERN(__imp__sub_82197218);
REX_EXTERN(__imp__sub_82247898);
REX_EXTERN(__imp__sub_82197130);
REX_EXTERN(sub_821062E8);

namespace {

inline uint32_t LoadBE32(const uint8_t* p) {
    uint32_t v;
    std::memcpy(&v, p, sizeof(v));
    return __builtin_bswap32(v);
}

inline void StoreBE32(uint8_t* p, uint32_t v) {
    uint32_t be = __builtin_bswap32(v);
    std::memcpy(p, &be, sizeof(be));
}

}  // namespace

REX_HOOK_RAW(sub_82197B00) {
    if (!REXCVAR_GET(itc_garage_return_fix)) {
        __imp__sub_82197B00(ctx, base);
        return;
    }

    const uint32_t out_ptr = ctx.r3.u32;
    const uint32_t cur_obj = ctx.r4.u32;
    const uint32_t gs = cur_obj ? LoadBE32(base + cur_obj + 848) : 0;

    static uint32_t last_logged_gs = 0;

    if (gs) {
        const uint32_t active_idx = LoadBE32(base + gs + 0x27B68);
        const uint32_t s0_state = LoadBE32(base + gs + 9604);
        const uint32_t s0_wait = LoadBE32(base + gs + 9612);

        // If sub[0] ("Now Loading") is active and still running its 0 -> 1 -> 2 -> 9 sequence,
        // wait until sub[0]+9604 reaches >= 4 before allowing sub_82197B00 to send msg 6 and
        // hand off to sub_82197D50. Otherwise run sub_82197B00's standard waiting path.
        if (active_idx == 0 && s0_wait != 0 && s0_state < 4) {
            const uint64_t saved_lr = ctx.lr;

            // Mirror sub_82197B00 pre-check steps: zero output, update active sub-screen, pre-tick.
            StoreBE32(base + out_ptr + 4, 0);
            base[out_ptr] = 0;

            ctx.r3.u64 = gs;
            __imp__sub_82197218(ctx, base);

            ctx.r3.s64 = -1;
            __imp__sub_82247898(ctx, base);

            // Check if loading completed early while sub[0] is still running; log once per entry.
            ctx.r3.u64 = gs;
            __imp__sub_82197130(ctx, base);
            if (ctx.r3.u32 == 1) {
                if (last_logged_gs != gs) {
                    last_logged_gs = gs;
                    REXLOG_INFO("itc_garage_return_fix: holding transition for gs={:#x} until sub[0] reaches state 9 (currently {})",
                                gs, s0_state);
                }
            }

            // Enqueue msg (1, 0, 0) into cur_obj + 240 ring buffer (capacity 50), matching loc_82197C2C.
            const uint32_t q = cur_obj + 240;
            const uint32_t head = LoadBE32(base + q + 600) + 1;
            const uint32_t tail = LoadBE32(base + q + 604);
            const uint32_t slot = (tail + head - 1) % 50u;
            StoreBE32(base + q + 600, head);

            const uint32_t entry = q + slot * 12;
            StoreBE32(base + entry + 0, 1);
            StoreBE32(base + entry + 4, 0);
            StoreBE32(base + entry + 8, 0);

            ctx.r3.u64 = cur_obj + 36;
            sub_821062E8(ctx, base);

            ctx.r3.u64 = out_ptr;
            ctx.lr = saved_lr;
            return;
        }
    }

    if (last_logged_gs == gs) {
        last_logged_gs = 0;
    }

    __imp__sub_82197B00(ctx, base);
}
