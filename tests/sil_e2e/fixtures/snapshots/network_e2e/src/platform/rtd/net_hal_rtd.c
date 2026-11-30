/* L05/M08 RTD backend, common part (S32K1 RTD 3.x / S32K3 RTD 7.x).
 * Owns what every link shares: the millisecond time base (application tick
 * hooks, NET_BOARD_NOW_MS_HOOK or OsIf; net_board_cfg.h), the conversion of
 * ISR stamps to Network ms, the ISR <-> foreground critical section, the start
 * order, the NetHalBackendOps registration, the per-link submit dispatch and
 * the bounded ISR ring drain. Link parts: net_hal_rtd_can.c (FlexCAN) and
 * net_hal_rtd_uart.c (LPUART, only the UART links of the node profile).
 * Generated-config names come from net_board_cfg.h. Same file builds against
 * the host mock SDK (sdk_mock/rtd) and the real RTD.
 *
 * Application clock (VSS contract: received_at_ms is on the VSS clock axis,
 * the tick is read in the ISR and converted in the main context only):
 * Network now is the nowMs handed to Net_MainFunction(), set here through
 * net_hal_rtd_set_now(); there is no millisecond counter of its own.
 *
 * RTD symbols used here (verified against both bring-up projects' headers):
 *   OsIf_GetCounter, OsIf_GetElapsed, OsIf_MicrosToTicks (time base C only). */
#include <stdint.h>
#include <string.h>
#include "network/net_hal_rtd.h"
#include "net_hal_rtd_internal.h"
#include "net_board_cfg.h"
#include "OsIf.h"

NetHalRtdCore net_hal_rtd_core;
#define rtd net_hal_rtd_core
static volatile NetHalRtdOwner hal_owner;

/* Drain budget: one drain never offers the adapter more entries than its RX
 * queue holds. The queue is not always empty when a pass starts: a step whose
 * poll budget ends right after the Port poll took bytes on demand
 * (net_hal_rtd_port) leaves them there, so net_hal_rtd_drain() also takes no
 * more than the queue's free slots (net_hal_adapter_rx_room). The rest waits
 * in the ISR rings; an adapter overflow would hold the link (port error). */
typedef char net_board_drain_budget_in_range[(NET_BOARD_ISR_DRAIN_BUDGET >= 1u &&
                                              NET_BOARD_ISR_DRAIN_BUDGET <= NET_HAL_RX_CAPACITY) ? 1 : -1];

#define UART_LINKS (NET_BOARD_UART_M_LINK || NET_BOARD_UART_C_LINK)

#if defined(NET_BOARD_TIME_APP_TICK)
#define TIME_SOURCE NET_HAL_RTD_TIME_APP_TICK
#elif defined(NET_BOARD_NOW_MS_HOOK)
#define TIME_SOURCE NET_HAL_RTD_TIME_NOW_MS_HOOK
#else
#define TIME_SOURCE NET_HAL_RTD_TIME_OSIF
#endif

static void inc(uint32_t *v) { if (*v != UINT32_MAX) ++*v; }

bool net_hal_rtd_owner_claim(NetHalRtdOwner owner)
{
    bool claimed = false;
    uint32_t key;
    if (owner != NET_HAL_RTD_OWNER_PRODUCTION && owner != NET_HAL_RTD_OWNER_UART_DIAGNOSTIC)
        return false;
    key = net_board_irq_save();
    if (hal_owner == NET_HAL_RTD_OWNER_NONE) { hal_owner = owner; claimed = true; }
    net_board_irq_restore(key);
    return claimed;
}

bool net_hal_rtd_owner_release(NetHalRtdOwner owner, bool cleanup_succeeded)
{
    bool released = false;
    uint32_t key = net_board_irq_save();
    if (hal_owner == owner) {
        if (cleanup_succeeded) { hal_owner = NET_HAL_RTD_OWNER_NONE; released = true; }
        else hal_owner = NET_HAL_RTD_OWNER_UNCERTAIN;
    }
    net_board_irq_restore(key);
    return released;
}

