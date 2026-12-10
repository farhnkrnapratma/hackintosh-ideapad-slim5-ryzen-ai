// SPDX-FileCopyrightText: 2026 Farhan Kurnia Pratama
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// Host tests for keep_runtime_window(), using the memory map layout from the
// laptop's boot.efi log (2 GiB MMIO at 0x80000000).

#include <stdio.h>
#include <string.h>
#include "../src/split.h"

#define DS 48 /* descriptor size reported by this firmware */
#define BASE 0xFE000000ULL
#define END 0x100000000ULL

static int fails;
#define CHECK(c) do { if (c) printf("ok   %s\n", #c); else { printf("FAIL %s\n", #c); fails++; } } while (0)

static efi_memory_descriptor *at(uint8_t *m, int i) { return (efi_memory_descriptor *)(m + i * DS); }

static uint64_t build(uint8_t *m, uint64_t mmio_attr)
{
	memset(m, 0, 16 * DS);
	*at(m, 0) = (efi_memory_descriptor){ 7, 0, 0x100000, 0, 0x9A00, 0xF };
	*at(m, 1) = (efi_memory_descriptor){ 11, 0, 0x80000000, 0, 0x80000, mmio_attr };
	*at(m, 2) = (efi_memory_descriptor){ 7, 0, 0x100000000, 0, 0x35E280, 0xF };
	return 3 * DS;
}

int main(void)
{
	uint8_t m[16 * DS];
	uint64_t size, need;
	int r;

	/* After OpenCore's DevirtualiseMmio: RUNTIME stripped -> split. */
	size = build(m, 0x1);
	r = keep_runtime_window(m, &size, DS, sizeof(m), BASE, END, &need);
	CHECK(r == 1);
	CHECK(size == 4 * DS);
	CHECK(at(m, 1)->phys == 0x80000000 && at(m, 1)->pages == (BASE - 0x80000000) / 4096);
	CHECK(!(at(m, 1)->attr & EFI_MEMORY_RUNTIME));
	CHECK(at(m, 2)->phys == BASE && at(m, 2)->pages == (END - BASE) / 4096);
	CHECK(at(m, 2)->attr == (EFI_MEMORY_RUNTIME | 0x1) && at(m, 2)->type == 11);
	CHECK(at(m, 3)->phys == 0x100000000ULL && at(m, 3)->type == 7); /* tail moved intact */
	CHECK(at(m, 0)->phys == 0x100000);

	/* Total pages are unchanged by the split. */
	CHECK(at(m, 1)->pages + at(m, 2)->pages == 0x80000);

	/* Untouched when the region is still runtime (non-Apple boots). */
	size = build(m, EFI_MEMORY_RUNTIME | 0x1);
	r = keep_runtime_window(m, &size, DS, sizeof(m), BASE, END, &need);
	CHECK(r == 0 && size == 3 * DS);

	/* Buffer too small: report the size needed, leave the map alone. */
	size = build(m, 0x1);
	r = keep_runtime_window(m, &size, DS, 3 * DS, BASE, END, &need);
	CHECK(r == -1 && need == 4 * DS && size == 3 * DS && at(m, 1)->pages == 0x80000);

	/* Idempotent: a second pass finds the window already runtime. */
	size = build(m, 0x1);
	keep_runtime_window(m, &size, DS, sizeof(m), BASE, END, &need);
	r = keep_runtime_window(m, &size, DS, sizeof(m), BASE, END, &need);
	CHECK(r == 0 && size == 4 * DS);

	printf(fails ? "%d test(s) failed\n" : "all tests passed\n", fails);
	return fails != 0;
}
