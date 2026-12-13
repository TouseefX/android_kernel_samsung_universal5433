/* arch/arm/plat-samsung/include/plat/dma-ops.h
 *
 * Copyright (c) 2011 Samsung Electronics Co., Ltd.
 *		http://www.samsung.com
 *
 * Samsung DMA support
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 */

#ifndef __SAMSUNG_DMA_OPS_H_
#define __SAMSUNG_DMA_OPS_H_ __FILE__

#include <linux/dmaengine.h>
#include <mach/dma.h>

struct samsung_dma_req {
	enum dma_transaction_type cap;
	struct s3c2410_dma_client *client;
};

struct samsung_dma_prep {
	enum dma_transaction_type cap;
	enum dma_transfer_direction direction;
	dma_addr_t buf;
	unsigned long period;
	unsigned long len;
	void (*fp)(void *data);
	void *fp_param;
	unsigned int infiniteloop;
};

struct samsung_dma_config {
	enum dma_transfer_direction direction;
	enum dma_slave_buswidth width;
	u32 maxburst;
	dma_addr_t fifo;
};

/*
 * NOTE(arm64): every channel handle here is a struct dma_chan * that callers
 * pass straight back into these hooks (see samsung_dmadev_* in
 * arch/arm64/plat-samsung/dma-ops.c, which round-trips it through
 * (struct dma_chan *)ch).  On arm32 an unsigned was wide enough; on arm64 it
 * truncates the pointer to 32 bits, which faults on the very first DMA
 * operation.  void * keeps the handle intact and matches what the callers
 * already store (spi-s3c64xx.c even tests it against NULL).
 * The arm32 tree is untouched; this header exists only under arch/arm64.
 */
struct samsung_dma_ops {
	void *(*request)(enum dma_ch ch, struct samsung_dma_req *param,
				struct device *dev, char *ch_name);
	int (*release)(void *ch, void *param);
	int (*config)(void *ch, struct samsung_dma_config *param);
	int (*prepare)(void *ch, struct samsung_dma_prep *param);
	int (*trigger)(void *ch);
	int (*started)(void *ch);
	int (*getposition)(void *ch, dma_addr_t *src, dma_addr_t *dst);
	int (*flush)(void *ch);
	int (*stop)(void *ch);
};

extern void *samsung_dmadev_get_ops(void);
extern void *s3c_dma_get_ops(void);

static inline void *__samsung_dma_get_ops(void)
{
	if (samsung_dma_is_dmadev())
		return samsung_dmadev_get_ops();
	else
		return s3c_dma_get_ops();
}

/*
 * samsung_dma_get_ops
 * get the set of samsung dma operations
 */
#define samsung_dma_get_ops() __samsung_dma_get_ops()

#endif /* __SAMSUNG_DMA_OPS_H_ */
