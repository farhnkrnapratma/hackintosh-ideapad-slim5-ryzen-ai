// SPDX-FileCopyrightText: 2026 Farhan Kurnia Pratama
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// Memory map surgery shared by the UEFI driver and the host tests.
//
// The Lenovo 83HX firmware reports one 2 GiB MMIO descriptor
// (0x80000000-0xFFFFFFFF) with the RUNTIME attribute. OpenCore's
// DevirtualiseMmio has to strip RUNTIME from it, otherwise boot.efi asks for a
// ~2.7 GiB kernel area that doesn't fit below 4 GiB. But the firmware's own
// variable services read the SPI flash at the top of that window at runtime
// (macOS panicked on 0xFFD0C04C). keep_runtime_window() splits the descriptor
// so that only [base, end) gets RUNTIME back.

#ifndef FLASH_RUNTIME_MAP_SPLIT_H
#define FLASH_RUNTIME_MAP_SPLIT_H

#include <stdint.h>
#include <stddef.h>

#define EFI_MEMORY_RUNTIME 0x8000000000000000ULL
#define EFI_MEMORY_MAPPED_IO 11
#define EFI_PAGE_SIZE 4096ULL

typedef struct {
	uint32_t type;
	uint32_t pad;
	uint64_t phys;
	uint64_t virt;
	uint64_t pages;
	uint64_t attr;
} efi_memory_descriptor;

/*
 * map/size/desc_size/cap describe a memory map buffer as returned by
 * GetMemoryMap(). Returns:
 *   0                 nothing to do (no matching non-runtime MMIO descriptor)
 *   1                 descriptor split, *size updated
 *  -1                 buffer too small; *needed is the size required
 */
static inline int keep_runtime_window(uint8_t *map, uint64_t *size, uint64_t desc_size,
				      uint64_t cap, uint64_t base, uint64_t end,
				      uint64_t *needed)
{
	uint64_t count = *size / desc_size, i, j;

	for (i = 0; i < count; i++) {
		efi_memory_descriptor *d = (efi_memory_descriptor *)(map + i * desc_size);
		uint64_t start = d->phys, stop = d->phys + d->pages * EFI_PAGE_SIZE;
		uint64_t extra, n_after;
		efi_memory_descriptor lo, mid, hi;

		if (d->type != EFI_MEMORY_MAPPED_IO || (d->attr & EFI_MEMORY_RUNTIME))
			continue;
		if (start > base || stop < end)
			continue;

		lo = mid = hi = *d;
		lo.pages = (base - start) / EFI_PAGE_SIZE;
		mid.phys = base;
		mid.pages = (end - base) / EFI_PAGE_SIZE;
		mid.attr |= EFI_MEMORY_RUNTIME;
		hi.phys = end;
		hi.pages = (stop - end) / EFI_PAGE_SIZE;

		/* One descriptor becomes up to three. */
		extra = (lo.pages ? 1 : 0) + (hi.pages ? 1 : 0);
		if (*size + extra * desc_size > cap) {
			*needed = *size + extra * desc_size;
			return -1;
		}

		/* Shift everything after i to make room. */
		n_after = count - i - 1;
		for (j = n_after; j > 0; j--) {
			uint8_t *src = map + (i + j) * desc_size;
			uint8_t *dst = src + extra * desc_size;
			uint64_t k;
			for (k = 0; k < desc_size; k++)
				dst[k] = src[k];
		}

		j = i;
		if (lo.pages)
			*(efi_memory_descriptor *)(map + j++ * desc_size) = lo;
		*(efi_memory_descriptor *)(map + j++ * desc_size) = mid;
		if (hi.pages)
			*(efi_memory_descriptor *)(map + j++ * desc_size) = hi;

		*size += extra * desc_size;
		return 1;
	}
	return 0;
}

#endif
