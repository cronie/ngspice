#ifndef _COSIM_COROUTINE_SIM_H_
#define _COSIM_COROUTINE_SIM_H_

/* Code that supplies a set of simple, portable functions for running
 * a co-simulation as a co-routine inside Ngspice: co-simulator side.
 */

#include "coroutine.h"

#if defined(__MINGW32__) || defined(_MSC_VER)
static void cr_yield_to_spice(struct cr_ctx *ctx) {
    SwitchToFiber(ctx->spice_fiber);
}

#define cr_init(X) /* All initialisation was done in the primary fiber. */
#else
/* On a Unix-like OS libvvp runs on its own stack in the caller's thread. */

static void cr_yield_to_spice(struct cr_ctx *ctx) {
    swapcontext(&ctx->cosim_uc, &ctx->spice_uc);
}

#define cr_init(X) /* All initialisation was done by the shim. */
#endif
#endif // _COSIM_COROUTINE_SIM_H_
