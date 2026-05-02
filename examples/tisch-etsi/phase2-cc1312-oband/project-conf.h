/*
 * project-conf.h
 *
 * Faz 2 - CC1312R + CC1190 @ 869.525 MHz O bandi (TEK KANAL)
 *
 * Mimari Doc B.2.2: Faz gecisi sadece bu dosyadaki makrolarla saglanir.
 * MAC kodu (tsch-duty-cycle, tsch-polite-access) Faz 1'deki ile birebir
 * ayni - hic degismez.
 *
 * O bandinin OZELLIGI:
 *   - 250 kHz toplam bant -> tek kanal -> kanal atlamasi YOK
 *   - +27 dBm cikis (CC1190 PA + HGM=high)
 *   - Duty cycle limit %10 (L bandindaki %1'den 10 kat fazla)
 *   - Polite access CCA esigi: Rx_sens + 11 dB (L bandindan 4 dB dusuk)
 *
 * GUVENLIK: 500 mW e.r.p. acik ortamda yayinlanamaz!
 * Test sirasinda shielded oda VEYA 20 dB attenuator zorunlu (Doc B.7.2).
 *
 * L bandi project-conf.h ile farklar (sadece 5 satir):
 *   - ETSI_BAND                       : ETSI_BAND_L  -> ETSI_BAND_O
 *   - TSCH_..._HOPPING_SEQUENCE       : 12 kanal     -> 1 kanal {0}
 *   - ETSI_PA_CCA_THRESHOLD_DBM_OFFSET: 15 dB        -> 11 dB
 *
 * Branch: feature/phy-layer + feature/simulation
 * Doc ref: B.2.2, B.3.2, B.4.2.2, B.4.2.4
 */

#ifndef PROJECT_CONF_H_
#define PROJECT_CONF_H_

/* ========================================================================
 * 1. ETSI Bant Secimi - O bandi
 * ========================================================================
 * Bu tek satir tum kutuphaneye "O bandi calis" der:
 *   - smartrf-settings-oband.c yuklenir
 *   - CC1190 HGM=high (high gain mode)
 *   - Duty cycle limit %10
 *   - Tek kanal yapi
 */
#define ETSI_BAND                        ETSI_BAND_O  /* 2 = O bandi */

/* ========================================================================
 * 2. Radyo ve PHY (L bandi ile ayni)
 * ======================================================================== */

#define NETSTACK_CONF_RADIO              prop_mode_driver
#define CC1190_CONF_ENABLED              1

/* ========================================================================
 * 3. CC1190 Pin Atamalari (L bandi ile ayni - ayni board)
 * ========================================================================
 * [DOLDURULACAK] Custom board semasina gore guncellenecek. */
#define CC1190_PIN_PA_EN                 IOID_5
#define CC1190_PIN_LNA_EN                IOID_6
#define CC1190_PIN_HGM                   IOID_7

/* ========================================================================
 * 4. MAC Katmani: TSCH (B.5)
 * ======================================================================== */

#define MAC_CONF_WITH_TSCH               1
#define NETSTACK_CONF_MAC                tschmac_driver

/* ----- Kanal atlama (B.3.2) -----
 * O bandi TEK kanalli. Kanal 0 = 869.525 MHz.
 * TSCH her timeslot'ta ayni frekansta yayin yapar (kanal atlamasi yok).
 * Bu mimaride bilincli bir tasarim karari (B.3.2 son cumle):
 * "bu sinir bildiri metninde onemli bir karsilastirma noktasi". */
#define TSCH_CONF_DEFAULT_HOPPING_SEQUENCE  (uint8_t[]){ 0 }
#define TSCH_CONF_JOIN_HOPPING_SEQUENCE     (uint8_t[]){ 0 }

/* ----- Timeslot (B.4.2.4) - L bandi ile ayni ----- */
#define TSCH_CONF_DEFAULT_TIMESLOT_LENGTH   15000  /* us = 15 ms */
#define TSCH_CONF_RX_WAIT                   2200
#define TSCH_CONF_CCA_WAIT                  2000

/* ----- Slotframe ----- */
#define TSCH_SCHEDULE_CONF_DEFAULT_LENGTH   7

/* ========================================================================
 * 5. ETSI Duty Cycle (O bandi: %10)
 * ========================================================================
 * etsi-band-select.h zaten ETSI_DC_LIMIT_PERMIL=100 (=%10) tanimliyor.
 * Asagidakiler MAC modullerine pencere parametresi saglar. */
#define ETSI_DC_OBSERVATION_US           ((uint32_t)3600 * 1000000UL)
#define ETSI_DC_SLICE_US                 ((uint32_t)60   * 1000000UL)

#define ETSI_PA_CCA_DURATION_US          160     /* min CCA dinleme */
#define ETSI_PA_TON_MAX_US               1000000 /* 1 s tek yayin sinir */
#define ETSI_PA_MAX_AFA_ATTEMPTS         4

/* ========================================================================
 * 6. Polite Access CCA Esigi (B.4.2.2)
 * ========================================================================
 * O bandi >=100 mW: Rx duyarliliginin 11 dB ustu (L bandindan 4 dB dusuk).
 * Standart bu farki yuksek-guc bantlarda komsulara karsi daha hassas
 * olmak icin koymus. */
#define ETSI_PA_CCA_THRESHOLD_DBM_OFFSET  11

/* ========================================================================
 * 7. Ag / RPL / 6LoWPAN (L bandi ile ayni)
 * ======================================================================== */

#define UIP_CONF_BUFFER_SIZE             140
#define QUEUEBUF_CONF_NUM                8
#define RPL_CONF_LEAF_ONLY               0

/* ========================================================================
 * 8. Loglama (L bandi ile ayni)
 * ======================================================================== */

#define LOG_CONF_LEVEL_RPL               LOG_LEVEL_INFO
#define LOG_CONF_LEVEL_TCPIP             LOG_LEVEL_INFO
#define LOG_CONF_LEVEL_IPV6              LOG_LEVEL_INFO
#define LOG_CONF_LEVEL_6LOWPAN           LOG_LEVEL_WARN
#define LOG_CONF_LEVEL_MAC               LOG_LEVEL_INFO
#define LOG_CONF_LEVEL_FRAMER            LOG_LEVEL_WARN
#define LOG_CONF_LEVEL_MAIN              LOG_LEVEL_INFO

#define ENERGEST_CONF_ON                 1

#endif /* PROJECT_CONF_H_ */