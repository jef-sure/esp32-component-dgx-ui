/*
 * dgx_ui_idle.c
 *
 *  The user's idle, one for the program (dgx_ui_idle()): the input calls of every tree tell it of the user through
 *  dgx_ui_idle_hook, home's dgx_ui_time() judges it and tells home's trees by a message of the program's number, 1 when
 *  it comes and 0 when the user wakes it; the input that wakes it spent unless the program says it acts. Its moment
 *  lies in home's repeat_key and repeat_at whenever no repeat holds them, so dgx_ui_wake() gives it as a repeat's. A
 *  program that names none carries none of it.
 *
 *  Copyright (c) 2026 Anton Petrusevich
 *      Author: Anton Petrusevich
 */

#include "dgx_ui_msg.h"
#include "dgx_ui_priv.h"

/* the program's idle, and its home: the trees of every task read them */
static dgx_ui_idle_t *_Atomic named;
static dgx_ui_t *_Atomic      named_home;

/*
 * What the input of every tree writes, kept here and not in the idle, as there is one for the program: a tree of
 * another task than home's gives input while home's step judges it. Its state and the count of the user's inputs share
 * one word, so that the step makes the idle come only if no input came since it read the time (a compare and exchange
 * of the word it read before), and an input that finds it come wakes it once. The rest read and written whole.
 */
enum { ACTIVE = 0, IDLE = 1, WOKEN = 2, STATE = 3, ONE_INPUT = 4 };
static struct {
    _Atomic uint32_t state;             /* ACTIVE, IDLE or WOKEN (come, then woken: told 0 at home's next step) */
    _Atomic uint32_t last_ms;           /* the user's last input known in time */
    atomic_uint      unstamped;         /* an input of no time: counted at the next step */
    atomic_uint      finger_down;       /* a finger on the screen, as the last report has it */
    atomic_uint      buttons_held;      /* a button of the pad held, as the last report has it */
    atomic_uint      spending;          /* the finger's gesture that woke it, spent up to its release */
    atomic_uint      spent_buttons;     /* the buttons held when they woke it, spent till let go */
    atomic_uint      wake_acts_stepped; /* the idle's wake_acts at home's last step, for the trees of other tasks */
} shared;

#define LOAD(what)         atomic_load_explicit(&(what), memory_order_relaxed)
#define STORE(what, value) atomic_store_explicit(&(what), (value), memory_order_relaxed)

/* whether a tree is home or lies over it, in home's task */
static bool at_home(const dgx_ui_t *ui)
{
    while (ui->under) ui = ui->under;
    return ui == LOAD(named_home);
}

/* the idle's moment in home's two members while no repeat holds them, and while it is still to come */
static void moment(dgx_ui_idle_t *idle)
{
    dgx_ui_t *home = idle->home;
    if (home->repeat_key >= 0 && home->repeat_key != DGX_UI_REPEAT_IDLE) return; /* a repeat's: the sooner */
    if (idle->idle || !idle->after_ms) {
        home->repeat_key = -1;
        return;
    }
    home->repeat_key = DGX_UI_REPEAT_IDLE, home->repeat_at = LOAD(shared.last_ms) + idle->after_ms;
}

/* the user did something: at ms (known), else counted at the next step; counted, and the idle woken if it had come.
   True: it wakes the idle and is spent. Of a tree of home's task the idle itself is written; of another's, only the
   words above, home's step telling the wake */
static bool user(dgx_ui_idle_t *idle, dgx_ui_t *ui, bool timed, uint32_t ms)
{
    if (timed) STORE(shared.last_ms, ms), STORE(shared.unstamped, false);
    else STORE(shared.unstamped, true);
    uint32_t was = atomic_load_explicit(&shared.state, memory_order_relaxed), now;
    do now = ((was & ~(uint32_t)STATE) + ONE_INPUT) | ((was & STATE) == IDLE ? WOKEN : was & STATE);
    while (!atomic_compare_exchange_weak_explicit(&shared.state, &was, now, memory_order_release, memory_order_relaxed));
    const bool home = at_home(ui);
    if (home && timed) moment(idle); /* the moment moved on, in home's task */
    if ((was & STATE) != IDLE) return false;
    if (home) idle->idle = false;
    return !(home ? idle->wake_acts : LOAD(shared.wake_acts_stepped));
}

static void tell(dgx_ui_idle_t *idle, uint8_t byte)
{
    dgx_ui_msg_t msg = {.what = idle->what, .count = 1};
    msg.bytes[0]     = byte;
    dgx_ui_take(idle->home, &msg);
    dgx_ui_msg_done(&msg);
}

/* home's step: what came without time counted now; a wake told 0, the idle come told 1, unless an input came since the
   time was read; its moment put again */
