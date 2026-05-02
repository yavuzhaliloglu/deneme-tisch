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
#include "sys/clock.h"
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

#if DUTY_CYCLE_TEST_ENABLED
static uint32_t lifetime_tx_count[TSCH_DC_CHANNEL_NUM];
static uint32_t lifetime_tx_us[TSCH_DC_CHANNEL_NUM];
#endif /* DUTY_CYCLE_TEST_ENABLED */

/*---------------------------------------------------------------------------*/
/* Module state                                                              */
/*---------------------------------------------------------------------------*/

static struct dc_bucket buckets[TSCH_DC_CHANNEL_NUM][TSCH_DC_BUCKETS];
static uint8_t channel_info[TSCH_DC_CHANNEL_NUM];
static clock_time_t start_clock;
static uint8_t initialized = 0;

/*---------------------------------------------------------------------------*/
/* Helpers                                                                   */
/*---------------------------------------------------------------------------*/

/**
 * \brief Find the index of a channel in the hopping sequence.
 */

static int8_t find_channel_idx(uint8_t channel) {
  for(uint8_t i = 0; i < TSCH_DC_CHANNEL_NUM; i++) {
    if(channel_info[i] == channel) {
      return i;
    }
  }
  return -1; /* Channel not in hopping sequence */
}

/**
 * \brief Compute the current global slice index.
 *
 *        Uses clock_time() rather than RTIMER_NOW() for the underlying
 *        time reference. On platforms where rtimer_clock_t is 16-bit
 *        (e.g., Cooja mote, Z1), RTIMER_NOW() wraps every ~2 seconds,
 *        which would corrupt elapsed-time computation across longer
 *        intervals. clock_time_t is 64-bit by default in Contiki-NG
 *        and does not wrap in any practical experiment duration.
 *
 *        The intermediate elapsed-microseconds value remains uint32_t,
 *        which wraps after ~71 minutes. For longer continuous runs the
 *        caller should periodically reset the module or this should be
 *        promoted to uint64_t.
 */
