# arch/arm/plat-samsung/Makefile
#
# Copyright 2009 Simtec Electronics
#
# Licensed under GPLv2

obj-y				:=
obj-m				:=
obj-n				:= dummy.o
obj-				:=

# Objects we always build independent of SoC choice

obj-y				+= init.o cpu.o

# NOTE(arm64): samsung_dmadev_get_ops() is referenced from
# include/linux/dma/dma-pl330.h via samsung_dma_get_ops(), used by
# spi-s3c64xx and by sound/soc/samsung/dma.c.  It is defined in
# arch/arm/plat-samsung/dma-ops.c, which had never been ported here, so
# vmlinux failed to link with 'undefined reference to
# samsung_dmadev_get_ops'.  mach/dma.h is byte-identical between the two
# arches, so the file is a straight copy.
obj-$(CONFIG_SAMSUNG_DMADEV)   += dma-ops.o
