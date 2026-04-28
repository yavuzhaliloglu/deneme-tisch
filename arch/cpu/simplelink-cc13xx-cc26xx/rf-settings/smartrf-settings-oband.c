/*
 * smartrf-settings-oband.c
 *
 * SmartRF Studio'dan ihrac edilen O bandi register konfigurasyonlari.
 *
 * ============================================================
 * [DOLDURULACAK] BU DOSYA SU AN PLACEHOLDER ICERIYOR.
 * ============================================================
 * SmartRF Studio'da uretilmesi gereken konfigurasyon:
 *   - Frequency      : 869.525 MHz
 *   - Phy            : 2-GFSK 50 kbps
 *   - Tx Power       : 13 dBm (pre-PA, CC1190 PA +14 dB ile toplam +27 dBm)
 *   - Crystal        : Custom board'a gore (24 MHz veya 48 MHz)
 *
 * O bandi guvenligi: 500 mW e.r.p. acik ortamda yayinlanamaz.
 * Test sirasinda shielded oda veya 20 dB attenuator zorunlu (Doc B.7.2).
 *
 * Doc ref:  B.4.2.2 (parametre tablosu), B.9.1 (acik soru: SmartRF cikti)
 * Sorumlu:  Gokhan, Hafta 3 basi
 * Branch:   feature/phy-layer
 */

#include "rf/rf-settings/smartrf-settings-oband.h"

/* ================================================================== */
/* CMD_PROP_RADIO_DIV_SETUP                                            */
/* L bandindan TEK fark: txPower (CC1190 PA gain'i icin pre-PA seviyesi) */
/* ================================================================== */
rfc_CMD_PROP_RADIO_DIV_SETUP_t smartrf_oband_cmdPropRadioDivSetup = {
  .commandNo                = 0x3807,  /* CMD_PROP_RADIO_DIV_SETUP */
  .status                   = 0x0000,
  .pNextOp                  = 0,
  .startTime                = 0x00000000,
  .startTrigger.triggerType = 0x0,
  .startTrigger.bEnaCmd     = 0x0,
  .startTrigger.triggerNo   = 0x0,
  .startTrigger.pastTrig    = 0x0,
  .condition.rule           = 0x1,
  .condition.nSkip          = 0x0,
  .modulation.modType       = 0x1,     /* GFSK */
  .modulation.deviation     = 0x64,    /* [DOLDURULACAK] */
  .modulation.deviationStepSz = 0x0,
  .symbolRate.preScale      = 0xF,
  .symbolRate.rateWord      = 0x8000,  /* [DOLDURULACAK] 50 kbps */
  .symbolRate.decimMode     = 0x0,
  .rxBw                     = 0x52,    /* [DOLDURULACAK] */
  .preamConf.nPreamBytes    = 0x7,
  .preamConf.preamMode      = 0x0,
  .formatConf.nSwBits       = 0x18,
  .formatConf.bBitReversal  = 0x0,
  .formatConf.bMsbFirst     = 0x1,
  .formatConf.fecMode       = 0x0,
  .formatConf.whitenMode    = 0x7,
  .config.frontEndMode      = 0x0,
  .config.biasMode          = 0x1,
  .config.analogCfgMode     = 0x0,
  .config.bNoFsPowerUp      = 0x0,
  .txPower                  = 0xA73D,  /* [DOLDURULACAK] +13 dBm code */
  .pRegOverride             = 0,       /* [DOLDURULACAK] */
  .centerFreq               = 0x0365,  /* 869 MHz nominal */
  .intFreq                  = 0x8000,
  .loDivider                = 0x05
};

/* ================================================================== */
/* CMD_FS - 869.525 MHz tek frekans                                    */
/* ================================================================== */
rfc_CMD_FS_t smartrf_oband_cmdFs = {
  .commandNo                = 0x0803,
  .status                   = 0x0000,
  .pNextOp                  = 0,
  .startTime                = 0x00000000,
  .startTrigger.triggerType = 0x0,
  .startTrigger.bEnaCmd     = 0x0,
  .startTrigger.triggerNo   = 0x0,
  .startTrigger.pastTrig    = 0x0,
  .condition.rule           = 0x1,
  .condition.nSkip          = 0x0,
  .frequency                = 0x0365,  /* [DOLDURULACAK] 869.525 MHz int */
  .fractFreq                = 0x8666,  /* [DOLDURULACAK] 0.525 fraction */
  .synthConf.bTxMode        = 0x0,
  .synthConf.refFreq        = 0x0,
  .__dummy0                 = 0x00,
  .__dummy1                 = 0x00,
  .__dummy2                 = 0x00,
  .__dummy3                 = 0x0000
};

/* ================================================================== */
/* CMD_PROP_TX                                                          */
/* ================================================================== */
rfc_CMD_PROP_TX_t smartrf_oband_cmdPropTx = {
  .commandNo                = 0x3801,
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
  .pktLen                   = 0x14,
  .syncWord                 = 0x930B51DE,
  .pPkt                     = 0
};

/* ================================================================== */
/* CMD_PROP_RX                                                          */
/* ================================================================== */
rfc_CMD_PROP_RX_t smartrf_oband_cmdPropRx = {
  .commandNo                = 0x3802,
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
  .endTrigger.triggerType   = 0x1,
  .endTrigger.bEnaCmd       = 0x0,
  .endTrigger.triggerNo     = 0x0,
  .endTrigger.pastTrig      = 0x0,
  .endTime                  = 0x00000000,
  .pQueue                   = 0,
  .pOutput                  = 0
};