NetHalRtdOwner net_hal_rtd_owner_get(void)
{
    NetHalRtdOwner owner;
    uint32_t key = net_board_irq_save();
    owner = hal_owner;
    net_board_irq_restore(key);
    return owner;
}

void net_hal_rtd_record_rollback_failure(NetHalRtdRollbackStep step, uint32_t status)
{
    if (rtd.rollback_failed_step == (uint8_t)NET_HAL_RTD_ROLLBACK_NONE) {
        rtd.rollback_failed_step = (uint8_t)step;
        rtd.rollback_rtd_status = status;
    }
}

NetHalRtdHardwareInitStatus net_hal_rtd_hardware_init_status(void)
{
    NetHalRtdHardwareInitStatus status;
    uint32_t key = net_board_irq_save();
    if (rtd.rollback_attempted && !rtd.rollback_succeeded) status = NET_HAL_RTD_HW_ROLLBACK_FAILED;
    else if (rtd.rollback_attempted || rtd.start_failed) status = NET_HAL_RTD_HW_FAILED;
    else if (rtd.started && rtd.diag.started) status = NET_HAL_RTD_HW_PREPARED;
    else if (rtd.init_in_progress) status = NET_HAL_RTD_HW_INITIALIZING;
    else status = NET_HAL_RTD_HW_NOT_INITIALIZED;
    net_board_irq_restore(key);
    return status;
}

static NetStatus rollback_start(NetStatus original_status)
{
    uint32_t key;
    bool ok = true;
    key = net_board_irq_save();
    rtd.started = false;
    rtd.diag.started = false;
    rtd.start_failed = true;
    rtd.init_in_progress = false;
    rtd.rollback_in_progress = true;
    rtd.rollback_attempted = true;
    net_board_irq_restore(key);
#if UART_LINKS
    if (!net_hal_rtd_uart_rollback()) ok = false;
#endif
    if (!net_hal_rtd_can_rollback()) ok = false;
    key = net_board_irq_save();
    rtd.rollback_in_progress = false;
    rtd.rollback_succeeded = ok;
    net_board_irq_restore(key);
    (void)net_hal_rtd_owner_release(NET_HAL_RTD_OWNER_PRODUCTION, ok);
    return original_status;
}

/* ------------------------------------------------------------- time ----- */
uint64_t net_hal_rtd_now_locked(void)
{
#if defined(NET_BOARD_TIME_APP_TICK)
    /* Last Net_MainFunction() nowMs, extended to 64 bits (net_hal_rtd_set_now). */
#elif defined(NET_BOARD_NOW_MS_HOOK)
    rtd.now_ms = NET_BOARD_NOW_MS_HOOK();
#else
    uint32_t ticks = OsIf_GetElapsed(&rtd.time_ref, NET_BOARD_TIME_COUNTER);
    uint64_t total = (uint64_t)rtd.tick_rest + ticks;
    rtd.now_ms += total / rtd.ticks_per_ms;
    rtd.tick_rest = (uint32_t)(total % rtd.ticks_per_ms);
#endif
    return rtd.now_ms;
}

uint32_t net_hal_rtd_isr_stamp_locked(void)
{
#if defined(NET_BOARD_TIME_APP_TICK)
    return NET_BOARD_ISR_TICK_HOOK();   /* raw tick only: no conversion in the ISR */
#else
    return (uint32_t)net_hal_rtd_now_locked();
#endif
}

