#ifndef _COSIM_COROUTINE_SHIM_H_
#define _COSIM_COROUTINE_SHIM_H_

/* Code that supplies a set of simple, portable functions for running
 * a co-simulation as a co-routine inside Ngspice: d_cosim shim side.
 * For Windows it also emulates the Unix dlopen() family of functions
 * for dynamic loading.
 */

#include "coroutine.h"

static void fail(const char *what, int why);

#if defined(__MINGW32__) || defined(_MSC_VER)
#define dlopen(name, type) LoadLibrary(name)
#define dlsym(handle, name) (void *)GetProcAddress(handle, name)
#define dlclose(handle) FreeLibrary(handle)
#define cr_safety() while (0)     // Not needed with Fibers.

static char *dlerror(void) // Lifted from dev.c.
{
    static const char errstr_fmt[] =
         "Unable to find message in dlerr(). System code = %lu";
    static char errstr[256];
    LPVOID lpMsgBuf;

    DWORD rc = FormatMessage(
            FORMAT_MESSAGE_ALLOCATE_BUFFER |
            FORMAT_MESSAGE_FROM_SYSTEM |
            FORMAT_MESSAGE_IGNORE_INSERTS,
            NULL,
            GetLastError(),
            MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
            (LPTSTR) &lpMsgBuf,
            0,
            NULL
            );

    if (rc == 0) { /* FormatMessage failed */
        (void) sprintf(errstr, errstr_fmt, (unsigned long) GetLastError());
    } else {
        snprintf(errstr, sizeof errstr, "%s", (char *)lpMsgBuf);
        LocalFree(lpMsgBuf);
    }
    return errstr;
} /* end of function dlerror */

static void cr_yield_to_sim(struct cr_ctx *ctx) {
    SwitchToFiber(ctx->cosim_fiber);
}

static void cr_init(struct cr_ctx *ctx, void *(*fn)(void *), void *data) {
    ctx->spice_fiber = ConvertThreadToFiber(NULL);

    /* Start the cosimulator fiber and wait for it to be ready. */

    ctx->cosim_fiber = CreateFiber(1024*1024, (void (*)(void *))fn, data);
    cr_yield_to_sim(ctx);
}

static void cr_cleanup(struct cr_ctx *ctx) {
    DeleteFiber(ctx->cosim_fiber);
}

static void cr_yield_to_spice(struct cr_ctx *ctx) {
    SwitchToFiber(ctx->spice_fiber);
}

#else // ucontext

#include <dlfcn.h>
#include <errno.h>
#include <signal.h>
#include <stdint.h>
#include <sys/mman.h>

#define CR_STACK_SIZE ((size_t)16 * 1024 * 1024) // Reserved, used on demand.

static void cr_yield_to_sim(struct cr_ctx *ctx) {
    if (swapcontext(&ctx->spice_uc, &ctx->cosim_uc))
        fail("swapcontext (sim)", errno);
}

static void cr_start(unsigned int lo, unsigned int hi) {
    struct cr_ctx *ctx;

    ctx = (struct cr_ctx *)(((uintptr_t)hi << 32) | (uintptr_t)lo);
    ctx->fn(ctx->data); // Does not return: it yields to spice for ever.
}

static void cr_init(struct cr_ctx *ctx, void *(*fn)(void *), void *data) {
    uintptr_t p = (uintptr_t)ctx;

    ctx->fn = fn;
    ctx->data = data;
    ctx->stack_size = CR_STACK_SIZE;
    ctx->stack = mmap(NULL, ctx->stack_size, PROT_READ | PROT_WRITE,
                      MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
    if (ctx->stack == MAP_FAILED)
        fail("mmap (co-simulator stack)", errno);
    if (getcontext(&ctx->cosim_uc))
        fail("getcontext", errno);
    ctx->cosim_uc.uc_stack.ss_sp = ctx->stack;
    ctx->cosim_uc.uc_stack.ss_size = ctx->stack_size;
    ctx->cosim_uc.uc_link = &ctx->spice_uc;

    /* Signals that are handled with longjump() in signal_handler.c
     * must be blocked while the co-simulator's stack is in use.
     */

    sigaddset(&ctx->cosim_uc.uc_sigmask, SIGINT);
    sigaddset(&ctx->cosim_uc.uc_sigmask, SIGFPE);
    sigaddset(&ctx->cosim_uc.uc_sigmask, SIGTTIN);
    sigaddset(&ctx->cosim_uc.uc_sigmask, SIGTTOU);
    sigaddset(&ctx->cosim_uc.uc_sigmask, SIGTSTP);
    sigaddset(&ctx->cosim_uc.uc_sigmask, SIGCONT);
    makecontext(&ctx->cosim_uc, (void (*)(void))cr_start, 2,
                (unsigned int)(p & 0xffffffffu), (unsigned int)(p >> 32));

    /* Start the cosimulator and wait for it to be ready. */

    cr_yield_to_sim(ctx);
}

static void cr_safety(void) {
    /* Done by the signal mask of the co-simulator's context. */
}

static void cr_cleanup(struct cr_ctx *ctx) {
    /* The co-simulator is suspended in cr_yield_to_spice(): drop its stack. */

    munmap(ctx->stack, ctx->stack_size);
    ctx->stack = NULL;
}

static void cr_yield_to_spice(struct cr_ctx *ctx) {
    swapcontext(&ctx->cosim_uc, &ctx->spice_uc);
}
#endif /* ucontext code. */
#endif // _COSIM_COROUTINE_SHIM_H_

