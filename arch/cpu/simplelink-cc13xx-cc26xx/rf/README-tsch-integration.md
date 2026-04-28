# ====================================================================
# 1. README - Yavuz icin entegrasyon talimati
# ====================================================================

# TSCH ↔ CC1190 Entegrasyonu

**Doküman ref:** B.4.2.4
**Sahip:** Yavuz (`feature/mac-layer`)
**Yardımcı:** Gökhan (`feature/phy-layer`) — bu dosyayı yazdı

## Amaç

CC1190 range extender'ın PA/LNA pinleri TSCH slot operation'ın Tx ve Rx
fazlarına **senkron** olmalı. PHY katmanı bunun için 3 hook fonksiyonu
sunuyor:

```c
#include "rf/etsi-band-select.h"

void etsi_band_pre_tx(void);   // TSCH Tx fazindan ÖNCE
void etsi_band_pre_rx(void);   // TSCH Rx fazindan ÖNCE
void etsi_band_post_op(void);  // Slot bittiginde (idle)
```

Bu fonksiyonlar arka planda CC1190 GPIO'larını yönetir. PHY tarafı için
hiçbir şey yapmaya gerek yok — sadece doğru anda çağırılmalılar.

## Entegrasyon Noktaları

`os/net/mac/tsch/tsch-slot-operation.c` içinde:

### 1. Tx Slot Başlangıcı

```c
/* tsch_tx_slot() veya transmit_packet() basinda: */
#if CC1190_CONF_ENABLED
  etsi_band_pre_tx();
#endif
NETSTACK_RADIO.transmit(...);
```

### 2. Rx Slot Başlangıcı

```c
/* tsch_rx_slot() basinda, NETSTACK_RADIO.on() oncesi: */
#if CC1190_CONF_ENABLED
  etsi_band_pre_rx();
#endif
NETSTACK_RADIO.on();
```

### 3. Slot Sonu

```c
/* Slot bittiginde, radyo kapatildiginda: */
NETSTACK_RADIO.off();
#if CC1190_CONF_ENABLED
  etsi_band_post_op();
#endif
```

## Önemli Detaylar

**Timing:** CC1190'ın Tx↔Rx geçişi 1-3 µs alır (datasheet). Bu süre
TSCH guard period'una dahil edilmiş durumda — `project-conf.h`'da:
```c
#define TSCH_CONF_RX_WAIT  2200   // CC1190 switch overhead dahil
```

**Faz 1 (Z1) Etkisi:** `CC1190_CONF_ENABLED` Faz 1'de tanımsızdır (= 0
sayılır), `#if` blokları derlenmez. Yani aynı MAC kodu hem Z1 hem
CC1312R'de çalışır — değişiklik gerekmez.

**Test:** Entegrasyon doğru çalışıyorsa Cooja log'unda CC1190 ile ilgili
hiçbir şey görünmemeli (Z1'de no-op). Faz 2'de seri portta
"CC1190 init: PA=IOID5..." satırı görünmeli.

## Soru/Sorun?

Gökhan'a yaz veya `feature/phy-layer` branch'inde issue aç.