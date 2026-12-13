#include <linux/kernel.h>
#include <linux/mm.h>
#include <asm/pgtable.h>
unsigned long probe(void) { return VMALLOC_END; }