uint64_t net_hal_rtd_place_stamp(uint32_t stamp)
{
    uint32_t key, ms, back;
    uint64_t now;
    key = net_board_irq_save();
    now = net_hal_rtd_now_locked();
    net_board_irq_restore(key);
#if defined(NET_BOARD_TIME_APP_TICK)
    ms = NET_BOARD_TICK_TO_MS_HOOK(stamp);
#else
    ms = stamp;                         /* the ISR stored milliseconds */
#endif
    /* Place the 32-bit time on the 64-bit axis relative to now. A time ahead
     * of now (the tick arrived after the application read nowMs, in the same
     * pass) is placed at now: never later than now, at most one pass early.
     * A time further back than the axis start cannot be a capture time: now,
     * counted apart. */
    back = (uint32_t)now - ms;
    if (back > 0x7FFFFFFFu) {
        uint32_t ahead = ms - (uint32_t)now;
        inc(&rtd.diag.tick_future_clamped);
        if (ahead > rtd.diag.tick_ahead_max_ms) rtd.diag.tick_ahead_max_ms = ahead;
        return now;
    }
    if ((uint64_t)back > now) {
        inc(&rtd.diag.tick_unplaceable);
        return now;
    }
    return now - back;
}

bool net_hal_rtd_set_now(uint64_t now_ms)
{
#if defined(NET_BOARD_TIME_APP_TICK)
    uint32_t key = net_board_irq_save();
    if (now_ms > rtd.now_ms) rtd.now_ms = now_ms;
    net_board_irq_restore(key);
    return true;
#else
    (void)now_ms;
    return false;
#endif
}

/* Under time base A the main context writes now_ms only with interrupts masked
 * (net_hal_rtd_set_now) and an ISR never writes it, so an ISR read never sees
 * half a write. The same state as Network now: no RAM of its own. */
uint32_t net_hal_rtd_last_now_ms32(void)
{
    const volatile uint64_t *now = &rtd.now_ms;
    return (uint32_t)*now;
}

NetUpperCapture net_hal_rtd_capture_now(uint64_t port_epoch)
{
    NetUpperCapture c;
    uint32_t key;
    net_wire_zero(&c, sizeof(c));   /* before masking interrupts */
    key = net_board_irq_save();
    c.port_epoch = port_epoch;
    c.captured_at_ms = net_hal_rtd_now_locked();
    c.timestamp_known = true;
    net_board_irq_restore(key);
    return c;
}

/* ------------------------------------------------ NetHalBackendOps ------ */
static NetStatus ops_now(void *context, uint64_t *out)
{
    uint32_t key;
    (void)context;
    if (out == NULL) return NET_INVALID_ARGUMENT;
    if (!rtd.started) return NET_NOT_CONFIGURED;
    key = net_board_irq_save();
    *out = net_hal_rtd_now_locked();
    net_board_irq_restore(key);
    return NET_OK;
}

static uintptr_t ops_enter(void *context) { (void)context; return (uintptr_t)net_board_irq_save(); }
static void ops_leave(void *context, uintptr_t prior) { (void)context; net_board_irq_restore((uint32_t)prior); }

static NetStatus ops_submit(void *context, const NetHalTransfer *t)
{
    (void)context;
    if (t == NULL) return NET_INVALID_ARGUMENT;
    switch (t->packet.link) {
    case NET_WIRE_CAN:
        if (!rtd.started) return NET_NOT_CONFIGURED;
        return net_hal_rtd_can_submit(t);
#if UART_LINKS
    case NET_WIRE_UART_M:
    case NET_WIRE_UART_C:
        if (!rtd.started) return NET_NOT_CONFIGURED;
        return net_hal_rtd_uart_submit(t); /* NOT_CONFIGURED for a link this profile lacks */
#endif
    default:
        return NET_NOT_CONFIGURED; /* link not compiled in for this profile */
    }
}

static const NetHalBackendOps rtd_ops = { ops_now, ops_enter, ops_leave, ops_submit };

