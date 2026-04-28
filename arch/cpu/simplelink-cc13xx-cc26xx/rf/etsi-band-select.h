/*
 * etsi-band-select.h
 *
 * ETSI EN 300 220-2 L ve O bandi secim wrapper'i.
 *
 * Bu dosya prop-mode.c'yi DOGRUDAN patch'lemek yerine onun yaninda
 * cesit eden bir secim katmani saglar. project-conf.h'da
 *   #define ETSI_BAND ETSI_BAND_L   veya
 *   #define ETSI_BAND ETSI_BAND_O
 * makrosuna gore dogru SmartRF tablosunu ve CC1190 gain modunu seder.
 *
 * Doc ref:  B.2.2 (faz gecisi makrolarla), B.4.2.1, B.4.2.2
 * Branch:   feature/phy-layer
 */

#ifndef ETSI_BAND_SELECT_H_
#define ETSI_BAND_SELECT_H_

#include "contiki.h"
#include <stdbool.h>
#include <stdint.h>

/* ------------------------------------------------------------------ */
/* Bant tanimlari                                                      */
/* ------------------------------------------------------------------ */
#define ETSI_BAND_L   1   /* 865-868 MHz, 12 kanal, +14 dBm,  %1 DC */
#define ETSI_BAND_O   2   /* 869.525 MHz, 1 kanal, +27 dBm, %10 DC */

/* Kullanici project-conf.h'da ETSI_BAND tanimlamamissa varsayilan L */
#ifndef ETSI_BAND
#warning "ETSI_BAND tanimlanmamis - L bandi varsayilani kullaniliyor"
#define ETSI_BAND  ETSI_BAND_L
#endif

/* Sanity check */
#if (ETSI_BAND != ETSI_BAND_L) && (ETSI_BAND != ETSI_BAND_O)
#error "ETSI_BAND ya ETSI_BAND_L ya da ETSI_BAND_O olmali"
#endif

/* ------------------------------------------------------------------ */
/* Bant-bagimli sabitler (compile-time)                               */
/* ------------------------------------------------------------------ */
#if ETSI_BAND == ETSI_BAND_L
  #define ETSI_NUM_CHANNELS         12U
  #define ETSI_DC_LIMIT_PERMIL      10    /* %1 = 10/1000 */
  #define ETSI_HGM_MODE             false /* low gain */
  #define ETSI_BAND_NAME_STR        "L"
#else  /* ETSI_BAND == ETSI_BAND_O */
  #define ETSI_NUM_CHANNELS          1U
  #define ETSI_DC_LIMIT_PERMIL     100    /* %10 = 100/1000 */
  #define ETSI_HGM_MODE             true  /* high gain */
  #define ETSI_BAND_NAME_STR        "O"
#endif

/* ------------------------------------------------------------------ */
/* PUBLIC API                                                          */
/* ------------------------------------------------------------------ */

/**
 * \brief Aktif banti baslatir: SmartRF tablosunu yukler, CC1190 init eder.
 *        prop-mode.c radyoyu acmadan once cagrilmali.
 */
void etsi_band_init(void);

/**
 * \brief Verilen kanal indeksinin merkez frekansini doner (kHz).
 *        L bandinda 0..11, O bandinda sadece 0 gecerlidir.
 *        Gecersiz indekste 0 doner.
 */
uint32_t etsi_band_get_freq_khz(uint8_t channel);

/**
 * \brief Tx gecisi: CC1190'i Tx moduna ali, dogru gain ile.
 *        TSCH slot operasyonunun Tx fazinda cagrilir.
 */
void etsi_band_pre_tx(void);

/**
 * \brief Rx gecisi: CC1190'i Rx moduna ali.
 *        TSCH slot operasyonunun Rx fazinda cagrilir.
 */
void etsi_band_pre_rx(void);

/**
 * \brief Idle gecisi: CC1190'i kapat (dusuk guc).
 *        TSCH slot operasyonu bitince cagrilir.
 */
void etsi_band_post_op(void);

/**
 * \brief Aktif bant adini doner ("L" veya "O") - log/debug icin.
 */
const char *etsi_band_get_name(void);

#endif /* ETSI_BAND_SELECT_H_ */