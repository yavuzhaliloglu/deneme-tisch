/*
 * smartrf-settings-lband.h
 *
 * SmartRF Studio'dan ihrac edilen L bandi (865-868 MHz) konfigurasyonu
 * icin API basligi. Asil register tablosu .c dosyasinda.
 *
 * Konfigurasyon parametreleri (Doc B.4.2.2):
 *   Merkez frekansi : 865125 kHz (kanal 0)
 *   Kanal araligi  : 250 kHz
 *   Kanal sayisi   : 12
 *   Modulasyon     : 2-GFSK, 50 kbps
 *   Tx power       : +14 dBm (CC1190 bypass mode)
 *   CC1190 HGM     : 0 (low gain)
 *
 * Doc ref:  B.4.2.1, B.4.2.2
 * Branch:   feature/phy-layer
 * Sorumlu:  Gokhan
 */

#ifndef SMARTRF_SETTINGS_LBAND_H_
#define SMARTRF_SETTINGS_LBAND_H_

#include <ti/devices/DeviceFamily.h>
#include DeviceFamily_constructPath(driverlib/rf_mailbox.h)
#include DeviceFamily_constructPath(driverlib/rf_common_cmd.h)
#include DeviceFamily_constructPath(driverlib/rf_prop_cmd.h)

/* ------------------------------------------------------------------ */
/* L Bandi sabit parametreleri (kanal hesabi icin)                    */
/* ------------------------------------------------------------------ */
#define LBAND_CENTER_FREQ_KHZ_CH0   865125U   /* kanal 0 merkez kHz */
#define LBAND_CHANNEL_SPACING_KHZ      250U   /* kanallar arasi mesafe */
#define LBAND_NUM_CHANNELS              12U   /* toplam kanal sayisi */
#define LBAND_TX_POWER_DBM              14    /* +14 dBm */

/* ------------------------------------------------------------------ */
/* SmartRF Studio tarafindan uretilen komut yapilarini disa ac        */
/* ------------------------------------------------------------------ */
/* Bu yapilar smartrf-settings-lband.c icinde tanimli.
 * prop-mode.c bunlari kullanarak radyoyu konfigure eder. */

extern rfc_CMD_PROP_RADIO_DIV_SETUP_t  smartrf_lband_cmdPropRadioDivSetup;
extern rfc_CMD_FS_t                    smartrf_lband_cmdFs;
extern rfc_CMD_PROP_TX_t               smartrf_lband_cmdPropTx;
extern rfc_CMD_PROP_RX_t               smartrf_lband_cmdPropRx;

/**
 * \brief Verilen kanal indeksi (0..11) icin merkez frekansini doner (kHz).
 * \param ch  0 ile LBAND_NUM_CHANNELS-1 arasi
 * \return frekans kHz cinsinden, gecersiz kanal icin 0
 */
uint32_t smartrf_lband_get_freq_khz(uint8_t ch);

#endif /* SMARTRF_SETTINGS_LBAND_H_ */
