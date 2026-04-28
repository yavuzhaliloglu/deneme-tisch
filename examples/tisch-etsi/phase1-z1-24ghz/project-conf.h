#ifndef PROJECT_CONF_H_
#define PROJECT_CONF_H_

/* Faz 1: Z1 + CC2420 + 2.4 GHz */
#define NETSTACK_CONF_RADIO              cc2420_driver
#define CC2420_CONF_AUTOACK              1

/* TSCH MAC */
#define MAC_CONF_WITH_TSCH               1
#define NETSTACK_CONF_MAC                tschmac_driver

/* 2.4 GHz hopping (4 kanal) */
#define TSCH_CONF_DEFAULT_HOPPING_SEQUENCE  TSCH_HOPPING_SEQUENCE_4_4
#define TSCH_CONF_JOIN_HOPPING_SEQUENCE     TSCH_HOPPING_SEQUENCE_4_4
#define TSCH_CONF_DEFAULT_TIMESLOT_LENGTH   10000

/* Z1 RAM tasarrufu icin kucultuldu */
#define TSCH_SCHEDULE_CONF_DEFAULT_LENGTH   3
#define TSCH_SCHEDULE_CONF_MAX_LINKS        8
#define TSCH_QUEUE_CONF_NUM_PER_NEIGHBOR    4
#define TSCH_QUEUE_CONF_MAX_NEIGHBOR_QUEUES 4
#define TSCH_LOG_CONF_QUEUE_LEN             0
#define TSCH_LOG_CONF_LEVEL                 0

/* IP / queue buffer'lari kucult */
#define UIP_CONF_BUFFER_SIZE             120
#define QUEUEBUF_CONF_NUM                4
#define NBR_TABLE_CONF_MAX_NEIGHBORS     8
#define NETSTACK_MAX_ROUTE_ENTRIES       8
#define UIP_CONF_MAX_ROUTES              8

/* RPL Lite (zaten varsayilan ama emin olalim) */
#define RPL_CONF_LEAF_ONLY               0

/* Z1'de printf yer yiyor - log seviyelerini kis */
#define LOG_CONF_LEVEL_RPL               LOG_LEVEL_NONE
#define LOG_CONF_LEVEL_TCPIP             LOG_LEVEL_NONE
#define LOG_CONF_LEVEL_IPV6              LOG_LEVEL_NONE
#define LOG_CONF_LEVEL_6LOWPAN           LOG_LEVEL_NONE
#define LOG_CONF_LEVEL_MAC               LOG_LEVEL_NONE
#define LOG_CONF_LEVEL_FRAMER            LOG_LEVEL_NONE
#define LOG_CONF_LEVEL_MAIN              LOG_LEVEL_INFO

#define ENERGEST_CONF_ON                 1

/* ETSI parametreleri */
#define ETSI_DC_LIMIT_PERMIL             10
#define ETSI_PA_CCA_DURATION_US          160
#define ETSI_PA_TON_MAX_US               1000000
#define ETSI_PA_MAX_AFA_ATTEMPTS         4

#endif /* PROJECT_CONF_H_ */