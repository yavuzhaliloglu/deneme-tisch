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
 *         (Ton_cum) over a configurable observation period (Tobs). The
 *         window is divided into TSCH_DC_BUCKETS equal slices of
 *         TSCH_DC_BUCKET_US microseconds each. Each completed
 *         transmission contributes its on-air duration to the bucket
 *         corresponding to its start time. The duty cycle ratio is
 *         derived as Ton_cum / Tobs and compared against a parametric
 *         limit (TSCH_DC_LIMIT_X100).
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
 * \brief Number of channels in the hopping sequence.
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
 *        Clears all buckets and records the module start time. Must be
 *        called once at TSCH startup, before any record_tx or
 *        check_allowed invocation.
 *
 *        Safe to call from process context. Not safe from interrupt
 *        or slot context.
 */
void tsch_dc_init(void);

/**
 * \brief Record a completed transmission.
 *
 *        Updates the sliding window so that subsequent check_allowed()
 *        calls reflect the new on-time. Intended to be called from the
 *        TSCH slot context immediately after the radio has finished
 *        transmitting (regardless of MAC-level ACK outcome -- duty cycle
 *        accounts for energy radiated, not for delivery success).
 *
 *        This function is O(1) and performs no logging, allocation, or
 *        floating-point operations. Safe for slot context.
 *
 *        If the module has not been initialized via tsch_dc_init(),
 *        the call is silently ignored.
 *
 * \param tx_duration_us Duration of the transmission in microseconds,
 *                       measured as the time the radio was actively
 *                       radiating (preamble through end of payload).
 */
void tsch_dc_record_tx(uint8_t channel, uint32_t tx_duration_us);

/**
 * \brief Check whether a planned transmission is permitted under the
 *        current duty cycle limit.
 *
 *        Computes (Ton_cum + planned_tx_us) and compares the resulting
 *        ratio against TSCH_DC_LIMIT_X100. Does not modify state.
 *
 *        When TSCH_DC_ENFORCE is 0, this function always returns
 *        TSCH_DC_OK (observation-only mode).
 *
 *        This function is O(TSCH_DC_BUCKETS) and uses only integer
 *        arithmetic. Safe for slot context.
 *
 * \param planned_tx_us Planned transmission duration in microseconds.
 *
 * \retval TSCH_DC_OK        The transmission is allowed.
 * \retval TSCH_DC_OVERFLOW  Would exceed the duty cycle limit.
 * \retval TSCH_DC_ERROR     Module not initialized, or invalid argument.
 */
tsch_dc_result_t tsch_dc_check_allowed(uint8_t channel, uint32_t planned_tx_us);

/**
 * \brief Return the current duty cycle ratio in basis points (x100).
 *
 *        Computed as (Ton_cum * 10000) / Tobs. Directly comparable to
 *        TSCH_DC_LIMIT_X100. Useful for diagnostics, runtime statistics,
 *        and figures in the accompanying paper.
 *
 *        Safe to call from any context.
 *
 * \return Current duty cycle in basis points. Zero if the module has
 *         not been initialized or no transmissions have been recorded.
 *         Capped at 10000 (100%) to avoid arithmetic anomalies.
 */
uint16_t tsch_dc_get_current_percent_x100(uint8_t channel);

/** @} */
/** @} */

#endif /* TSCH_DUTY_CYCLE_H_ */