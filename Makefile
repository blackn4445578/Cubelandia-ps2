EE_BIN = CUBE.ELF
EE_OBJS = main.o audsrv_irx.o

GSKIT ?= $(PS2DEV)/gsKit
EE_INCS += -I$(GSKIT)/include
EE_LDFLAGS += -L$(GSKIT)/lib
EE_LIBS = -lgskit -ldmakit -lpadx -lmtap -laudsrv -lpatches -lm

# O codigo usa funcoes matematicas e sintaxe C99.
EE_CFLAGS += -std=gnu99 -O2

.PHONY: all iso clean check-assets
all: check-assets $(EE_BIN)

main.o: main.c $(wildcard */*.c */*.h)

audsrv_irx.c:
	@test -f "$(PS2SDK)/iop/irx/audsrv.irx" || (echo "ERRO: audsrv.irx nao encontrado no PS2SDK"; exit 1)
	$(PS2SDK)/bin/bin2c $(PS2SDK)/iop/irx/audsrv.irx audsrv_irx.c audsrv_irx

check-assets:
	@test -f imagens/CAPA.RAW || (echo "ERRO: falta imagens/CAPA.RAW"; exit 1)
	@test -f mods/MODS.TXT || (echo "ERRO: falta mods/MODS.TXT"; exit 1)
	@test -n "$$(ls musica/MUS*.RAW 2>/dev/null)" || (echo "ERRO: faltam musicas"; exit 1)
	@test -n "$$(ls sons/SOM*.RAW 2>/dev/null)" || (echo "ERRO: faltam efeitos sonoros"; exit 1)

iso: $(EE_BIN)
	rm -rf iso
	mkdir -p iso/MUSICA iso/SONS iso/MODS iso/IMAGENS
	cp $(EE_BIN) iso/SLUS_999.99
	cp imagens/CAPA.RAW iso/IMAGENS/CAPA.RAW
	cp musica/MUS*.RAW iso/MUSICA/
	cp sons/SOM*.RAW iso/SONS/
	cp mods/MODS.TXT iso/MODS/MODS.TXT
	printf 'BOOT2 = cdrom0:\\SLUS_999.99;1\r\nVER = 1.00\r\nVMODE = NTSC\r\n' > iso/SYSTEM.CNF
	xorriso -as mkisofs -iso-level 2 -V CUBELANDIA -o CUBELANDIA.iso iso

clean:
	rm -rf $(EE_OBJS) $(EE_BIN) CUBELANDIA.iso iso audsrv_irx.c

include $(PS2SDK)/samples/Makefile.pref
include $(PS2SDK)/samples/Makefile.eeglobal
