// SPDX-FileCopyrightText: 2026 Farhan Kurnia Pratama
// SPDX-License-Identifier: MIT OR Apache-2.0
//
// Host tests for acp70_logic.h and the ACP 7.x layout constants.

#include <stdio.h>
#include <string.h>
#include "acp70_logic.h"
#include "acp70_regs.h"

static int fails;
#define CHECK(c) do { if (c) printf("ok   %s\n", #c); else { printf("FAIL %s\n", #c); fails++; } } while (0)

int main(void)
{
	static uint8_t ring[32768], cap[65536];
	unsigned i, ok;

	/* Page table: DMIC slot sits at scratch 0x10000 + 0x6000, 8 bytes/page */
	CHECK(acp70_pte_reg(ACP70_SCRATCH_REG_OFFSET, ACP70_DMIC_PTE_SLOT, 0) == 0x16000);
	CHECK(acp70_pte_reg(ACP70_SCRATCH_REG_OFFSET, ACP70_DMIC_PTE_SLOT, 7) == 0x16038);
	/* The PTE slot must match the DMIC window's position behind ATU group 1:
	 * (window - 0x4000000) / 4 KiB pages * 8 bytes per entry */
	CHECK((ACP7X_DMIC_MEM_WINDOW_START - 0x4000000) / 4096 * 8 == ACP70_DMIC_PTE_SLOT);
	CHECK(acp70_pte_lo(0x123456789000ull) == 0x56789000u);
	CHECK(acp70_pte_hi(0x123456789000ull) == (0x1234u | 0x80000000u));
	/* Whole 8-page table stays inside BAR0 (256 KiB) */
	CHECK(acp70_pte_reg(ACP70_SCRATCH_REG_OFFSET, ACP70_DMIC_PTE_SLOT, 8) + 8 <= 0x40000);

	/* New-bytes accounting */
	CHECK(acp70_new_bytes(1000, 1000, 32768) == 0);
	CHECK(acp70_new_bytes(1000, 9192, 32768) == 8192);
	CHECK(acp70_new_bytes(0, 100000, 32768) == 32768);   /* fell behind: one ring */
	CHECK(acp70_new_bytes(5000, 10, 32768) == 0);        /* counter restarted */

	/* Ring copy with wrap on both sides */
	for (i = 0; i < sizeof(ring); i++)
		ring[i] = (uint8_t)(i * 7);
	memset(cap, 0, sizeof(cap));
	CHECK(acp70_ring_copy(ring, sizeof(ring), cap, sizeof(cap), 32000, 65000, 2000) == 2000);
	ok = 1;
	for (i = 0; i < 2000; i++) {
		uint32_t s = (32000 + i) % sizeof(ring), d = (65000 + i) % sizeof(cap);
		if (cap[d] != ring[s])
			ok = 0;
	}
	CHECK(ok);

	/* PIN_CONFIG classification follows check_acp70_config() */
	CHECK(ACP70_PIN_CONFIG_HAS_PDM(4) && ACP70_PIN_CONFIG_HAS_PDM(20));
	CHECK(!ACP70_PIN_CONFIG_HAS_PDM(0) && !ACP70_PIN_CONFIG_HAS_PDM(9) && !ACP70_PIN_CONFIG_HAS_PDM(15));

	printf(fails ? "%d test(s) failed\n" : "all tests passed\n", fails);
	return fails != 0;
}
