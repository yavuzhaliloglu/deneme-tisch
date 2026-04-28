/*
 * etsi-band-select.c
 *
 * ETSI L/O bant secim wrapper'i - implementasyon.
 *
 * Bu dosya tek basina derlenir ve aktif bandi compile-time'da secer.
 * SmartRF register tablolari placeholder olsa bile, bu dosyadaki
 * mantik dogrudur ve test edilebilir (frekans hesabi gibi).
 *
 * Doc ref:  B.2.2, B.4.2.1
 * Branch:   feature/phy-layer
 */

#include "rf/etsi-band-select.h"
#include "dev/cc1190.h"

#if ETSI_BAND == ETSI_BAND_L
  #include "rf/rf-settings/smartrf-settings-lband.h"
#else
  #include "rf/rf-settings/smartrf-settings-oband.h"
#endif

#include "sys/log.h"
#define LOG_MODULE "ETSI-Band"
#define LOG_LEVEL  LOG_LEVEL_INFO

/* ================================================================== */
/* PUBLIC API                                                          */
/* ================================================================== */

void
etsi_band_init(void)
{
  cc1190_init();
  /* HGM pinini bant secimine gore bir kez ayarla.
   * Sonraki tx/rx_enable cagrilarinda HGM zaten dogru olacak. */
  cc1190_idle();

  LOG_INFO("ETSI bant=%s, kanal_sayisi=%u, DC_limit_permil=%u\n",
           ETSI_BAND_NAME_STR,
           (unsigned)ETSI_NUM_CHANNELS,
           (unsigned)ETSI_DC_LIMIT_PERMIL);
}

uint32_t
etsi_band_get_freq_khz(uint8_t channel)
{
#if ETSI_BAND == ETSI_BAND_L
  return smartrf_lband_get_freq_khz(channel);
#else
  if(channel != 0) {
    return 0;  /* O bandinda sadece kanal 0 var */
  }
  return smartrf_oband_get_freq_khz();
#endif
}

void
etsi_band_pre_tx(void)
{
  cc1190_tx_enable(ETSI_HGM_MODE);
}

void
etsi_band_pre_rx(void)
{
  cc1190_rx_enable(ETSI_HGM_MODE);
}

void
etsi_band_post_op(void)
{
  cc1190_idle();
}

const char *
etsi_band_get_name(void)
{
  return ETSI_BAND_NAME_STR;
}