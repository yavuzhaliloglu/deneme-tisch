/*
 * smartrf-settings-oband.h
 *
 * SmartRF Studio'dan ihrac edilen O bandi (869.4-869.65 MHz) konfigurasyonu
 * icin API basligi. Asil register tablosu .c dosyasinda.
 *
 * Konfigurasyon parametreleri (Doc B.4.2.2):
 *   Merkez frekansi : 869525 kHz (TEK kanal)
 *   Kanal sayisi   : 1 (kanal atlama YOK)
 *   Modulasyon     : 2-GFSK, 50 kbps
 *   Tx power       : +13 dBm pre-PA -> +27 dBm output (CC1190 HGM=1)
 *   CC1190 HGM     : 1 (high gain)
 *
 * NOT: Bu bantta kanal atlaması yapilmadigi icin TSCH hopping
 * sequence tek elemanli olur. Bu mimaride bilincli bir tasarim
 * karari (Doc B.3.2 son cumle): "bu sinir bildiri metninde onemli
 * bir karsilastirma noktasi olarak islenir."
 *
 * Doc ref:  B.4.2.1, B.4.2.2, B.3.2
 * Branch:   feature/phy-layer
 * Sorumlu:  Gokhan
 */

#ifndef SMARTRF_SETTINGS_OBAND_H_
#define SMARTRF_SETTINGS_OBAND_H_

#include <ti/devices/DeviceFamily.h>
#include DeviceFamily_constructPath(driverlib/rf_mailbox.h)
#include DeviceFamily_constructPath(driverlib/rf_common_cmd.h)
#include DeviceFamily_constructPath(driverlib/rf_prop_cmd.h)

/* ------------------------------------------------------------------ */
/* O Bandi sabit parametreleri                                        */
/* ------------------------------------------------------------------ */
#define OBAND_CENTER_FREQ_KHZ        869525U   /* tek kanal merkez kHz */
#define OBAND_NUM_CHANNELS                1U   /* tek kanal */
#define OBAND_CHANNEL_BANDWIDTH_KHZ     250U   /* maksimum kanal genisligi */
#define OBAND_TX_POWER_DBM               27    /* +27 dBm (CC1190 PA ile) */
#define OBAND_PRE_PA_TX_POWER_DBM        13    /* CC1312 pre-PA cikis */

/* ------------------------------------------------------------------ */
/* SmartRF Studio tarafindan uretilen komut yapilarini disa ac        */
/* ------------------------------------------------------------------ */
extern rfc_CMD_PROP_RADIO_DIV_SETUP_t  smartrf_oband_cmdPropRadioDivSetup;
extern rfc_CMD_FS_t                    smartrf_oband_cmdFs;
extern rfc_CMD_PROP_TX_t               smartrf_oband_cmdPropTx;
extern rfc_CMD_PROP_RX_t               smartrf_oband_cmdPropRx;

/**
 * \brief O bandi merkez frekansini doner (kHz). Tek kanal oldugu icin
 *        kanal indeksi parametresi yok.
 */
static inline uint32_t
smartrf_oband_get_freq_khz(void)
{
  return OBAND_CENTER_FREQ_KHZ;
}

#endif /* SMARTRF_SETTINGS_OBAND_H_ */