/* -------------------------------------------------------- foreground ---- */
NetStatus net_hal_rtd_config(NetHalAdapter *adapter, const NetHalRtdConfig *in, NetHalConfig *out)
{
    if (adapter == NULL || in == NULL || out == NULL || in->can_port_epoch == 0u) return NET_INVALID_ARGUMENT;
#if NET_BOARD_UART_M_LINK
    if (in->uart_m_port_epoch == 0u) return NET_INVALID_ARGUMENT;
#endif
#if NET_BOARD_UART_C_LINK
    if (in->uart_c_port_epoch == 0u) return NET_INVALID_ARGUMENT;
#endif
    if (net_hal_rtd_owner_get() != NET_HAL_RTD_OWNER_NONE) return NET_BUSY;
    memset(&rtd, 0, sizeof(rtd));
    net_hal_rtd_can_reset();
    rtd.adapter = adapter;
    rtd.can_epoch = in->can_port_epoch;
    rtd.configured = true;
    rtd.diag.time_source = (uint8_t)TIME_SOURCE;
    rtd.diag.isr_ring_capacity = NET_BOARD_CAN_ISR_RING;
    rtd.diag.isr_drain_budget = NET_BOARD_ISR_DRAIN_BUDGET;
    memset(out, 0, sizeof(*out));
    out->binding_selected = true;
    out->enabled_links = NET_HAL_LINK_BIT(NET_WIRE_CAN);
    out->port_epoch[NET_WIRE_CAN] = in->can_port_epoch;
    out->ops = &rtd_ops;
    out->context = &rtd;
#if UART_LINKS
    return net_hal_rtd_uart_reset(in, out);
#else
    return NET_OK;
#endif
}

NetStatus net_hal_rtd_start(void)
{
    NetStatus st;
    uint32_t key;
    if (!rtd.configured || rtd.started || rtd.start_failed) return NET_INVALID_ARGUMENT;
    if (!net_hal_rtd_owner_claim(NET_HAL_RTD_OWNER_PRODUCTION)) return NET_BUSY;
    key = net_board_irq_save();
    rtd.init_in_progress = true;
    net_board_irq_restore(key);

#if !defined(NET_BOARD_TIME_APP_TICK) && !defined(NET_BOARD_NOW_MS_HOOK)
    rtd.ticks_per_ms = OsIf_MicrosToTicks(1000U, NET_BOARD_TIME_COUNTER);
    rtd.diag.ticks_per_ms = rtd.ticks_per_ms;
    if (rtd.ticks_per_ms == 0u) {
        key = net_board_irq_save();
        rtd.diag.init_failed_step = NET_HAL_RTD_STEP_TIME;
        rtd.start_failed = true;
        rtd.init_in_progress = false;
        net_board_irq_restore(key);
        (void)net_hal_rtd_owner_release(NET_HAL_RTD_OWNER_PRODUCTION, true);
        return NET_NOT_CONFIGURED;
    }
    rtd.time_ref = OsIf_GetCounter(NET_BOARD_TIME_COUNTER);
#endif

    st = net_hal_rtd_can_prepare();
    if (st != NET_OK) return rollback_start(st);
#if UART_LINKS
    net_hal_rtd_uart_prepare();
#endif
    rtd.started = true; /* callbacks may fire from here on */
    st = net_hal_rtd_can_arm();
    if (st != NET_OK) return rollback_start(st);
#if UART_LINKS
    st = net_hal_rtd_uart_arm();
    if (st != NET_OK) return rollback_start(st);
#endif
    key = net_board_irq_save();
    rtd.diag.started = true;
    rtd.init_in_progress = false;
    net_board_irq_restore(key);
    return NET_OK;
}

uint32_t net_hal_rtd_drain(void)
{
    uint32_t n, budget = NET_BOARD_ISR_DRAIN_BUDGET;
    size_t room;
    if (!rtd.started) return 0u;
    /* Never more than the adapter queue has room for (see the budget check above). */
    room = net_hal_adapter_rx_room(rtd.adapter);
    if (room < budget) budget = (uint32_t)room;
#if UART_LINKS
    /* Shared budget (the adapter RX queue holds one event per UART byte),
     * CAN first: a UART byte that does not fit here is taken on demand by the
     * Port poll before the M06 timer check (net_hal_rtd_port), so it never
     * waits behind CAN frames; CAN frames, which keep their own capture time,
     * are not starved by a busy UART line. */
    n = net_hal_rtd_can_drain(budget);
    n += net_hal_rtd_uart_drain(budget - n);
#else
    n = net_hal_rtd_can_drain(budget);
#endif
    if (n > rtd.diag.main_drained_max) rtd.diag.main_drained_max = n;
    return n;
}

