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
 * \addtogroup tsch
 * @{
 *
 * \defgroup tsch-duty-cycle TSCH Duty Cycle Enforcement
 * @{
 *
 * \file
 *         Duty cycle enforcement for TSCH per ETSI EN 300 220-2 V3.3.1.
 *
 *         Implements a sliding-window observer of cumulative on-time
 *         (Ton_cum) over a configurable observation period (Tobs),
 *         tracked independently for each channel in the TSCH hopping
 *         sequence. The window is divided into TSCH_DC_BUCKETS equal
 *         slices of TSCH_DC_BUCKET_US microseconds each. Each completed
 *         transmission contributes its on-air duration to the bucket
 *         corresponding to its start time, in the row associated with
 *         the channel on which it was sent. The per-channel duty cycle
 *         ratio is derived as Ton_cum / Tobs and compared against a
 *         parametric limit (TSCH_DC_LIMIT_X100).
 *
 *         The module is platform-independent and band-agnostic. The
 *         same object code runs unchanged on Phase 1 (Z1 @ 2.4 GHz,
 *         Cooja simulation) and Phase 2 (CC1312R + CC1190 @ 868 MHz,
 *         hardware). Per-band differences (limit, observation window)
 *         are supplied by project-conf.h macros.
 *
 *         Time accounting is performed in microseconds throughout.
 *         Callers operating in rtimer ticks must convert using
 *         RTIMERTICKS_TO_US() before invoking the public API.
 *
 *         All functions in this module use only integer arithmetic
 *         and perform no logging, allocation, or blocking I/O. The
 *         O(1) record path is safe for slot context; the O(N) check
 *         and getter paths iterate over TSCH_DC_BUCKETS entries.
 *
 * \author
 *         Yavuz Halıloğlu
 */

#ifndef TSCH_DUTY_CYCLE_H_
#define TSCH_DUTY_CYCLE_H_

#include "contiki.h"
#include <stdint.h>
#include "os/net/mac/tsch/tsch-const.h"
#include "os/net/mac/tsch/tsch-conf.h"

/*---------------------------------------------------------------------------*/
/* Configuration                                                             */
/*---------------------------------------------------------------------------*/

/**
 * \brief Number of channels tracked by the duty cycle observer.
 *
 *        Derived at compile time from the size of
 *        TSCH_DEFAULT_HOPPING_SEQUENCE. The observer allocates one
 *        independent sliding window per entry in this sequence, so the
 *        per-channel duty cycle limit is enforced separately on each
 *        physical channel used by TSCH.
 */
#define TSCH_DC_CHANNEL_NUM (sizeof(TSCH_DEFAULT_HOPPING_SEQUENCE) / sizeof(TSCH_DEFAULT_HOPPING_SEQUENCE[0]))

/**
 * \brief Number of buckets in the sliding window.
 *
 *        The observation period (Tobs) is divided into TSCH_DC_BUCKETS
 *        equal-size slices. Default 60 buckets of 1 minute each yields
 *        Tobs = 1 hour, matching ETSI EN 300 220-2 §4.3.3.
 *
 *        Override via -DTSCH_CONF_DC_BUCKETS=N or in project-conf.h.
 */
#ifdef TSCH_CONF_DC_BUCKETS
#define TSCH_DC_BUCKETS  TSCH_CONF_DC_BUCKETS
#else
#define TSCH_DC_BUCKETS  60
#endif

/**
 * \brief Duration of one bucket, in microseconds.
 *
 *        Default 60 seconds. The product TSCH_DC_BUCKETS *
 *        TSCH_DC_BUCKET_US defines Tobs (the total observation period).
 *        For accelerated testing in simulation, Tobs may be scaled down
 *        (e.g., bucket_us = 1,000,000 -> Tobs = 60 seconds).
 */
#ifdef TSCH_CONF_DC_BUCKET_US
#define TSCH_DC_BUCKET_US  TSCH_CONF_DC_BUCKET_US
#else
#define TSCH_DC_BUCKET_US  ((uint32_t)60UL * 1000000UL)
#endif

/**
 * \brief Total observation period (Tobs), in microseconds.
 *        Derived as TSCH_DC_BUCKETS * TSCH_DC_BUCKET_US.
 */
#define TSCH_DC_TOBS_US  ((uint32_t)TSCH_DC_BUCKETS * TSCH_DC_BUCKET_US)

/**
 * \brief Duty cycle limit, expressed in basis points (x100):
 *
 *            Limit | Value
 *            ------+-------
 *            0.1%  |    10
 *            1.0%  |   100   (ETSI L band default)
 *            10.0% |  1000   (ETSI O band default)
 *            100%  | 10000
 *
 *        Default 100 (1%, conservative -- matches L band).
 *        Phase 2 O band must override to 1000 in project-conf.h.
 */
#ifdef TSCH_CONF_DC_LIMIT_X100
#define TSCH_DC_LIMIT_X100  TSCH_CONF_DC_LIMIT_X100
#else
#define TSCH_DC_LIMIT_X100  100
#endif

/**
 * \brief Enforcement mode.
 *
 *        1 (default): tsch_dc_check_allowed() returns TSCH_DC_OVERFLOW
 *           when the limit would be exceeded; the caller is expected
 *           to drop or defer the transmission. Standard-compliant.
 *
 *        0: tsch_dc_check_allowed() always returns TSCH_DC_OK.
 *           Useful for debugging or for measuring native MAC
 *           performance without compliance constraints.
 */
#ifdef TSCH_CONF_DC_ENFORCE
#define TSCH_DC_ENFORCE  TSCH_CONF_DC_ENFORCE
#else
#define TSCH_DC_ENFORCE  1
#endif

#ifdef DUTY_CYCLE_CONF_TEST_ENABLED
#define DUTY_CYCLE_TEST_ENABLED  DUTY_CYCLE_CONF_TEST_ENABLED
#else
#define DUTY_CYCLE_TEST_ENABLED  1
#endif

/*---------------------------------------------------------------------------*/
/* Public types                                                              */
/*---------------------------------------------------------------------------*/

/**
 * \brief Result of a duty cycle pre-check.
 */
typedef enum {
  TSCH_DC_OK = 0,    /**< Transmission is permitted. */
  TSCH_DC_OVERFLOW,  /**< Would exceed the duty cycle limit; tx must not proceed. */
  TSCH_DC_ERROR      /**< Module not initialized, or internal failure. */
} tsch_dc_result_t;

/*---------------------------------------------------------------------------*/
/* Public API                                                                */
/*---------------------------------------------------------------------------*/

/**
 * \brief Initialize the duty cycle observer.
 *
 *        Clears all per-channel buckets, populates the internal
 *        channel-to-row lookup table from TSCH_DEFAULT_HOPPING_SEQUENCE,
 *        and records the module start time. Must be called once at
 *        TSCH startup, before any record_tx or check_allowed
 *        invocation.
 *
 *        Safe to call from process context. Not safe from interrupt
 *        or slot context.
 */
void tsch_dc_init(void);

/**
 * \brief Record a completed transmission on a given channel.
 *
 *        Updates the per-channel sliding window so that subsequent
 *        check_allowed() calls for the same channel reflect the new
 *        on-time. Intended to be called from the TSCH slot context
 *        immediately after the radio has finished transmitting
 *        (regardless of MAC-level ACK outcome -- duty cycle accounts
 *        for energy radiated, not for delivery success).
 *
 *        This function is O(1) and performs no logging, allocation, or
 *        floating-point operations. Safe for slot context.
 *
 *        The call is silently ignored if any of the following hold:
 *        the module has not been initialized via tsch_dc_init(),
 *        \p tx_duration_us is zero, or \p channel is not present in
 *        TSCH_DEFAULT_HOPPING_SEQUENCE.
 *
 * \param channel        Physical channel on which the transmission
 *                       took place. Must be one of the channels in
 *                       TSCH_DEFAULT_HOPPING_SEQUENCE; otherwise the
 *                       call is a no-op.
 * \param tx_duration_us Duration of the transmission in microseconds,
 *                       measured as the time the radio was actively
 *                       radiating (preamble through end of payload).
 *                       Values larger than TSCH_DC_BUCKET_US are
 *                       clamped to a single bucket's capacity.
 */
void tsch_dc_record_tx(uint8_t channel, uint32_t tx_duration_us);

/**
 * \brief Check whether a planned transmission on a given channel is
 *        permitted under the current per-channel duty cycle limit.
 *
 *        Computes (Ton_cum + planned_tx_us) for the sliding window
 *        associated with \p channel and compares the resulting ratio
 *        against TSCH_DC_LIMIT_X100. Does not modify state.
 *
 *        When TSCH_DC_ENFORCE is 0, this function always returns
 *        TSCH_DC_OK (observation-only mode), regardless of the channel
 *        argument.
 *
 *        This function is O(TSCH_DC_BUCKETS) and uses only integer
 *        arithmetic. Safe for slot context.
 *
 * \param channel       Physical channel on which the transmission is
 *                      planned. Must be one of the channels in
 *                      TSCH_DEFAULT_HOPPING_SEQUENCE.
 * \param planned_tx_us Planned transmission duration in microseconds.
 *
 * \retval TSCH_DC_OK        The transmission is allowed.
 * \retval TSCH_DC_OVERFLOW  Would exceed the duty cycle limit on
 *                           \p channel.
 * \retval TSCH_DC_ERROR     Module not initialized, or \p channel is
 *                           not present in the hopping sequence.
 */
tsch_dc_result_t tsch_dc_check_allowed(uint8_t channel, uint32_t planned_tx_us);

/**
 * \brief Return the current duty cycle ratio for a given channel,
 *        in basis points (x100).
 *
 *        Computed as (Ton_cum * 10000) / Tobs over the sliding window
 *        of \p channel. Directly comparable to TSCH_DC_LIMIT_X100.
 *        Useful for diagnostics, runtime statistics, and figures in
 *        the accompanying paper.
 *
 *        Safe to call from any context.
 *
 * \param channel Physical channel to query. Must be one of the
 *                channels in TSCH_DEFAULT_HOPPING_SEQUENCE.
 *
 * \return Current duty cycle for \p channel in basis points. Zero if
 *         the module has not been initialized, no transmissions have
 *         been recorded on \p channel, or \p channel is not present
 *         in the hopping sequence. Capped at 10000 (100%) to avoid
 *         arithmetic anomalies.
 */
uint16_t tsch_dc_get_current_percent_x100(uint8_t channel);

#if DUTY_CYCLE_TEST_ENABLED
// TO-DOO: For testing only
typedef struct {
  uint32_t total_tx_count;
  uint32_t total_tx_us;
} tsch_dc_lifetime_stats_t;

void tsch_dc_get_lifetime_stats(uint8_t channel,
                                tsch_dc_lifetime_stats_t *out);
#endif /* DUTY_CYCLE_TEST_ENABLED */
/** @} */
/** @} */

#endif /* TSCH_DUTY_CYCLE_H_ */