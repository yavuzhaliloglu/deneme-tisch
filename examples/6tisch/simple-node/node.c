/*
 * Copyright (c) 2015, SICS Swedish ICT.
 * (license header korunuyor)
 */

#include "contiki.h"
#include "sys/node-id.h"
#include "sys/log.h"
#include "sys/etimer.h"
#include "lib/random.h"
#include "net/ipv6/uip-ds6-route.h"
#include "net/ipv6/uip-sr.h"
#include "net/ipv6/simple-udp.h"
#include "net/mac/tsch/tsch.h"
#include "net/routing/routing.h"
#include "net/mac/tsch/tsch-duty-cycle.h"

#define DEBUG DEBUG_PRINT
#include "net/ipv6/uip-debug.h"

#include <string.h>

/*---------------------------------------------------------------------------*/
/* ETSI duty-cycle test: per-node UDP traffic generator                      */
/*---------------------------------------------------------------------------*/

#define UDP_CLIENT_PORT  8765
#define UDP_SERVER_PORT  5678

/* Per-node send interval (saniye). project-conf.h'tan override edilebilir. */
#ifndef NODE_2_SEND_INTERVAL_SEC
#define NODE_2_SEND_INTERVAL_SEC  1
#endif
#ifndef NODE_3_SEND_INTERVAL_SEC
#define NODE_3_SEND_INTERVAL_SEC  5
#endif
#ifndef NODE_4_SEND_INTERVAL_SEC
#define NODE_4_SEND_INTERVAL_SEC  10
#endif
#ifndef NODE_5_SEND_INTERVAL_SEC
#define NODE_5_SEND_INTERVAL_SEC  3
#endif
#ifndef NODE_DEFAULT_SEND_INTERVAL_SEC
#define NODE_DEFAULT_SEND_INTERVAL_SEC  10
#endif

static struct simple_udp_connection udp_conn;

static void
udp_rx_callback(struct simple_udp_connection *c,
                const uip_ipaddr_t *sender_addr,
                uint16_t sender_port,
                const uip_ipaddr_t *receiver_addr,
                uint16_t receiver_port,
                const uint8_t *data,
                uint16_t datalen)
{
  PRINTF("UDP rx %u bytes from ", datalen);
  PRINT6ADDR(sender_addr);
  PRINTF("\n");
}

static clock_time_t
get_send_interval(void)
{
  switch(node_id) {
    case 2: return NODE_2_SEND_INTERVAL_SEC * CLOCK_SECOND;
    case 3: return NODE_3_SEND_INTERVAL_SEC * CLOCK_SECOND;
    case 4: return NODE_4_SEND_INTERVAL_SEC * CLOCK_SECOND;
    case 5: return NODE_5_SEND_INTERVAL_SEC * CLOCK_SECOND;
    default: return NODE_DEFAULT_SEND_INTERVAL_SEC * CLOCK_SECOND;
  }
}

/*---------------------------------------------------------------------------*/
PROCESS(node_process, "RPL Node");
PROCESS(dc_monitor_process, "DC monitor");
PROCESS(udp_traffic_process, "ETSI UDP traffic");
AUTOSTART_PROCESSES(&node_process, &dc_monitor_process, &udp_traffic_process);
/*---------------------------------------------------------------------------*/
PROCESS_THREAD(udp_traffic_process, ev, data)
{
  static struct etimer periodic_timer;
  static unsigned int tx_count = 0;
  static char buf[64];
  static clock_time_t interval;
  uip_ipaddr_t dest_ipaddr;

  PROCESS_BEGIN();

  /* Coordinator: sadece dinler, send döngüsüne girmez. */
  if(node_id == 1) {
    simple_udp_register(&udp_conn, UDP_SERVER_PORT, NULL,
                        UDP_CLIENT_PORT, udp_rx_callback);
    PRINTF("UDP server listening on port %u\n", UDP_SERVER_PORT);
    PROCESS_EXIT();
  }

  /* Client: register + periyodik gönderim. */
  simple_udp_register(&udp_conn, UDP_CLIENT_PORT, NULL,
                      UDP_SERVER_PORT, udp_rx_callback);

  interval = get_send_interval();
  PRINTF("UDP client: send interval = %u sec\n",
         (unsigned)(interval / CLOCK_SECOND));

  /* Tüm node'ların aynı anda göndermesini önlemek için rastgele başlangıç. */
  etimer_set(&periodic_timer, random_rand() % interval);
  PROCESS_WAIT_EVENT_UNTIL(etimer_expired(&periodic_timer));

  while(1) {
    etimer_set(&periodic_timer, interval);
    PROCESS_WAIT_EVENT_UNTIL(etimer_expired(&periodic_timer));

    if(NETSTACK_ROUTING.node_is_reachable() &&
       NETSTACK_ROUTING.get_root_ipaddr(&dest_ipaddr)) {
      snprintf(buf, sizeof(buf), "n%u msg %u0123456789abcdefghijklmnoprstuvyz!?@'^+&()[]=_-", (unsigned)node_id, tx_count);
      simple_udp_sendto(&udp_conn, buf, strlen(buf), &dest_ipaddr);
      PRINTF("UDP tx #%u: \"%s\"\n", tx_count, buf);
      tx_count++;
    } else {
      PRINTF("Root not reachable, skipping\n");
    }
  }

  PROCESS_END();
}
/*---------------------------------------------------------------------------*/
PROCESS_THREAD(dc_monitor_process, ev, data) {
  static struct etimer et;
  PROCESS_BEGIN();
  etimer_set(&et, 5 * CLOCK_SECOND);
  while(1) {
    PROCESS_WAIT_EVENT_UNTIL(etimer_expired(&et));
    for(int i = 0; i < sizeof(TSCH_DEFAULT_HOPPING_SEQUENCE); i++) {
      uint8_t ch = TSCH_DEFAULT_HOPPING_SEQUENCE[i];
      uint16_t bp = tsch_dc_get_current_percent_x100(ch);
      #if DUTY_CYCLE_TEST_ENABLED
      tsch_dc_lifetime_stats_t st;
      tsch_dc_get_lifetime_stats(ch, &st);
      PRINTF("DC ch%u bp=%u tx=%lu cum=%lu us\n",
             ch, bp,
             (unsigned long)st.total_tx_count,
             (unsigned long)st.total_tx_us);
      #else
      PRINTF("DC ch%u bp=%u\n", ch, bp);
      #endif /* DUTY_CYCLE_TEST_ENABLED */
    }
    etimer_reset(&et);
  }
  PROCESS_END();
}
/*---------------------------------------------------------------------------*/
PROCESS_THREAD(node_process, ev, data)
{
  PROCESS_BEGIN();
#if CONTIKI_TARGET_COOJA || CONTIKI_TARGET_Z1
  if(node_id == 1) {
    NETSTACK_ROUTING.root_start();
  }
#endif
  NETSTACK_MAC.on();

#if WITH_PERIODIC_ROUTES_PRINT
  static struct etimer et;
  etimer_set(&et, CLOCK_SECOND * 60);
  while(1) {
    #if (UIP_MAX_ROUTES != 0)
      PRINTF("Routing entries: %u\n", uip_ds6_route_num_routes());
    #endif
    #if (UIP_SR_LINK_NUM != 0)
      PRINTF("Routing links: %u\n", uip_sr_num_nodes());
    #endif
    PROCESS_YIELD_UNTIL(etimer_expired(&et));
    etimer_reset(&et);
  }
#endif

  PROCESS_END();
}
/*---------------------------------------------------------------------------*/