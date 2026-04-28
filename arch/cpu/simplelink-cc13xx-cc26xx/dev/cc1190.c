/*
 * cc1190.c
 *
 * CC1190 Range Extender GPIO kontrol surucusu - implementasyon
 *
 * Doc ref:  B.4.2.3 (CC1190 GPIO Kontrol Surucusu)
 * Branch:   feature/phy-layer
 * Sorumlu:  Gokhan
 *
 * Calisma mantigi:
 *   IDLE -> PA=0, LNA=0, dusuk guc
 *   TX   -> PA=1, LNA=0, HGM = bant secimi
 *   RX   -> PA=0, LNA=1, HGM = bant secimi
 *
 * GUVENLIK: Her gecis once "her ikisini sifirla" sonra yenisini set et
 * adimlarini takip eder. Boylece PA ve LNA hicbir t-anda birlikte 1 olmaz.
 */

#include "dev/cc1190.h"

#if CC1190_ENABLED

/* TI driverlib - GPIO ve IOC API'leri.
 * Bu basliklar Contiki-NG simplelink CPU paketinde mevcut. */
#include <ti/devices/DeviceFamily.h>
#include DeviceFamily_constructPath(driverlib/gpio.h)
#include DeviceFamily_constructPath(driverlib/ioc.h)

#include "sys/log.h"
#define LOG_MODULE "CC1190"
#define LOG_LEVEL  LOG_LEVEL_INFO

/* ================================================================== */
/* 1. PIN TANIMLARI                                                    */
/* ================================================================== */
/* [DOLDURULACAK] Bu IOID degerleri custom board semasina gore
 * guncellenecek. Su an placeholder olarak makul GPIO'lar secildi:
 *   - IOID_5, IOID_6, IOID_7 LaunchPad'de bos olan pinler
 *   - Sirket board'unda PCB layout'una gore farkli olabilir
 * Bkz. Mimari Doc B.4.2.1, son satir: "<board> pin atamalari"
 */
#ifndef CC1190_PIN_PA_EN
#define CC1190_PIN_PA_EN    IOID_5    /* Power Amplifier enable */
#endif

#ifndef CC1190_PIN_LNA_EN
#define CC1190_PIN_LNA_EN   IOID_6    /* Low Noise Amplifier enable */
#endif

#ifndef CC1190_PIN_HGM
#define CC1190_PIN_HGM      IOID_7    /* High Gain Mode select */
#endif

/* ================================================================== */
/* 2. ICDURUM                                                         */
/* ================================================================== */
static cc1190_state_t current_state = CC1190_STATE_IDLE;
static bool initialized = false;

/* ================================================================== */
/* 3. YARDIMCI FONKSIYONLAR (static = sadece bu dosyaya ozel)         */
/* ================================================================== */

/* Bir pini OUTPUT olarak konfigure et */
static void
pin_setup_output(uint32_t pin)
{
  IOCPinTypeGpioOutput(pin);
  GPIO_clearDio(pin);  /* baslangicta LOW */
}

/* Pini set et: 1 -> HIGH, 0 -> LOW */
static void
pin_write(uint32_t pin, bool value)
{
  if(value) {
    GPIO_setDio(pin);
  } else {
    GPIO_clearDio(pin);
  }
}

/* Hem PA_EN hem LNA_EN'i sifirla. Gecis oncesi guvenlik adimi. */
static void
amplifiers_off(void)
{
  GPIO_clearDio(CC1190_PIN_PA_EN);
  GPIO_clearDio(CC1190_PIN_LNA_EN);
}

/* ================================================================== */
/* 4. PUBLIC API                                                       */
/* ================================================================== */

void
cc1190_init(void)
{
  if(initialized) {
    return;  /* tekrar tekrar init cagrilirsa zarar yok */
  }

  pin_setup_output(CC1190_PIN_PA_EN);
  pin_setup_output(CC1190_PIN_LNA_EN);
  pin_setup_output(CC1190_PIN_HGM);

  amplifiers_off();
  GPIO_clearDio(CC1190_PIN_HGM);

  current_state = CC1190_STATE_IDLE;
  initialized = true;

  LOG_INFO("CC1190 init: PA=IOID%u LNA=IOID%u HGM=IOID%u\n",
           (unsigned)CC1190_PIN_PA_EN,
           (unsigned)CC1190_PIN_LNA_EN,
           (unsigned)CC1190_PIN_HGM);
}

void
cc1190_tx_enable(bool high_gain)
{
  if(!initialized) {
    cc1190_init();
  }

  /* GUVENLIK: once her ikisini de kapat, sonra PA'yi ac */
  amplifiers_off();
  pin_write(CC1190_PIN_HGM, high_gain);
  GPIO_setDio(CC1190_PIN_PA_EN);

  current_state = CC1190_STATE_TX;
}

void
cc1190_rx_enable(bool high_gain)
{
  if(!initialized) {
    cc1190_init();
  }

  /* GUVENLIK: once her ikisini de kapat, sonra LNA'yi ac */
  amplifiers_off();
  pin_write(CC1190_PIN_HGM, high_gain);
  GPIO_setDio(CC1190_PIN_LNA_EN);

  current_state = CC1190_STATE_RX;
}

void
cc1190_idle(void)
{
  if(!initialized) {
    cc1190_init();
    return;  /* init zaten idle yapar */
  }

  amplifiers_off();
  /* HGM'i bilerek dokunmuyoruz - gain modu son ayarlanan kalsin */

  current_state = CC1190_STATE_IDLE;
}

cc1190_state_t
cc1190_get_state(void)
{
  return current_state;
}

#else /* !CC1190_ENABLED  -- Faz 1 / Z1 derlemesi icin no-op */

void cc1190_init(void)              { /* no-op */ }
void cc1190_tx_enable(bool hg)      { (void)hg; }
void cc1190_rx_enable(bool hg)      { (void)hg; }
void cc1190_idle(void)              { /* no-op */ }
cc1190_state_t cc1190_get_state(void) { return CC1190_STATE_IDLE; }

#endif /* CC1190_ENABLED */