static void step(dgx_ui_idle_t *idle, uint32_t now_ms)
{
    STORE(shared.wake_acts_stepped, idle->wake_acts);
    uint32_t word = atomic_load_explicit(&shared.state, memory_order_acquire);
    if (LOAD(shared.unstamped)) STORE(shared.last_ms, now_ms), STORE(shared.unstamped, false);
    if (LOAD(shared.finger_down) || LOAD(shared.buttons_held)) STORE(shared.last_ms, now_ms); /* the user there, as the last report has it */
    if ((word & STATE) == WOKEN) {
        /* to ACTIVE: home's alone, an input meanwhile only adds to the count */
        word = atomic_fetch_sub_explicit(&shared.state, WOKEN, memory_order_acquire) - WOKEN;
        idle->idle = false;
        if (idle->told) idle->told = false, tell(idle, 0);
    }
    if (LOAD(named) != idle) return; /* a take() named another, or none */
    if ((word & STATE) == ACTIVE && idle->after_ms && (int32_t)(now_ms - LOAD(shared.last_ms)) >= (int32_t)idle->after_ms &&
        atomic_compare_exchange_strong_explicit(&shared.state, &word, word | IDLE, memory_order_acquire, memory_order_relaxed)) {
        idle->idle = idle->told = true;
        tell(idle, 1);
        if (LOAD(named) != idle) return;
    }
    moment(idle);
}

/* the finger: a gesture spent from the press that woke it to its release, to a new press, or to a report of no
   finger; else the user's if a finger is on the screen, went down or went up. On the screen or not as the last report
   has it, so that a source that reports changes alone keeps the idle away under a finger held */
static bool finger(dgx_ui_idle_t *idle, dgx_ui_t *ui, const dgx_ui_pointer_t *p)
{
    const bool on = p->down || p->pressed || p->released;
    STORE(shared.finger_down, (p->down || p->pressed) && !p->released);
    if (LOAD(shared.spending)) {
        STORE(shared.spending, false);
        if (!on) return false; /* no finger: the gesture ended unreported; not the user */
        if (!p->pressed) {
            user(idle, ui, true, p->ms);
            STORE(shared.spending, !p->released); /* spent up to its release */
            return true;
        }
        /* a new press: the release of the one before never came; this one is the user's as any */
    }
    if (!on) return false; /* no finger: not the user */
    if (!user(idle, ui, true, p->ms)) return false;
    STORE(shared.spending, !p->released);
    return true;
}

static bool on_input(dgx_ui_t *ui, int input, uint32_t ms, const dgx_ui_pointer_t *p, uint32_t *held)
{
    dgx_ui_idle_t *idle = atomic_load_explicit(&named, memory_order_acquire);
    if (!idle) return false;
    switch (input) {
    case DGX_UI_INPUT_REPEAT_ENDED:
        if (ui == LOAD(named_home)) moment(idle);
        return false;
    case DGX_UI_INPUT_FINGER: return finger(idle, ui, p);
    case DGX_UI_INPUT_BUTTONS: { /* true in the call that spends them */
        bool       spent    = false;
        const bool was_held = LOAD(shared.buttons_held); /* by the last report of any tree, the spent ones too */
        STORE(shared.buttons_held, *held != 0);
        STORE(shared.spent_buttons, LOAD(shared.spent_buttons) & (uint8_t)*held); /* let go: no longer spent */
        if ((*held || was_held) && user(idle, ui, true, ms)) STORE(shared.spent_buttons, (uint8_t)*held), spent = *held != 0; /* held, or let go now */
        *held &= ~(uint32_t)LOAD(shared.spent_buttons);
        return spent;
    }
    default: /* a key, code points: no time of their own */
        return user(idle, ui, false, 0);
    }
}

/* home's dgx_ui_time() */
static void on_step(dgx_ui_t *ui, uint32_t now_ms)
{
    dgx_ui_idle_t *idle = atomic_load_explicit(&named, memory_order_acquire); /* its home named before it */
    if (idle && ui == LOAD(named_home)) step(idle, now_ms);
}

void dgx_ui_idle(dgx_ui_t *home, dgx_ui_idle_t *idle, uint32_t now_ms)
{
    dgx_ui_idle_t *was = LOAD(named);
    if (was && was->home && was->home->repeat_key == DGX_UI_REPEAT_IDLE) was->home->repeat_key = -1;
    if (was && was != idle) was->idle = false; /* dropped: no longer idle to whoever reads it */
    STORE(named, NULL);
    if (!idle) return;
    const bool told = was == idle && idle->told; /* the same named again while told: 0 at the next step */
    idle->home = home, idle->last_ms = now_ms, idle->idle = false, idle->unstamped = false, idle->told = told;
    STORE(shared.last_ms, now_ms), STORE(shared.unstamped, false), STORE(shared.spending, false), STORE(shared.spent_buttons, 0);
    STORE(shared.finger_down, false), STORE(shared.buttons_held, false), STORE(shared.wake_acts_stepped, idle->wake_acts);
    STORE(shared.state, told ? WOKEN : ACTIVE); /* the count anew: home's step, of this task, compares nothing yet */
    STORE(named_home, home);
    atomic_store_explicit(&named, idle, memory_order_release);
    DGX_UI_HOOK_NAME(dgx_ui_idle_hook, on_input), DGX_UI_HOOK_NAME(dgx_ui_idle_step, on_step);
    moment(idle);
}

uint32_t dgx_ui_idle_for(const dgx_ui_idle_t *idle, uint32_t now_ms)
{
    if (idle != LOAD(named)) return idle->unstamped ? 0 : now_ms - idle->last_ms;
    return LOAD(shared.unstamped) ? 0 : now_ms - LOAD(shared.last_ms);
}
