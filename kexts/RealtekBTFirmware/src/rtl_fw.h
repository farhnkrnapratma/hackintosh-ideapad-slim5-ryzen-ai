// SPDX-FileCopyrightText: 2014 Endless Mobile, Inc.
// SPDX-FileCopyrightText: 2026 Farhan Kurnia Pratama
// SPDX-License-Identifier: GPL-2.0-or-later
//
// Realtek Bluetooth firmware (epatch) parsing, ported from Linux
// drivers/bluetooth/btrtl.c. Plain C with no OS dependencies, so the same code
// runs in the macOS kext and in the Linux host tests.

#ifndef RTL_FW_H
#define RTL_FW_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define RTL_FRAG_LEN 252

#define RTL_ROM_LMP_8922A 0x8922

enum {
	RTL_FW_OK = 0,
	RTL_FW_ERR_INVAL = -1,      /* malformed or truncated file */
	RTL_FW_ERR_NOSIG = -2,      /* not an epatch file */
	RTL_FW_ERR_PROJECT = -3,    /* file is for a different chip */
	RTL_FW_ERR_UNSUPPORTED = -4, /* v1 epatch, not needed for 8922A */
	RTL_FW_ERR_NODATA = -5,     /* no section matches this chip revision */
	RTL_FW_ERR_TOOMANY = -6,    /* more subsections than RTL_FW_MAX_SUBSECS */
	RTL_FW_ERR_NOSPACE = -7,    /* output buffer too small */
};

#define RTL_FW_MAX_SUBSECS 64

/*
 * Build the patch to upload for one chip from a v2 ("RTBTCore") epatch file.
 *
 * lmp_subver:  from HCI Read Local Version, e.g. 0x8922
 * rom_version: from vendor command 0xfc6d
 * key_id:      from vendor register read 0xfc61 (RTL_SEC_PROJ), 0 = unsigned
 *
 * Call once with out == NULL to get the size in *out_len, then again with a
 * buffer of at least that size.
 */
int rtl_fw_build_patch(const uint8_t *fw, size_t fw_len, uint16_t lmp_subver,
		       uint8_t rom_version, uint8_t key_id,
		       uint8_t *out, size_t out_cap, size_t *out_len);

/* Project ID stored in the file's extension section (44 for 8922A). */
int rtl_fw_project_id(const uint8_t *fw, size_t fw_len, int *project_id);

/* Number of 0xfc20 download commands needed for a payload, as in btrtl.c. */
static inline uint32_t rtl_fw_frag_count(size_t len)
{
	return (uint32_t)(len / RTL_FRAG_LEN + 1);
}

/*
 * Fill in the 0xfc20 parameters for fragment i of n. Returns the parameter
 * length (1 index byte + data). *index_state starts at 0 and wraps 0x7f -> 1
 * exactly like Linux does.
 */
uint32_t rtl_fw_frag(const uint8_t *payload, size_t len, uint32_t i, uint32_t n,
		     uint8_t *index_state, uint8_t *params /* >= 1 + RTL_FRAG_LEN */);

const char *rtl_fw_strerror(int err);

#ifdef __cplusplus
}
#endif

#endif /* RTL_FW_H */
