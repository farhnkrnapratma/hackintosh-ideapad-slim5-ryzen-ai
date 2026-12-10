/* SPDX-FileCopyrightText: 2021-2023 Advanced Micro Devices, Inc. */
/* SPDX-FileCopyrightText: 2026 Farhan Kurnia Pratama */
/* SPDX-License-Identifier: BSD-3-Clause */
/*
 * AMD ACP 7.0 (PCI 1022:15e2, revision 0x70-0x72) registers used for PDM /
 * digital-microphone capture. Offsets are relative to BAR0.
 *
 * Values come from Linux sound/soc/amd/acp/, which AMD licenses as
 * "(GPL-2.0-only OR BSD-3-Clause)". This file takes the BSD-3-Clause option.
 * Line references are against torvalds/linux master, December 2026.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 * 1. Redistributions of source code must retain the above copyright notice,
 *    this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright notice,
 *    this list of conditions and the following disclaimer in the documentation
 *    and/or other materials provided with the distribution.
 * 3. Neither the name of the copyright holder nor the names of its contributors
 *    may be used to endorse or promote products derived from this software
 *    without specific prior written permission.
 * (Full text: LICENSES/BSD-3-Clause.txt)
 */

#ifndef ACP70_REGS_H
#define ACP70_REGS_H

/* ---- PCI identity (acp-pci.c:147-149: revisions 0x70/0x71/0x72 = ACP 7.x) ---- */
#define ACP_PCI_VENDOR_AMD              0x1022
#define ACP_PCI_DEVICE_ID               0x15E2
#define ACP70_REV_MIN                   0x70
#define ACP70_REV_MAX                   0x72

/* ---- Clock/reset block (amd.h:101-112, chip_offset_byte.h:27-29) ---- */
#define ACP_SOFT_RESET                  0x1000
#define ACP_CONTROL                     0x1004
#define ACP_ZSC_DSP_CTRL                0x1014  /* ACP 7.x only: written 0 after reset */
#define ACP_ZSC_STS                     0x1018
#define ACP70_PGFSM_CONTROL             0x1024  /* same offset as ACP 6.x */
#define ACP70_PGFSM_STATUS              0x1028
#define ACP_PIN_CONFIG                  0x1440

#define ACP_SOFT_RST_DONE_MASK          0x00010001
#define ACP_PGFSM_CNTL_POWER_ON_MASK    0xFFFFFFFFu
#define ACP_PGFSM_STATUS_MASK           0x03
#define ACP_POWERED_ON                  0x00
#define ACP_POWER_ON_IN_PROGRESS        0x01

/* ---- External interrupts (acp-legacy-common.c:59-67 acp70_rsrc,
 *      chip_offset_byte.h:32-38): irq_reg_offset 0x1a00, two controllers ---- */
#define ACP_EXTERNAL_INTR_ENB           0x1A00
#define ACP_EXTERNAL_INTR_CNTL0         0x1A04
#define ACP_EXTERNAL_INTR_STAT0         0x1A0C
#define PDM_DMA_STAT                    0x10
#define PDM_DMA_INTR_MASK               0x10000

/* ---- AXI address translation (chip_offset_byte.h:14-23, acp-platform.c:110-128) ---- */
#define ACPAXI2AXI_ATU_PAGE_SIZE_GRP_1  0xC00
#define ACPAXI2AXI_ATU_BASE_ADDR_GRP_1  0xC04
#define ACPAXI2AXI_ATU_PAGE_SIZE_GRP_2  0xC08
#define ACPAXI2AXI_ATU_BASE_ADDR_GRP_2  0xC0C
#define ACPAXI2AXI_ATU_PAGE_SIZE_GRP_5  0xC20
#define ACPAXI2AXI_ATU_BASE_ADDR_GRP_5  0xC24
#define ACPAXI2AXI_ATU_CTRL             0xC40
#define GRP1_OFFSET                     0x0
#define GRP2_OFFSET                     0x4000
#define PAGE_SIZE_4K_ENABLE             0x2

/* acp70_rsrc (acp-legacy-common.c:59-67) */
#define ACP70_SCRATCH_REG_OFFSET        0x10000     /* PTE window in BAR0 */
#define ACP70_SRAM_PTE_OFFSET           0x03800000  /* PTE table base, ACP view */

/* DMIC page-table slot inside the scratch window (acp-platform.c:163-164)
 * and the ring address the DMA engine writes to (amd.h:66, acp-pdm.c:49-50).
 * On ACP 6.x these were slot 0 and window 0x4000000; ACP 7.x moved them. */
#define ACP70_DMIC_PTE_SLOT             0x6000
#define ACP7X_DMIC_MEM_WINDOW_START     0x4C00000

/* ---- WOV / PDM block (chip_offset_byte.h:125-141, unchanged from ACP 6.x) ---- */
#define ACP_WOV_PDM_ENABLE                  0x2C04
#define ACP_WOV_PDM_DMA_ENABLE              0x2C08
#define ACP_WOV_RX_RINGBUFADDR              0x2C0C
#define ACP_WOV_RX_RINGBUFSIZE              0x2C10
#define ACP_WOV_RX_LINKPOSITIONCNTR         0x2C14
#define ACP_WOV_RX_LINEARPOSITIONCNTR_HIGH  0x2C18
#define ACP_WOV_RX_LINEARPOSITIONCNTR_LOW   0x2C1C
#define ACP_WOV_RX_INTR_WATERMARK_SIZE      0x2C20
#define ACP_WOV_PDM_FIFO_FLUSH              0x2C24
#define ACP_WOV_PDM_NO_OF_CHANNELS          0x2C28
#define ACP_WOV_PDM_DECIMATION_FACTOR       0x2C2C
#define ACP_WOV_PDM_VAD_CTRL                0x2C30
#define ACP_WOV_BUFFER_STATUS               0x2C58
#define ACP_WOV_MISC_CTRL                   0x2C5C
#define ACP_WOV_CLK_CTRL                    0x2C60
#define ACP_PDM_VAD_DYNAMIC_CLK_GATING_EN   0x2C64
#define ACP_WOV_ERROR_STATUS_REGISTER       0x2C68

/* amd.h:129-138 */
#define PDM_DEC_64                      0x2
#define PDM_CLK_FREQ_MASK               0x07
#define PDM_MISC_CTRL_MASK              0x18
#define PDM_ENABLE                      0x01
#define PDM_DISABLE                     0x00
#define DMA_EN_MASK                     0x02
#define PDM_CH_MASK_2CH                 0x0   /* acp-pdm.c:114-116 */

/* ACP_PIN_CONFIG values that mean "PDM present" on ACP 7.x
 * (acp-legacy-common.c:542-570, amd.h:217-238 enum acp_config) */
#define ACP70_PIN_CONFIG_HAS_PDM(v) \
	((v) == 4 || (v) == 5 || (v) == 6 || (v) == 7 || (v) == 8 || (v) == 10 || \
	 (v) == 11 || (v) == 12 || (v) == 13 || (v) == 14 || (v) == 17 || \
	 (v) == 18 || (v) == 19 || (v) == 20)

#endif /* ACP70_REGS_H */
