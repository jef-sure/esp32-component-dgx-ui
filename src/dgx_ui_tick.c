/*
 * dgx_ui_tick.c
 *
 *  The ticks of widgets (dgx_ui_tick()): a widget told DGX_UI_EVENT_TICK every so many ms by dgx_ui_time(), the loop
 *  woken for it by dgx_ui_wake(). A list of the tree's, of the program's memory; dgx_ui_time() and dgx_ui_remove()
 *  reach it through the pointers dgx_ui_tick() names, so a program that neither gives a tick nor loads a
 *  description carries the tests of them alone.
 *
 *  Copyright (c) 2026 Anton Petrusevich
 *      Author: Anton Petrusevich
 */

#include "dgx_ui.h"
#include "dgx_ui_priv.h"

/* the tick's widget is in the tree: the one it was given for, not another put in its slot since */
static bool held(const dgx_ui_t *ui, const dgx_ui_tick_t *tick)
{
    const dgx_ui_node_t *n = dgx_ui_node(ui, tick->i);
    return n && n->widget && n->widget == tick->widget;
}

/* the ticks of widgets no longer in the tree let go */
static void prune(dgx_ui_t *ui)
{
    for (dgx_ui_tick_t **at = &ui->ticks; *at;)
        if (held(ui, *at)) at = &(*at)->next;
        else *at = (*at)->next;
}

/* the first tick of the chain from home whose time came, and its tree; NULL none */
static dgx_ui_tick_t *due(dgx_ui_t *home, uint32_t now_ms, dgx_ui_t **of)
{
    for (dgx_ui_t *tree = home; tree; tree = tree->popup)
        for (dgx_ui_tick_t *tick = tree->ticks; tick; tick = tick->next)
            if (held(tree, tick) && (!tick->begun || (int32_t)(now_ms - tick->at_ms) >= 0)) return *of = tree, tick;
    return NULL;
}

/* the chain from home: each tick whose time came told, the first at once; once after a stall. Nothing of a tick or its
   tree read after it is told: that on_event() may remove the widget, close the page and free its memory. So the chain is
   looked through anew for each, as many times at most as it had ticks: one given anew while told waits for the next
   step. Then the least of the next times kept in home, for dgx_ui_wake() */
static void step(dgx_ui_t *home, uint32_t now_ms)
{
    int       left = 0;
    dgx_ui_t *tree;
    for (tree = home; tree; tree = tree->popup)
        for (const dgx_ui_tick_t *tick = tree->ticks; tick; tick = tick->next)
            left += held(tree, tick) && (!tick->begun || (int32_t)(now_ms - tick->at_ms) >= 0);
    for (dgx_ui_tick_t *tick; left > 0 && (tick = due(home, now_ms, &tree)); --left) {
        tick->at_ms = tick->begun ? tick->at_ms + tick->period_ms : now_ms + tick->period_ms;
        if ((int32_t)(now_ms - tick->at_ms) >= 0) tick->at_ms = now_ms + tick->period_ms; /* a long stall: no burst */
        tick->begun = true;
        dgx_ui_tell(tree, tick->i, DGX_UI_EVENT_TICK);
    }
    home->tick_waits = false;
    for (tree = home; tree; tree = tree->popup)
        for (const dgx_ui_tick_t *tick = tree->ticks; tick; tick = tick->next) {
            if (!held(tree, tick)) continue;
            const uint32_t at = tick->begun ? tick->at_ms : now_ms;
            if (!home->tick_waits || (int32_t)(at - home->tick_at) < 0) home->tick_at = at;
            home->tick_waits = true;
        }
}

bool dgx_ui_tick(dgx_ui_t *ui, int i, dgx_ui_tick_t *tick, uint32_t period_ms)
{
    const dgx_ui_node_t *n = dgx_ui_node(ui, i);
    if (!n || !n->widget || !tick || !period_ms || period_ms > INT32_MAX) return false;
    for (dgx_ui_tick_t **at = &ui->ticks; *at; at = &(*at)->next)
        if (*at == tick) { /* given again: moved */
            *at = tick->next;
            break;
        }
    *tick     = (dgx_ui_tick_t){.next = ui->ticks, .widget = n->widget, .period_ms = period_ms, .i = (int16_t)i};
    ui->ticks = tick;
    DGX_UI_HOOK_NAME(dgx_ui_tick_step, step), DGX_UI_HOOK_NAME(dgx_ui_tick_prune, prune);
    return true;
}
