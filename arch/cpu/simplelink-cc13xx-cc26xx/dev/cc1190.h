/*
 * cc1190.h
 *
 * CC1190 Range Extender GPIO kontrol surucusu - API basligi
 *
 * CC1190, CC1312R'nin disinda ayri bir IC'dir. Uc kontrol pini var:
 *   PA_EN  : Power Amplifier enable  (Tx sirasinda HIGH)
 *   LNA_EN : Low Noise Amplifier enable (Rx sirasinda HIGH)
 *   HGM    : High Gain Mode select   (yuksek guc / O bandi icin HIGH)
 *
 * KURAL: PA_EN ve LNA_EN ayni anda HIGH olamaz - donanim hasari riski!
 *
 * Bu surucu TSCH slot operasyonunun Tx ve Rx fazlarindan cagrilir
 * (bkz. Mimari Doc B.4.2.4).
 *
 * Doc ref:  B.4.2.3 (CC1190 GPIO Kontrol Surucusu)
 * Branch:   feature/phy-layer
 * Sorumlu:  Gokhan
 */

#ifndef CC1190_H_
#define CC1190_H_

#include "contiki.h"
#include <stdbool.h>
#include <stdint.h>

/* ------------------------------------------------------------------ */
/* Surucu enable/disable makrosu                                      */
/* ------------------------------------------------------------------ */
/* project-conf.h'da CC1190_CONF_ENABLED 1 ise surucu derlemeye girer.
 * Faz 1'de (Z1) bu makro tanimsiz, fonksiyonlar bos no-op olur. */
#ifdef CC1190_CONF_ENABLED
#define CC1190_ENABLED  CC1190_CONF_ENABLED
#else
#define CC1190_ENABLED  0
#endif

/* ------------------------------------------------------------------ */
/* CC1190 ic durumu (debug ve TSCH icin)                              */
/* ------------------------------------------------------------------ */
typedef enum {
  CC1190_STATE_IDLE = 0,    /* PA=0, LNA=0  - dusuk guc */
  CC1190_STATE_TX,          /* PA=1, LNA=0  - veri gonderiyor */
  CC1190_STATE_RX           /* PA=0, LNA=1  - veri aliyor */
} cc1190_state_t;

/* ------------------------------------------------------------------ */
/* HGM (High Gain Mode) secimi                                        */
/* ------------------------------------------------------------------ */
/* Doc B.4.2.2: L bandi -> low gain (0), O bandi -> high gain (1) */
#define CC1190_GAIN_LOW   false   /* L bandi: +14 dBm (25 mW) */
#define CC1190_GAIN_HIGH  true    /* O bandi: +27 dBm (500 mW) */

/* ------------------------------------------------------------------ */
/* PUBLIC API                                                          */
/* ------------------------------------------------------------------ */

/**
 * \brief CC1190 GPIO pinlerini ilkler ve idle durumuna getirir.
 *
 * Sistem boot'unda bir kez cagrilmali. Pinleri OUTPUT yapar,
 * tum pinleri LOW (idle) durumuna ceker.
 */
void cc1190_init(void);

/**
 * \brief Tx modunu acar: PA_EN=1, LNA_EN=0, HGM=high_gain.
 *
 * \param high_gain  true ise HGM=1 (O bandi), false ise HGM=0 (L bandi)
 *
 * UYARI: Bu fonksiyon PA_EN'i acmadan once LNA_EN'i kapatir.
 * Asla iki amplifikatoru ayni anda aktif birakmaz.
 */
void cc1190_tx_enable(bool high_gain);

/**
 * \brief Rx modunu acar: PA_EN=0, LNA_EN=1, HGM=high_gain.
 *
 * \param high_gain  true ise HGM=1 (O bandi), false ise HGM=0 (L bandi)
 */
void cc1190_rx_enable(bool high_gain);

/**
 * \brief Idle moda alir: PA_EN=0, LNA_EN=0. Dusuk guc tuketimi.
 */
void cc1190_idle(void);

/**
 * \brief Mevcut durumu doner (debug / unit test icin).
 */
cc1190_state_t cc1190_get_state(void);

#endif /* CC1190_H_ */