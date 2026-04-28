/*
# ====================================================================
# 2. node.c - O bandi
# ====================================================================
 * node.c - Faz 2 O bandi (CC1312R + CC1190 @ 869.525 MHz)
 *
 * O bandi ozelligi:
 *   - TEK kanal -> kanal atlamasi yok
 *   - +27 dBm cikis -> CC1190 PA + HGM=high
 *   - Duty cycle limit %10 (L bandindan 10x fazla)
 *
 * Kod L bandi node.c ile birebir AYNI - bant farki ETSI_BAND_O makrosu
 * ile project-conf.h'da seciliyor. Bu mimaride bilincli bir sadelik:
 * tek node.c iki bant icin kullanilabilir, ama bildiri/tekrarlanabilirlik
 * icin ayri klasor yapisi tercih edildi (B.6.5).
 *
 * Calisma: node_id == 1 -> ROOT, digerleri -> CLIENT.
 *
 * Branch:  feature/phy-layer + feature/simulation
 * Doc ref: B.6.5 (dizin yapisi), B.8.2 (derleme), B.3.2 (tek kanal)
 */

#include "contiki.h"
#include "net/netstack.h"
#include "net/ipv6/simple-udp.h"
#include "net/routing/routing.h"
#include "net/mac/tsch/tsch.h"
#include "sys/node-id.h"
#include "sys/log.h"
#include "lib/random.h"

#include "rf/etsi-band-select.h"

#include <string.h>

#define LOG_MODULE "App"
#define LOG_LEVEL  LOG_LEVEL_INFO

#define UDP_SERVER_PORT      5678
#define UDP_CLIENT_PORT      8765
#define CLIENT_SEND_INTERVAL (CLOCK_SECOND * 5)
#define ROOT_NODE_ID         1
#define STATS_INTERVAL       (CLOCK_SECOND * 30)

typedef struct {
  uint16_t src_id;
  uint16_t seq;
  uint32_t tx_freq_khz;
} app_pkt_t;

static uint16_t tx_total = 0;
static uint16_t rx_total = 0;
static uint16_t app_seq  = 0;
static struct simple_udp_connection udp_conn;

PROCESS(main_proc, "tisch-etsi-faz2");
AUTOSTART_PROCESSES(&main_proc);

/* ------------------------------------------------------------------ */
/* UDP receive callback                                                */
/* ------------------------------------------------------------------ */
static void
udp_rx_callback(struct simple_udp_connection *c,
                const uip_ipaddr_t *sender_addr, uint16_t sender_port,
                const uip_ipaddr_t *receiver_addr, uint16_t receiver_port,
                const uint8_t *data, uint16_t datalen)
{
  if(datalen >= sizeof(app_pkt_t)) {
    app_pkt_t pkt;
    memcpy(&pkt, data, sizeof(pkt));
    rx_total++;
    LOG_INFO("APP-RX src=%u seq=%u freq_khz=%lu\n",
             pkt.src_id, pkt.seq, (unsigned long)pkt.tx_freq_khz);
  }
}

/* ------------------------------------------------------------------ */
/* Ana process                                                         */
/* ------------------------------------------------------------------ */
PROCESS_THREAD(main_proc, ev, data)
{
  static struct etimer periodic, stats_t;
  static uip_ipaddr_t root_addr;

  PROCESS_BEGIN();

  /* PHY katmanini baslat */
  etsi_band_init();

  LOG_INFO("Faz 2 baslatiliyor: ETSI bant=%s, kanal_0_freq=%lu kHz\n",
           etsi_band_get_name(),
           (unsigned long)etsi_band_get_freq_khz(0));

  /* O bandi sanity check: tek kanal olmali */
  if(etsi_band_get_freq_khz(1) != 0) {
    LOG_WARN("UYARI: O bandinda kanal 1 frekansi 0 dondurmeli!\n");
  }

  NETSTACK_MAC.on();

  if(node_id == ROOT_NODE_ID) {
    LOG_INFO("ROOT id=%u\n", node_id);
    tsch_set_coordinator(1);
    NETSTACK_ROUTING.root_start();
    simple_udp_register(&udp_conn, UDP_SERVER_PORT, NULL,
                        UDP_CLIENT_PORT, udp_rx_callback);
  } else {
    LOG_INFO("CLIENT id=%u\n", node_id);
    simple_udp_register(&udp_conn, UDP_CLIENT_PORT, NULL,
                        UDP_SERVER_PORT, udp_rx_callback);
  }

  etimer_set(&stats_t,  STATS_INTERVAL);
  etimer_set(&periodic,
             CLIENT_SEND_INTERVAL + (random_rand() % CLOCK_SECOND));

  while(1) {
    PROCESS_WAIT_EVENT();

    if(etimer_expired(&stats_t)) {
      LOG_INFO("STATS bant=%s tx=%u rx=%u\n",
               etsi_band_get_name(), tx_total, rx_total);
      etimer_reset(&stats_t);
    }

    if(etimer_expired(&periodic)) {
      etimer_reset(&periodic);
      if(node_id != ROOT_NODE_ID
         && NETSTACK_ROUTING.node_is_reachable()
         && NETSTACK_ROUTING.get_root_ipaddr(&root_addr)) {
        app_pkt_t pkt;
        pkt.src_id      = node_id;
        pkt.seq         = ++app_seq;
        pkt.tx_freq_khz = etsi_band_get_freq_khz(0);  /* tek kanal */

        simple_udp_sendto(&udp_conn, &pkt, sizeof(pkt), &root_addr);
        tx_total++;
        LOG_INFO("APP-TX seq=%u freq_khz=%lu\n",
                 pkt.seq, (unsigned long)pkt.tx_freq_khz);
      }
    }
  }

  PROCESS_END();
}