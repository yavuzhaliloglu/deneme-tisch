/*
 * Copyright (c) 2026, Yavuz Halıloğlu.
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 * 3. Neither the name of the copyright holder nor the names of its
 *    contributors may be used to endorse or promote products derived
 *    from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS
 * FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE
 * COPYRIGHT HOLDERS OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT,
 * INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING,
 * BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
 * LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
 * CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
 * LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN
 * ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 *
 * This file is part of the tisch-etsi-868 project, an extension of
 * the Contiki-NG operating system.
 */

/**
 * \addtogroup tsch-duty-cycle
 * @{
 *
 * \file
 *         Implementation of the TSCH duty cycle observer.
 *
 *         The module maintains a fixed-size array of TSCH_DC_BUCKETS
 *         buckets. Each bucket stores (i) the cumulative on-time
 *         recorded during its corresponding slice, and (ii) the global
 *         slice index at which it was last updated. This second field
 *         is the key to detecting stale data: when the slice index of
 *         a bucket no longer matches the current slice (modulo
 *         TSCH_DC_BUCKETS), its content is older than Tobs and must
 *         be discarded.
 *
 *         Time references are kept relative to module initialization
 *         using rtimer ticks. Unsigned subtraction is used throughout,
 *         which produces correct elapsed-time values even when the
 *         underlying counter wraps around within a single Tobs.
 *
 *         The fast path (tsch_dc_record_tx) is O(1) and free of
 *         logging or floating-point arithmetic; it is intended for
 *         invocation from the TSCH slot context. The check and getter
 *         paths protect their reads with a short critical section so
 *         that an interleaved record_tx invocation cannot leave the
 *         observed sum in an inconsistent state.
 */

#include "contiki.h"
#include "sys/critical.h"
#include "sys/rtimer.h"
#include "net/mac/tsch/tsch-duty-cycle.h"

#include <string.h>  /* memset */

/* Log configuration */
#include "sys/log.h"
#define LOG_MODULE "TSCH-DC"
#define LOG_LEVEL  LOG_LEVEL_MAC

/*---------------------------------------------------------------------------*/
/* Internal types                                                            */
/*---------------------------------------------------------------------------*/

/**
 * \brief One bucket in the sliding window.
 *
 *        ton_us         Cumulative on-air time recorded in the slice
 *                       this bucket currently represents.
 *        last_slice_idx Global (monotonic) slice index when this
 *                       bucket was last touched. A value differing
 *                       from the current global slice means the
 *                       bucket is stale and its ton_us is invalid.
 */
struct dc_bucket {
  uint32_t ton_us;
  uint32_t last_slice_idx;
};

/*---------------------------------------------------------------------------*/
/* Module state                                                              */
/*---------------------------------------------------------------------------*/

static struct dc_bucket buckets[TSCH_DC_BUCKETS];
static rtimer_clock_t   start_ticks;
static uint8_t          initialized = 0;

/*---------------------------------------------------------------------------*/
/* Helpers                                                                   */
/*---------------------------------------------------------------------------*/

/**
 * \brief Compute the current global slice index.
 *
 *        Elapsed time is computed using unsigned subtraction relative
 *        to start_ticks, which produces a correct delta even across a
 *        single rtimer wrap. The result is divided by the bucket
 *        duration to yield a monotonically increasing slice index
 *        (subject to the same wrap caveat as elapsed_us).
 */
static uint32_t
current_slice_idx(void)
{
  rtimer_clock_t now = RTIMER_NOW();
  rtimer_clock_t elapsed_ticks = now - start_ticks;  /* unsigned, wrap-safe */
  uint32_t elapsed_us = (uint32_t)RTIMERTICKS_TO_US(elapsed_ticks);
  return elapsed_us / TSCH_DC_BUCKET_US;
}

/**
 * \brief Refresh a bucket if it is stale.
 *
 *        If the bucket's last update belonged to a different global
 *        slice than the one currently being written, its content
 *        belongs to a previous (now-expired) Tobs window and must
 *        be cleared before new data is added.
 */
static void
refresh_bucket(uint8_t idx, uint32_t cur_slice)
{
  if(buckets[idx].last_slice_idx != cur_slice) {
    buckets[idx].ton_us = 0;
    buckets[idx].last_slice_idx = cur_slice;
  }
}

/**
 * \brief Sum the on-time of all non-stale buckets.
 *
 *        A bucket is non-stale when its last_slice_idx is within the
 *        current Tobs window (i.e., cur_slice - last_slice_idx is
 *        strictly less than TSCH_DC_BUCKETS). Stale buckets are
 *        ignored without being modified; they will be cleared
 *        lazily on their next refresh_bucket() call.
 *
 *        Caller is expected to hold the critical section.
 */
