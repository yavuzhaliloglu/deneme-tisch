/*
 * project-conf.h
 *
 * Faz 2 - CC1312R + CC1190 @ 868 MHz L bandi (865-868 MHz)
 *
 * Mimari Doc B.2.2: Faz gecisi sadece bu dosyadaki makrolarla saglanir.
 * MAC kodu (tsch-duty-cycle, tsch-polite-access) Faz 1'deki ile birebir
 * ayni - hiç degismez.
 *
 * Faz 1 (Z1) ile farklar:
 *   - NETSTACK_CONF_RADIO       : cc2420_driver -> prop_mode_driver
 *   - TSCH hopping sequence     : 2.4 GHz kanallari -> L bandi 12 kanal
 *   - CC1190_CONF_ENABLED       : tanimsiz -> 1
 *   - Timeslot                  : 10 ms -> 15 ms (B.4.2.4)
 *
 * Branch: feature/phy-layer (Gokhan) + feature/simulation (Nasri)
 * Doc ref: B.2.2, B.3.1, B.4.2.2, B.4.2.4
 */

#ifndef PROJECT_CONF_H_
#define PROJECT_CONF_H_

/* ========================================================================
 * 1. ETSI Bant Secimi - bu dosyanin KALBI
 * ========================================================================
 * Bu tek satir tum kutuphaneye "L bandi calis" der.
 * etsi-band-select.h bunu okuyup dogru SmartRF tablosunu, dogru CC1190
 * gain modunu, dogru duty cycle limitini secer.
 */
#define ETSI_BAND                        ETSI_BAND_L  /* 1 = L bandi */

/* ========================================================================
 * 2. Radyo ve PHY (Faz 2: prop_mode / 868 MHz)
 * ======================================================================== */

#define NETSTACK_CONF_RADIO              prop_mode_driver
#define CC1190_CONF_ENABLED              1

/* ========================================================================
 * 3. CC1190 Pin Atamalari (custom board)
 * ========================================================================
 * [DOLDURULACAK] Bu IOID degerleri sirket custom board semasina gore
 * guncellenecek. Su an placeholder. Bkz. B.4.2.1 son satir.
 */
#define CC1190_PIN_PA_EN                 IOID_5
#define CC1190_PIN_LNA_EN                IOID_6
#define CC1190_PIN_HGM                   IOID_7

/* ========================================================================
 * 4. MAC Katmani: TSCH (B.5)
 * ======================================================================== */

#define MAC_CONF_WITH_TSCH               1
#define NETSTACK_CONF_MAC                tschmac_driver

/* ----- Kanal atlama (B.3.1) -----
 * L bandi 12 kanal, indeks 0..11.
 * Kanal 0 = 865.125 MHz, kanal 11 = 867.875 MHz, adim 250 kHz.
 * Bu liste etsi_band_get_freq_khz() ile birebir tutarli olmali. */
#define TSCH_CONF_DEFAULT_HOPPING_SEQUENCE  \
  (uint8_t[]){ 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11 }
#define TSCH_CONF_JOIN_HOPPING_SEQUENCE  \
  (uint8_t[]){ 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11 }

/* ----- Timeslot (B.4.2.4) -----
 * 868 MHz prop-mode 2-GFSK 50 kbps icin 15 ms timeslot.
 * 2.4 GHz'den daha uzun: dusuk symbol rate -> uzun preamble -> uzun paket.
 * [DOLDURULACAK] Kesin deger SmartRF Studio timing cikti ile validate
 * edilecek (Hafta 3, Gokhan). */
#define TSCH_CONF_DEFAULT_TIMESLOT_LENGTH   15000  /* us = 15 ms */

/* ----- Slot Guard'lari (B.4.2.4) -----
 * CC1190 Tx<->Rx switch overhead'i (~3 us) icin guard suresi yuksek tut. */
#define TSCH_CONF_RX_WAIT                   2200
#define TSCH_CONF_CCA_WAIT                  2000

/* ----- Slotframe -----
 * Faz 1'deki gibi minimal. Faz 2 testi de SC-1 (5 dugum) odakli (B.7.1). */
#define TSCH_SCHEDULE_CONF_DEFAULT_LENGTH   7

/* ========================================================================
 * 5. ETSI Duty Cycle ve Polite Access (Faz 1 ile ayni MAC modulleri)
 * ========================================================================
 * Bant L oldugu icin DC limit %1 olarak set edilir.
 * etsi-band-select.h zaten ETSI_DC_LIMIT_PERMIL=10 (=%1) tanimliyor;
 * bu sadece reaffirmation. */
#define ETSI_DC_OBSERVATION_US           ((uint32_t)3600 * 1000000UL)
#define ETSI_DC_SLICE_US                 ((uint32_t)60   * 1000000UL)

#define ETSI_PA_CCA_DURATION_US          160     /* min CCA dinleme */
#define ETSI_PA_TON_MAX_US               1000000 /* 1 s tek yayin sinir */
#define ETSI_PA_MAX_AFA_ATTEMPTS         4

/* ========================================================================
 * 6. Polite Access CCA Esigi (B.4.2.2)
 * ========================================================================
 * L bandi <100 mW: Rx duyarliliginin 15 dB ustu. */
#define ETSI_PA_CCA_THRESHOLD_DBM_OFFSET  15

/* ========================================================================
 * 7. Ag / RPL / 6LoWPAN
 * ======================================================================== */

#define UIP_CONF_BUFFER_SIZE             140
#define QUEUEBUF_CONF_NUM                8
#define RPL_CONF_LEAF_ONLY               0

/* ========================================================================
 * 8. Loglama
 * ========================================================================
 * Faz 2 donanimda seri port uzerinden okunur, daha fazla detay aciktir
 * (Z1 RAM kisitlamasi yok, CC1312R 80 KB RAM). */
#define LOG_CONF_LEVEL_RPL               LOG_LEVEL_INFO
#define LOG_CONF_LEVEL_TCPIP             LOG_LEVEL_INFO
#define LOG_CONF_LEVEL_IPV6              LOG_LEVEL_INFO
#define LOG_CONF_LEVEL_6LOWPAN           LOG_LEVEL_WARN
#define LOG_CONF_LEVEL_MAC               LOG_LEVEL_INFO
#define LOG_CONF_LEVEL_FRAMER            LOG_LEVEL_WARN
#define LOG_CONF_LEVEL_MAIN              LOG_LEVEL_INFO

#define ENERGEST_CONF_ON                 1

#endif /* PROJECT_CONF_H_ */