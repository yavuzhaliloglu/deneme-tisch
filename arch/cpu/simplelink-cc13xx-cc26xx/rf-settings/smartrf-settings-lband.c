/*
 * smartrf-settings-lband.c
 *
 * SmartRF Studio'dan ihrac edilen L bandi register konfigurasyonlari.
 *
 * ============================================================
 * [DOLDURULACAK] BU DOSYA SU AN PLACEHOLDER ICERIYOR.
 * ============================================================
 * SmartRF Studio'da uretilmesi gereken konfigurasyon:
 *   - Frequency      : 865.125 MHz
 *   - Phy            : 2-GFSK 50 kbps
 *   - Tx Power       : 14 dBm
 *   - Crystal        : Custom board'a gore (24 MHz veya 48 MHz)
 *
 * SmartRF Studio'dan "Export RF Settings" yapip cikan
 * smartrf_settings.c dosyasinin icerigi asagidaki yapilara
 * yapistirilacak. Asagidaki taslak Contiki-NG'nin mevcut
 * launchpad-cc1352p-prop kart paketindeki kullanimla uyumlu.
 *
 * Doc ref:  B.4.2.2 (parametre tablosu), B.9.1 (acik soru: SmartRF cikti)
 * Sorumlu:  Gokhan, Hafta 3 basi
 * Branch:   feature/phy-layer
 */

#include "rf/rf-settings/smartrf-settings-lband.h"

/* ================================================================== */
/* CMD_PROP_RADIO_DIV_SETUP                                            */
/* Radyonun temel parametreleri: modulasyon, sembol orani, deviation,  */
/* Tx power, bant filtresi.                                            */
/* ================================================================== */
rfc_CMD_PROP_RADIO_DIV_SETUP_t smartrf_lband_cmdPropRadioDivSetup = {
  .commandNo                = 0x3807,  /* CMD_PROP_RADIO_DIV_SETUP */
  .status                   = 0x0000,
  .pNextOp                  = 0,
  .startTime                = 0x00000000,
  .startTrigger.triggerType = 0x0,     /* TRIG_NOW */
  .startTrigger.bEnaCmd     = 0x0,
  .startTrigger.triggerNo   = 0x0,
  .startTrigger.pastTrig    = 0x0,
  .condition.rule           = 0x1,     /* COND_NEVER */
  .condition.nSkip          = 0x0,
  .modulation.modType       = 0x1,     /* GFSK */
  .modulation.deviation     = 0x64,    /* [DOLDURULACAK] SmartRF cikti */
  .modulation.deviationStepSz = 0x0,
  .symbolRate.preScale      = 0xF,
  .symbolRate.rateWord      = 0x8000,  /* [DOLDURULACAK] SmartRF cikti */
  .symbolRate.decimMode     = 0x0,
  .rxBw                     = 0x52,    /* [DOLDURULACAK] */
  .preamConf.nPreamBytes    = 0x7,
  .preamConf.preamMode      = 0x0,
  .formatConf.nSwBits       = 0x18,
  .formatConf.bBitReversal  = 0x0,
  .formatConf.bMsbFirst     = 0x1,
  .formatConf.fecMode       = 0x0,
  .formatConf.whitenMode    = 0x7,
  .config.frontEndMode      = 0x0,     /* differential */
  .config.biasMode          = 0x1,     /* external bias */
  .config.analogCfgMode     = 0x0,
  .config.bNoFsPowerUp      = 0x0,
  .txPower                  = 0xA73F,  /* [DOLDURULACAK] +14 dBm code */
  .pRegOverride             = 0,       /* [DOLDURULACAK] override array */
  .centerFreq               = 0x0364,  /* 868 MHz nominal - FS ile ayrintili */
  .intFreq                  = 0x8000,
  .loDivider                = 0x05     /* 868 MHz icin /5 */
};