/* ------------------------------------------------ service Port hand-off -- */
/* M06 receiver contract (net_upper_uart.h, receiver poll): its timer check
 * runs only after the capture queue is drained AND the Port poll reported no
 * work, with the real clock now; a byte captured before that check is refused
 * afterwards (TIME_HOLD, the rest of the frame lost). A received UART byte
 * still in an ISR byte ring is part of the capture queue. So while one taken
 * at or before the service's clock reading waits there, the poll hands it
 * over instead of reporting no work. A byte captured after that reading may
 * wait: it cannot be older than the check. CAN frames are never taken here
 * (one budget per pass, docs C8; a CAN frame keeps its capture time). */
static const NetUpperPortOps *adapter_port_ops;
static uint64_t service_now_ms;
static bool service_now_known;

static NetStatus port_now(void *context, uint64_t *out)
{
    NetStatus st = adapter_port_ops->now_ms(context, out);
    if (st == NET_OK && out != NULL) { service_now_ms = *out; service_now_known = true; }
    return st;
}

static NetStatus port_submit(void *context, const NetUpperPacket *packet, NetTxKey key)
{
    return adapter_port_ops->submit(context, packet, key);
}

static NetStatus port_poll(void *context, NetUpperEvent *out)
{
    NetStatus st = adapter_port_ops->poll(context, out);
#if UART_LINKS
    if (st == NET_NO_WORK && rtd.started && service_now_known) {
        uint32_t n = net_hal_rtd_uart_drain_until(NET_BOARD_ISR_DRAIN_BUDGET, service_now_ms);
        if (n != 0u) {
            rtd.diag.uart_poll_drained = (rtd.diag.uart_poll_drained > UINT32_MAX - n) ?
                UINT32_MAX : rtd.diag.uart_poll_drained + n;
            st = adapter_port_ops->poll(context, out);
        }
    }
#endif
    return st;
}

NetUpperPort net_hal_rtd_port(NetHalAdapter *adapter)
{
    static const NetUpperPortOps ops = { port_now, port_submit, port_poll };
    NetUpperPort p = net_hal_adapter_port(adapter);
    adapter_port_ops = p.ops;
    service_now_known = false;
    p.ops = &ops;               /* same context: the adapter */
    return p;
}

void net_hal_rtd_service(void)
{
    uint32_t key;
    uint64_t now;
    if (!rtd.started) return;
    key = net_board_irq_save();
    now = net_hal_rtd_now_locked();
    net_board_irq_restore(key);
    net_hal_rtd_can_service(now);
#if UART_LINKS
    net_hal_rtd_uart_service(now);
#endif
}

NetStatus net_hal_rtd_diag(NetHalRtdDiag *out)
{
    uint32_t key;
    if (out == NULL) return NET_INVALID_ARGUMENT;
    key = net_board_irq_save();
    net_wire_copy(out, &rtd.diag, sizeof(*out));   /* interrupts masked: no byte-wise C library copy */
    net_board_irq_restore(key);
    return NET_OK;
}

