/*
 *  dma.h --
 *
 *  This program is free software; you can redistribute  it and/or modify it
 *  under  the terms of  the GNU General  Public License as published by the
 *  Free Software Foundation;  either version 2 of the  License, or (at your
 *  option) any later version.
 *
 *  ALSA PCM interface for the Samsung SoC
 */

#ifndef _S3C_AUDIO_H
#define _S3C_AUDIO_H

struct s3c_dma_params {
	struct s3c2410_dma_client *client;	/* stream identifier */
	int channel;				/* Channel ID */
	dma_addr_t dma_addr;
	int dma_size;			/* Size of the DMA transfer */
	/*
	 * NOTE(arm64): holds the void * handle returned by the DMA ops table
	 * (samsung_dmadev_request).  An unsigned truncates it to 32 bits on
	 * arm64, so the first prepare()/config() call on this channel would
	 * dereference a bogus pointer.
	 */
	void *ch;
	struct samsung_dma_ops *ops;
	char *ch_name;
};

int asoc_dma_platform_register(struct device *dev);
void asoc_dma_platform_unregister(struct device *dev);

#endif
