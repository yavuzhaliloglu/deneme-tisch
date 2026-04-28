/*
 * Copyright (c) 2026, Yavuz Haliloglu.
 * All rights reserved.
 *
 * CC1190 GPIO Driver Skeleton
 */

#ifndef CC1190_H_
#define CC1190_H_

#include <stdbool.h>

/**
 * \brief Initialize CC1190 front-end control pins
 */
void cc1190_init(void);

/**
 * \brief Enable TX mode (PA_EN=1, LNA_EN=0)
 * \param high_gain True to enable HGM pin, false otherwise
 */
void cc1190_tx_enable(bool high_gain);

/**
 * \brief Enable RX mode (PA_EN=0, LNA_EN=1)
 * \param high_gain True to enable HGM pin, false otherwise
 */
void cc1190_rx_enable(bool high_gain);

/**
 * \brief Enter idle mode (PA_EN=0, LNA_EN=0)
 */
void cc1190_idle(void);

#endif /* CC1190_H_ */