NetStatus net_hal_rtd_uart_diagnostic_config(NetHalAdapter *adapter, uint64_t port_epoch,
                                              NetHalConfig *out)
{
#if NET_BOARD_UART_M_LINK
    NetHalRtdConfig in;
    NetStatus st;
    if (adapter == NULL || out == NULL || port_epoch == 0u) return NET_INVALID_ARGUMENT;
    if (!net_hal_rtd_owner_claim(NET_HAL_RTD_OWNER_UART_DIAGNOSTIC)) return NET_BUSY;
    memset(&rtd, 0, sizeof(rtd));
    memset(&in, 0, sizeof(in));
    memset(out, 0, sizeof(*out));
    in.can_port_epoch = port_epoch;
    in.uart_m_port_epoch = port_epoch;
    rtd.adapter = adapter;
    rtd.configured = true;
    rtd.diag.time_source = (uint8_t)TIME_SOURCE;
    out->binding_selected = true;
    out->ops = &rtd_ops;
    out->context = &rtd;
    st = net_hal_rtd_uart_reset(&in, out);
    if (st != NET_OK) {
        (void)net_hal_rtd_owner_release(NET_HAL_RTD_OWNER_UART_DIAGNOSTIC, true);
        return st;
    }
    out->enabled_links = NET_HAL_LINK_BIT(NET_WIRE_UART_M);
    out->port_epoch[NET_WIRE_CAN] = 0u;
    return NET_OK;
#else
    (void)adapter; (void)port_epoch; (void)out;
    return NET_NOT_CONFIGURED;
#endif
}

NetStatus net_hal_rtd_uart_diagnostic_start(void)
{
#if NET_BOARD_UART_M_LINK
    if (net_hal_rtd_owner_get() != NET_HAL_RTD_OWNER_UART_DIAGNOSTIC || !rtd.configured || rtd.started)
        return NET_NOT_CONFIGURED;
#if !defined(NET_BOARD_TIME_APP_TICK) && !defined(NET_BOARD_NOW_MS_HOOK)
    rtd.ticks_per_ms = OsIf_MicrosToTicks(1000U, NET_BOARD_TIME_COUNTER);
    if (rtd.ticks_per_ms == 0u) {
        (void)net_hal_rtd_owner_release(NET_HAL_RTD_OWNER_UART_DIAGNOSTIC, true);
        return NET_NOT_CONFIGURED;
    }
    rtd.time_ref = OsIf_GetCounter(NET_BOARD_TIME_COUNTER);
#endif
    net_hal_rtd_uart_prepare();
    rtd.started = true;
    rtd.diag.started = true;
    return NET_OK;
#else
    return NET_NOT_CONFIGURED;
#endif
}

void net_hal_rtd_uart_diagnostic_service(void)
{
#if NET_BOARD_UART_M_LINK
    if (rtd.started && net_hal_rtd_owner_get() == NET_HAL_RTD_OWNER_UART_DIAGNOSTIC)
        net_hal_rtd_uart_service(net_hal_rtd_now_locked());
#endif
}

uint32_t net_hal_rtd_uart_diagnostic_drain(void)
{
#if NET_BOARD_UART_M_LINK
    size_t room;
    uint32_t budget = NET_BOARD_ISR_DRAIN_BUDGET;
    if (!rtd.started || net_hal_rtd_owner_get() != NET_HAL_RTD_OWNER_UART_DIAGNOSTIC) return 0u;
    room = net_hal_adapter_rx_room(rtd.adapter);
    if (room < budget) budget = (uint32_t)room;
    return net_hal_rtd_uart_drain(budget);
#else
    return 0u;
#endif
}

NetStatus net_hal_rtd_uart_diagnostic_stop(void)
{
#if NET_BOARD_UART_M_LINK
    bool ok;
    uint32_t key;
    if (net_hal_rtd_owner_get() != NET_HAL_RTD_OWNER_UART_DIAGNOSTIC) return NET_NOT_CONFIGURED;
    key = net_board_irq_save();
    rtd.started = false;
    rtd.diag.started = false;
    net_board_irq_restore(key);
    ok = net_hal_rtd_uart_rollback();
    return net_hal_rtd_owner_release(NET_HAL_RTD_OWNER_UART_DIAGNOSTIC, ok) ? NET_OK : NET_HOLD;
#else
    return NET_NOT_CONFIGURED;
#endif
}
