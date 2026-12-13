/*
 * Copyright (c) 2013, The Linux Foundation. All rights reserved.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 and
 * only version 2 as published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */

#ifndef _ASM_DMA_CONTIGUOUS_H
#define _ASM_DMA_CONTIGUOUS_H

#ifdef __KERNEL__
#if defined(CONFIG_DMA_CMA) || defined(CONFIG_CMA)

#include <linux/types.h>
/*
 * NOTE(arm64): arm32 and x86 both pull in the generic CMA accessors here.
 * This copy (a Qualcomm import) did not, so dev_get_cma_area() and
 * dev_set_cma_area() never existed on arm64 and drivers/base/dma-contiguous.c
 * referenced them as undefined symbols.  arm64 needs no early_fixup, hence the
 * no-op below, but the accessors are required.
 */
#include <asm-generic/dma-contiguous.h>

#define dma_contiguous_early_fixup(base, size) do { } while (0)

#endif
#endif

#endif