static uint32_t
compute_total_ton_us(uint32_t cur_slice)
{
  uint32_t total = 0;
  uint8_t i;

  for(i = 0; i < TSCH_DC_BUCKETS; i++) {
    /* Unsigned subtract: if last_slice_idx > cur_slice (impossible in
     * normal operation but defensive), the result wraps to a very
     * large number, which trivially exceeds TSCH_DC_BUCKETS and
     * causes the bucket to be skipped. */
    uint32_t age = cur_slice - buckets[i].last_slice_idx;
    if(age < TSCH_DC_BUCKETS) {
      total += buckets[i].ton_us;
    }
  }
  return total;
}

/*---------------------------------------------------------------------------*/
/* Public API                                                                */
/*---------------------------------------------------------------------------*/

void
tsch_dc_init(void)
{
  memset(buckets, 0, sizeof(buckets));
  start_ticks = RTIMER_NOW();
  initialized = 1;
  LOG_INFO("Duty cycle observer initialized: %u buckets x %lu us, "
           "Tobs=%lu us, limit=%u (x100)\n",
           (unsigned)TSCH_DC_BUCKETS,
           (unsigned long)TSCH_DC_BUCKET_US,
           (unsigned long)TSCH_DC_TOBS_US,
           (unsigned)TSCH_DC_LIMIT_X100);
}

/*---------------------------------------------------------------------------*/
void
tsch_dc_record_tx(uint32_t tx_duration_us)
{
  uint32_t cur_slice;
  uint8_t idx;

  if(!initialized) {
    return;
  }
  if(tx_duration_us == 0) {
    return;
  }

  cur_slice = current_slice_idx();
  idx = (uint8_t)(cur_slice % TSCH_DC_BUCKETS);

  /* If we are the first writer in this slice, the bucket is stale
   * (it holds data from a Tobs ago) and must be cleared first. */
  refresh_bucket(idx, cur_slice);

  /* Cap a single bucket at TSCH_DC_BUCKET_US to avoid pathological
   * accumulation if the caller reports a duration larger than the
   * bucket itself (a misconfiguration; should never happen with
   * realistic packet sizes). */
  if(tx_duration_us > TSCH_DC_BUCKET_US) {
    tx_duration_us = TSCH_DC_BUCKET_US;
  }
  if(buckets[idx].ton_us + tx_duration_us < buckets[idx].ton_us) {
    /* Defensive: addition would overflow uint32_t (≈71 minutes of
     * tx in a single bucket — unreachable in practice). */
    buckets[idx].ton_us = TSCH_DC_BUCKET_US;
  } else {
    buckets[idx].ton_us += tx_duration_us;
  }
}

/*---------------------------------------------------------------------------*/
tsch_dc_result_t
tsch_dc_check_allowed(uint32_t planned_tx_us)
{
  uint32_t cur_slice;
  uint32_t ton_cum;
  uint64_t projected_ratio_x100;
  int_master_status_t cs;

#if !TSCH_DC_ENFORCE
  /* Observation-only mode: never block. */
  (void)planned_tx_us;
  return TSCH_DC_OK;
#else

  if(!initialized) {
    return TSCH_DC_ERROR;
  }

  cur_slice = current_slice_idx();

  /* Critical section: ensure ton_cum is consistent with respect to
   * an interleaving tsch_dc_record_tx() invocation. */
  cs = critical_enter();
  ton_cum = compute_total_ton_us(cur_slice);
  critical_exit(cs);

  /* projected = (ton_cum + planned) / Tobs, expressed in basis points
   * (x100). 64-bit intermediate to avoid overflow when ton_cum is
   * close to Tobs. */
  projected_ratio_x100 =
      ((uint64_t)(ton_cum + planned_tx_us) * 10000UL) / TSCH_DC_TOBS_US;

  if(projected_ratio_x100 > (uint64_t)TSCH_DC_LIMIT_X100) {
    return TSCH_DC_OVERFLOW;
  }
  return TSCH_DC_OK;

#endif /* TSCH_DC_ENFORCE */
}

/*---------------------------------------------------------------------------*/
uint16_t
tsch_dc_get_current_percent_x100(void)
{
  uint32_t cur_slice;
  uint32_t ton_cum;
  uint64_t ratio_x100;
  int_master_status_t cs;

  if(!initialized) {
    return 0;
  }

  cur_slice = current_slice_idx();

  cs = critical_enter();
  ton_cum = compute_total_ton_us(cur_slice);
  critical_exit(cs);

  ratio_x100 = ((uint64_t)ton_cum * 10000UL) / TSCH_DC_TOBS_US;

  /* Cap at 100% to avoid surprising callers with values > 10000
   * in the (nominally impossible) event of arithmetic anomalies. */
  if(ratio_x100 > 10000UL) {
    return 10000;
  }
  return (uint16_t)ratio_x100;
}

/** @} */