static uint32_t
current_slice_idx(void)
{
  clock_time_t now = clock_time();
  clock_time_t elapsed_ticks = now - start_clock;  /* 64-bit, wrap-free */
  // Duty-Cycle TO-DO: Check for much longer test
  uint64_t elapsed_us =
      (uint64_t)elapsed_ticks * 1000000UL / CLOCK_SECOND;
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
refresh_bucket(uint8_t ch_idx, uint8_t bucket_idx, uint32_t cur_slice)
{
  if(buckets[ch_idx][bucket_idx].last_slice_idx != cur_slice) {
    buckets[ch_idx][bucket_idx].ton_us = 0;
    buckets[ch_idx][bucket_idx].last_slice_idx = cur_slice;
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
compute_total_ton_us(uint8_t ch_idx, uint32_t cur_slice)
{
  uint32_t total = 0;
  uint8_t i;

  for(i = 0; i < TSCH_DC_BUCKETS; i++) {
    uint32_t age = cur_slice - buckets[ch_idx][i].last_slice_idx;
    if(age < TSCH_DC_BUCKETS) {
      total += buckets[ch_idx][i].ton_us;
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
#if DUTY_CYCLE_TEST_ENABLED
  memset(lifetime_tx_count, 0, sizeof(lifetime_tx_count));
  memset(lifetime_tx_us, 0, sizeof(lifetime_tx_us));
#endif
  memset(buckets, 0, sizeof(buckets));
  start_clock = clock_time();
  initialized = 1;
  LOG_INFO("Duty cycle observer initialized: %u buckets x %lu us, "
           "Tobs=%lu us, limit=%u (x100)\n",
           (unsigned)TSCH_DC_BUCKETS,
           (unsigned long)TSCH_DC_BUCKET_US,
           (unsigned long)TSCH_DC_TOBS_US,
           (unsigned)TSCH_DC_LIMIT_X100);

  for(uint8_t ch_idx = 0; ch_idx < TSCH_DC_CHANNEL_NUM; ch_idx++) {
    LOG_INFO("  Channel %u: %u\n", ch_idx, TSCH_DEFAULT_HOPPING_SEQUENCE[ch_idx]);
    channel_info[ch_idx] = TSCH_DEFAULT_HOPPING_SEQUENCE[ch_idx];
  }
}

/*---------------------------------------------------------------------------*/
void
tsch_dc_record_tx(uint8_t channel, uint32_t tx_duration_us)
{
  uint32_t cur_slice;
  uint8_t bucket_idx;
  int8_t ch_idx;

  if(!initialized) {
    return;
  }
  if(tx_duration_us == 0) {
    return;
  }

  ch_idx = find_channel_idx(channel);
  if(ch_idx < 0) {
    /* Channel not in hopping sequence; ignore. */
    return;
  }

  cur_slice = current_slice_idx();
  bucket_idx = (uint8_t)(cur_slice % TSCH_DC_BUCKETS);

#if DUTY_CYCLE_TEST_ENABLED
  lifetime_tx_count[ch_idx]++;
  lifetime_tx_us[ch_idx] += tx_duration_us;
#endif
  refresh_bucket((uint8_t)ch_idx, bucket_idx, cur_slice);

  if(tx_duration_us > TSCH_DC_BUCKET_US) {
    tx_duration_us = TSCH_DC_BUCKET_US;
  }
  if(buckets[ch_idx][bucket_idx].ton_us + tx_duration_us
     < buckets[ch_idx][bucket_idx].ton_us) {
    buckets[ch_idx][bucket_idx].ton_us = TSCH_DC_BUCKET_US;
  } else {
    buckets[ch_idx][bucket_idx].ton_us += tx_duration_us;
  }
}


/*---------------------------------------------------------------------------*/
tsch_dc_result_t
tsch_dc_check_allowed(uint8_t channel, uint32_t planned_tx_us)
{
  uint32_t cur_slice;
  uint32_t ton_cum;
  uint64_t projected_ratio_x100;
  int_master_status_t cs;
  int8_t ch_idx;

#if !TSCH_DC_ENFORCE
  (void)channel;
  (void)planned_tx_us;
  return TSCH_DC_OK;
#else

  if(!initialized) {
    return TSCH_DC_ERROR;
  }

  ch_idx = find_channel_idx(channel);
  if(ch_idx < 0) {
    return TSCH_DC_ERROR;
  }

  cur_slice = current_slice_idx();

  cs = critical_enter();
  ton_cum = compute_total_ton_us((uint8_t)ch_idx, cur_slice);
  critical_exit(cs);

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
tsch_dc_get_current_percent_x100(uint8_t channel)
{
  uint32_t cur_slice;
  uint32_t ton_cum;
  uint64_t ratio_x100;
  int_master_status_t cs;
  int8_t ch_idx;

  if(!initialized) {
    return 0;
  }

  ch_idx = find_channel_idx(channel);
  if(ch_idx < 0) {
    return 0;
  }

  cur_slice = current_slice_idx();

  cs = critical_enter();
  ton_cum = compute_total_ton_us((uint8_t)ch_idx, cur_slice);
  critical_exit(cs);

  ratio_x100 = ((uint64_t)ton_cum * 10000UL) / TSCH_DC_TOBS_US;

  if(ratio_x100 > 10000UL) {
    return 10000;
  }
  return (uint16_t)ratio_x100;
}

#if DUTY_CYCLE_TEST_ENABLED
void
tsch_dc_get_lifetime_stats(uint8_t channel, tsch_dc_lifetime_stats_t *out)
{
  int_master_status_t cs;
  int8_t ch_idx;

  if(out == NULL) {
    return;
  }

  /* Default safe values */
  out->total_tx_count = 0;
  out->total_tx_us = 0;

  if(!initialized) {
    return;
  }

  ch_idx = find_channel_idx(channel);
  if(ch_idx < 0) {
    return;
  }

  /* Atomic read of two related counters */
  cs = critical_enter();
  out->total_tx_count = lifetime_tx_count[ch_idx];
  out->total_tx_us    = lifetime_tx_us[ch_idx];
  critical_exit(cs);
}
#endif /* DUTY_CYCLE_TEST_ENABLED */
/** @} */