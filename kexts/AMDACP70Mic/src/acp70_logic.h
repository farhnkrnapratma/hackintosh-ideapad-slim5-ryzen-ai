/* SPDX-FileCopyrightText: 2026 Game-5040 */
/* SPDX-FileCopyrightText: 2026 Farhan Kurnia Pratama */
/* SPDX-License-Identifier: MIT */
/*
 * Pure logic shared by the kext and the host tests: no IOKit, no hardware.
 * The ring-copy scheme follows ACPCapture.cpp from Game-5040/acp6x-pdm-macos
 * (MIT); the page-table layout follows Linux acp-platform.c for ACP 7.x.
 */

#ifndef ACP70_LOGIC_H
#define ACP70_LOGIC_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Where page-table entry `page` for the DMIC ring lives, as an offset into
 * BAR0. Each entry is 8 bytes: low 32 bits of the physical address, then the
 * high bits with bit 31 set (acp-platform.c:174-185).
 */
static inline uint32_t acp70_pte_reg(uint32_t scratch_base, uint32_t slot, uint32_t page)
{
	return scratch_base + slot + page * 8u;
}

static inline uint32_t acp70_pte_lo(uint64_t pa)
{
	return (uint32_t)(pa & 0xFFFFFFFFu);
}

static inline uint32_t acp70_pte_hi(uint64_t pa)
{
	return (uint32_t)(pa >> 32) | 0x80000000u;
}

/*
 * One step of the polling copy: the hardware reports an absolute byte count
 * (LINEARPOSITIONCNTR). Given the last and current counts, return how many
 * new bytes to take. More than one ring's worth means we fell behind; keep
 * only the newest ring.
 */
static inline uint32_t acp70_new_bytes(uint64_t last, uint64_t now, uint32_t ring_bytes)
{
	uint64_t delta = now - last;

	if (now < last)
		return 0; /* counter reset (DMA restarted) */
	if (delta > ring_bytes)
		delta = ring_bytes;
	return (uint32_t)delta;
}

/*
 * Copy `len` bytes that the DMA wrote starting at absolute position `from`
 * (in a ring of ring_bytes) into a capture ring of cap_bytes at absolute
 * position `to`, handling wrap-around on both sides. Returns bytes copied.
 */
static inline uint32_t acp70_ring_copy(const uint8_t *src, uint32_t ring_bytes,
				       uint8_t *dst, uint32_t cap_bytes,
				       uint64_t from, uint64_t to, uint32_t len)
{
	uint32_t done = 0;

	while (len) {
		uint32_t so = (uint32_t)(from % ring_bytes);
		uint32_t dof = (uint32_t)(to % cap_bytes);
		uint32_t n = len, i;

		if (n > ring_bytes - so)
			n = ring_bytes - so;
		if (n > cap_bytes - dof)
			n = cap_bytes - dof;
		for (i = 0; i < n; i++)
			dst[dof + i] = src[so + i];
		from += n;
		to += n;
		len -= n;
		done += n;
	}
	return done;
}

#ifdef __cplusplus
}
#endif

#endif /* ACP70_LOGIC_H */
