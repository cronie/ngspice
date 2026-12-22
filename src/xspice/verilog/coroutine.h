#ifndef _COSIM_COROUTINE_H_
#define _COSIM_COROUTINE_H_

#if defined(__MINGW32__) || defined(_MSC_VER)
#include <windows.h> // Windows has a simple co-routine library - "Fibers"

/* Coroutine context information. */

struct cr_ctx {
    LPVOID              spice_fiber;    // OS-provided coroutine context.
    LPVOID              cosim_fiber;    // OS-provided context and stack.
};
#else
/* On a Unix-like OS the co-simulation gets its own stack with makecontext() and
 * runs in the calling thread: swapcontext() switches between the two. (Upstream
 * used a second thread and two condition variables: every switch then put one
 * thread to sleep and woke the other, which cost far more than the simulation
 * itself when d_cosim is called at every time point.)
 */

#include <stddef.h>
#include <ucontext.h>

struct cr_ctx {
    ucontext_t          spice_uc;       // Where ngspice continues.
    ucontext_t          cosim_uc;       // Where the co-simulator continues.
    void               *stack;          // The co-simulator's stack.
    size_t              stack_size;
    void             *(*fn)(void *);    // The co-simulator's entry point.
    void               *data;
};

#endif /* ucontext code. */
#endif // _COSIM_COROUTINE_H_

