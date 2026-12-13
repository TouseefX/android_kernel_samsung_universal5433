/*
 * Helpers for the coherent DMA paths, arm64
 *
 * NOTE(arm64): arch/arm64/mm/dma-mapping.c is a much newer import
 * (3.19-era API) dropped into a 3.10 tree.  It calls three functions that did
 * not exist in 3.10 and that nothing in this tree defines:
 *
 *	dma_common_contiguous_remap()	arch/arm64/mm/dma-mapping.c:185,456
 *	dma_common_free_remap()		arch/arm64/mm/dma-mapping.c:481
 *	addr_in_gen_pool()		arch/arm64/mm/dma-mapping.c:79
 *
 * (dev_get_cma_area() is the fourth, but that one is the arch header's job --
 * see the note at the foot of include/linux/dma-contiguous.h.)
 *
 * Reimplemented here using only what 3.10 provides:
 *
 *  - addr_in_gen_pool(): 3.10 genalloc has no gen_pool_has_addr(), but
 *    gen_pool_virt_to_phys() returns the physical address of an allocated
 *    range's first chunk and (phys_addr_t)-1 when the range is not in the
 *    pool, which is the same membership test.
 *
 *  - the remap: 3.10 has no VM_DMA_COHERENT flag and no
 *    get_vm_area_caller()/__vmalloc_node_range() pair, so the mapping is built
 *    from get_vm_area() + map_vm_area(), with VM_MAP and a plain
 *    flush_tlb_kernel_range() to publish it.
 *
 * The final argument of dma_common_contiguous_remap() is the caller address,
 * used upstream only to label a vmalloc failure; accepted and ignored here.
 */

#include <linux/kernel.h>
#include <linux/export.h>
#include <linux/dma-contiguous.h>
#include <linux/genalloc.h>
#include <linux/mm.h>
#include <linux/vmalloc.h>
#include <linux/slab.h>

#include <asm/tlbflush.h>

bool addr_in_gen_pool(struct gen_pool *pool, unsigned long start, size_t size)
{
	return gen_pool_virt_to_phys(pool, start) != (phys_addr_t)-1;
}
EXPORT_SYMBOL(addr_in_gen_pool);

void *dma_common_contiguous_remap(struct page *page, size_t size,
			pgprot_t prot, void *caller)
{
	struct vm_struct *area;
	struct page **pages;
	int err;

	area = get_vm_area(size, VM_MAP);
	if (!area)
		return NULL;

	area->phys_addr = page_to_phys(page);

	pages = kmalloc(sizeof(*pages), GFP_KERNEL);
	if (!pages) {
		vunmap(area->addr);
		return NULL;
	}
	pages[0] = page;

	err = map_vm_area(area, prot, &pages);
	kfree(pages);
	if (err) {
		vunmap(area->addr);
		return NULL;
	}

	flush_tlb_kernel_range((unsigned long)area->addr,
			       (unsigned long)area->addr + size);

	return area->addr;
}
EXPORT_SYMBOL(dma_common_contiguous_remap);

void dma_common_free_remap(void *cpu_addr, size_t size, int flags)
{
	vunmap(cpu_addr);
}
EXPORT_SYMBOL(dma_common_free_remap);