/* ================================================================== */
/* CMD_FS - Frekans sentezleyici komutu                                */
/* Kanal degistiginde frequency ve fractFreq alanlari guncellenir.     */
/* ================================================================== */
rfc_CMD_FS_t smartrf_lband_cmdFs = {
  .commandNo                = 0x0803,  /* CMD_FS */
  .status                   = 0x0000,
  .pNextOp                  = 0,
  .startTime                = 0x00000000,
  .startTrigger.triggerType = 0x0,
  .startTrigger.bEnaCmd     = 0x0,
  .startTrigger.triggerNo   = 0x0,
  .startTrigger.pastTrig    = 0x0,
  .condition.rule           = 0x1,
  .condition.nSkip          = 0x0,
  .frequency                = 0x0361,  /* [DOLDURULACAK] kanal 0 = 865.125 MHz */
  .fractFreq                = 0x2000,  /* [DOLDURULACAK] */
  .synthConf.bTxMode        = 0x0,
  .synthConf.refFreq        = 0x0,
  .__dummy0                 = 0x00,
  .__dummy1                 = 0x00,
  .__dummy2                 = 0x00,
  .__dummy3                 = 0x0000
};

/* ================================================================== */
/* CMD_PROP_TX - Veri gonderme komutu                                  */
/* ================================================================== */
rfc_CMD_PROP_TX_t smartrf_lband_cmdPropTx = {
  .commandNo                = 0x3801,  /* CMD_PROP_TX */
  .status                   = 0x0000,
  .pNextOp                  = 0,
  .startTime                = 0x00000000,
  .startTrigger.triggerType = 0x0,
  .startTrigger.bEnaCmd     = 0x0,
  .startTrigger.triggerNo   = 0x0,
  .startTrigger.pastTrig    = 0x0,
  .condition.rule           = 0x1,
  .condition.nSkip          = 0x0,
  .pktConf.bFsOff           = 0x0,
  .pktConf.bUseCrc          = 0x1,
  .pktConf.bVarLen          = 0x1,
  .pktLen                   = 0x14,    /* runtime'da overrride edilir */
  .syncWord                 = 0x930B51DE,
  .pPkt                     = 0
};

/* ================================================================== */
/* CMD_PROP_RX - Veri alma komutu                                      */
/* ================================================================== */
rfc_CMD_PROP_RX_t smartrf_lband_cmdPropRx = {
  .commandNo                = 0x3802,  /* CMD_PROP_RX */
  .status                   = 0x0000,
  .pNextOp                  = 0,
  .startTime                = 0x00000000,
  .startTrigger.triggerType = 0x0,
  .startTrigger.bEnaCmd     = 0x0,
  .startTrigger.triggerNo   = 0x0,
  .startTrigger.pastTrig    = 0x0,
  .condition.rule           = 0x1,
  .condition.nSkip          = 0x0,
  .pktConf.bFsOff           = 0x0,
  .pktConf.bRepeatOk        = 0x1,
  .pktConf.bRepeatNok       = 0x1,
  .pktConf.bUseCrc          = 0x1,
  .pktConf.bVarLen          = 0x1,
  .pktConf.bChkAddress      = 0x0,
  .pktConf.endType          = 0x0,
  .pktConf.filterOp         = 0x0,
  .rxConf.bAutoFlushIgnored = 0x1,
  .rxConf.bAutoFlushCrcErr  = 0x1,
  .rxConf.bIncludeHdr       = 0x1,
  .rxConf.bIncludeCrc       = 0x0,
  .rxConf.bAppendRssi       = 0x1,
  .rxConf.bAppendTimestamp  = 0x0,
  .rxConf.bAppendStatus     = 0x1,
  .syncWord                 = 0x930B51DE,
  .maxPktLen                = 0xFF,
  .address0                 = 0xAA,
  .address1                 = 0xBB,
  .endTrigger.triggerType   = 0x1,     /* TRIG_NEVER */
  .endTrigger.bEnaCmd       = 0x0,
  .endTrigger.triggerNo     = 0x0,
  .endTrigger.pastTrig      = 0x0,
  .endTime                  = 0x00000000,
  .pQueue                   = 0,
  .pOutput                  = 0
};

/* ================================================================== */
/* Yardimci fonksiyon: kanal indeksinden frekans                       */
/* ================================================================== */
uint32_t
smartrf_lband_get_freq_khz(uint8_t ch)
{
  if(ch >= LBAND_NUM_CHANNELS) {
    return 0;
  }
  return LBAND_CENTER_FREQ_KHZ_CH0
       + ((uint32_t)ch * LBAND_CHANNEL_SPACING_KHZ);
}
