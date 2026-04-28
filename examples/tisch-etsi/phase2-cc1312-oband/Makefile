# ====================================================================
# 1. Makefile - O bandi
# ====================================================================
## Makefile - Faz 2 / phase2-cc1312-oband
##
## Kullanim (B.8.2):
##   $ cd examples/tisch-etsi/phase2-cc1312-oband
##   $ make TARGET=simplelink BOARD=launchpad/cc1352p1-prop
##   $ # veya custom board:
##   $ make TARGET=simplelink BOARD=custom-cc1312-cc1190
##
## GUVENLIK: O bandi 500 mW e.r.p. acik ortamda yayinlanamaz!
## Test sirasinda shielded oda VEYA 20 dB attenuator zorunlu (B.7.2).

CONTIKI_PROJECT = node
all: $(CONTIKI_PROJECT)

# ---- Hedef ve board ----
TARGET ?= simplelink
BOARD  ?= launchpad/cc1352p1-prop

# ---- Bizim eklenen kaynak dosyalar ----
PROJECTDIRS += $(CONTIKI)/arch/cpu/simplelink-cc13xx-cc26xx/dev
PROJECTDIRS += $(CONTIKI)/arch/cpu/simplelink-cc13xx-cc26xx/rf
PROJECTDIRS += $(CONTIKI)/arch/cpu/simplelink-cc13xx-cc26xx/rf/rf-settings

PROJECT_SOURCEFILES += cc1190.c
PROJECT_SOURCEFILES += etsi-band-select.c
PROJECT_SOURCEFILES += smartrf-settings-oband.c

# ---- Contiki-NG ag yigini ----
MAKE_MAC     = MAKE_MAC_TSCH
MAKE_ROUTING = MAKE_ROUTING_RPL_LITE
MAKE_NET     = MAKE_NET_IPV6

# ---- Contiki-NG kok dizini ----
CONTIKI = ../../..

include $(CONTIKI)/Makefile.include