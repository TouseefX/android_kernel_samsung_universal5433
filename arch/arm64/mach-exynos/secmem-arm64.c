/*
 * EXYNOS secure-memory support (arm64)
 *
 * NOTE(arm64): arch/arm/mach-exynos/secmem.c is a 418-line port of the
 * secure-memory allocator, and it is not built for arm64.  Of everything it
 * defines, the only symbol the arm64 link is short of is
 * drm_gsc_enable_locked(), which s5p_mfc.c calls in four places to bracket
 * protected-playback sessions.
 *
 * On this SoC that function is already a no-op in the arm32 source: the whole
 * of its body sits under
 *
 *	#if !defined(CONFIG_SOC_EXYNOS5433)
 *
 * and exynos5433-gts210ltexx_defconfig sets CONFIG_SOC_EXYNOS5433=y, so the
 * arm32 build returns 0 without touching hardware either.  Reimplementing it
 * as a return 0 here is therefore behaviour-identical, and avoids dragging in
 * the secure-memory allocator -- which needs the free-area accounting, the
 * DRM key handshake and the memblock reservations that this port does not yet
 * have (and whose absence would make the allocator misbehave rather than
 * fail cleanly).
 *
 * If/when the secure-memory allocator is ported, this should be replaced by
 * the real function rather than kept alongside it.
 */

#include <linux/kernel.h>
#include <linux/export.h>
#include <linux/types.h>
#include <mach/secmem.h>

int drm_gsc_enable_locked(bool enable)
{
	pr_debug("%s: %d (no-op on exynos5433)\n", __func__, enable);
	return 0;
}
EXPORT_SYMBOL(drm_gsc_enable_locked);
