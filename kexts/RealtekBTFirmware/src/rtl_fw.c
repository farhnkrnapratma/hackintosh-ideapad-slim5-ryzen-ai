// SPDX-FileCopyrightText: 2014 Endless Mobile, Inc.
// SPDX-FileCopyrightText: 2026 Farhan Kurnia Pratama
// SPDX-License-Identifier: GPL-2.0-or-later
//
// Ported from Linux drivers/bluetooth/btrtl.c:
//   rtlbt_parse_firmware()     -> rtl_fw_project_id() and the checks in
//                                 rtl_fw_build_patch()
//   rtlbt_parse_firmware_v2()  -> rtl_fw_build_patch()
//   btrtl_parse_section()      -> parse_section()
//   rtl_download_firmware()    -> rtl_fw_frag()
// The Linux linked list is replaced by a fixed array, but the ordering rules
// are kept byte-for-byte compatible.

#include "rtl_fw.h"

#include <string.h>

#define SIG_V1 "Realtech"
#define SIG_V2 "RTBTCore"
#define V1_HDR_LEN 14 /* signature[8] fw_version(4) num_patches(2) */
#define V2_HDR_LEN 20 /* signature[8] fw_version[8] num_sections(4) */
#define SECTION_LEN 8 /* opcode(4) len(4) */
#define SECTION_HDR_LEN 4 /* num(2) reserved(2) */
#define SUBSEC_LEN 8 /* eco prio cb[2]/key_id+rsvd len(4) */

#define PATCH_SNIPPETS 0x01
#define PATCH_DUMMY_HEADER 0x02
#define PATCH_SECURITY_HEADER 0x03

static const uint8_t extension_sig[4] = { 0x51, 0x04, 0xfd, 0x77 };

static const struct {
	uint16_t lmp_subver;
	uint8_t id;
} project_ids[] = {
	{ 0x1200, 0 },  { 0x8723, 1 },  { 0x8821, 2 },  { 0x8761, 3 },
	{ 0x8703, 7 },  { 0x8822, 8 },  { 0x8723, 9 },  { 0x8821, 10 },
	{ 0x8822, 13 }, { 0x8761, 14 }, { 0x8852, 18 }, { 0x8852, 20 },
	{ 0x8852, 25 }, { 0x8851, 36 }, { 0x8922, 44 }, { 0x8852, 47 },
	{ 0x8761, 51 },
};

static uint16_t le16(const uint8_t *p)
{
	return (uint16_t)(p[0] | (p[1] << 8));
}

static uint32_t le32(const uint8_t *p)
{
	return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) |
	       ((uint32_t)p[3] << 24);
}

struct iov {
	const uint8_t *data;
	size_t len;
};

static const uint8_t *pull(struct iov *iov, size_t len)
{
	const uint8_t *p = iov->data;

	if (iov->len < len)
		return NULL;
	iov->data += len;
	iov->len -= len;
	return p;
}

struct subsec {
	const uint8_t *data;
	uint32_t len;
	uint8_t prio;
};

struct subsec_list {
	struct subsec item[RTL_FW_MAX_SUBSECS];
	unsigned int count;
};

/*
 * Same rule as btrtl_insert_ordered_subsec(): the new node goes in front of
 * the first existing node whose prio is >= its own. Equal priorities therefore
 * end up in reverse file order.
 */
static int insert_ordered(struct subsec_list *list, const struct subsec *node)
{
	unsigned int pos, i;

	if (list->count >= RTL_FW_MAX_SUBSECS)
		return RTL_FW_ERR_TOOMANY;

	for (pos = 0; pos < list->count; pos++)
		if (list->item[pos].prio >= node->prio)
			break;
	for (i = list->count; i > pos; i--)
		list->item[i] = list->item[i - 1];
	list->item[pos] = *node;
	list->count++;
	return 0;
}

static int parse_section(struct subsec_list *list, uint32_t opcode,
			 const uint8_t *data, size_t len, uint8_t rom_version,
			 uint8_t key_id, size_t *added)
{
	struct iov iov = { data, len };
	const uint8_t *hdr, *common, *ptr;
	uint16_t num, i;
	uint32_t sub_len;
	int err;

	*added = 0;
	hdr = pull(&iov, SECTION_HDR_LEN);
	if (!hdr)
		return RTL_FW_ERR_INVAL;
	num = le16(hdr);

	for (i = 0; i < num; i++) {
		struct subsec node;

		common = pull(&iov, SUBSEC_LEN);
		if (!common)
			break;
		sub_len = le32(common + 4);
		ptr = pull(&iov, sub_len);
		if (!ptr)
			break;

		if (common[0] != (uint8_t)(rom_version + 1)) /* eco */
			continue;
		if (opcode == PATCH_SECURITY_HEADER && common[2] != key_id)
			continue;

		node.data = ptr;
		node.len = sub_len;
		node.prio = common[1];
		err = insert_ordered(list, &node);
		if (err)
			return err;
		*added += sub_len;
	}
	return 0;
}

int rtl_fw_project_id(const uint8_t *fw, size_t fw_len, int *project_id)
{
	const uint8_t *p;
	uint8_t opcode, length, data;
	size_t min_size;

	*project_id = -1;
	if (fw_len <= 8)
		return RTL_FW_ERR_INVAL;
	if (!memcmp(fw, SIG_V1, 8))
		min_size = V1_HDR_LEN + sizeof(extension_sig) + 3;
	else if (!memcmp(fw, SIG_V2, 8))
		min_size = V2_HDR_LEN + sizeof(extension_sig) + 3;
	else
		return RTL_FW_ERR_NOSIG;
	if (fw_len < min_size)
		return RTL_FW_ERR_INVAL;

	p = fw + fw_len - sizeof(extension_sig);
	if (memcmp(p, extension_sig, sizeof(extension_sig)))
		return RTL_FW_ERR_INVAL;

	/* Walk the extension instructions backwards, as btrtl.c does. */
	while (p >= fw + (V1_HDR_LEN + 3)) {
		opcode = *--p;
		length = *--p;
		data = *--p;
		if (opcode == 0xff)
			break;
		if (length == 0)
			return RTL_FW_ERR_INVAL;
		if (opcode == 0 && length == 1) {
			*project_id = data;
			return RTL_FW_OK;
		}
		if ((size_t)(p - fw) < length)
			return RTL_FW_ERR_INVAL;
		p -= length;
	}
	return RTL_FW_ERR_INVAL;
}

int rtl_fw_build_patch(const uint8_t *fw, size_t fw_len, uint16_t lmp_subver,
		       uint8_t rom_version, uint8_t key_id,
		       uint8_t *out, size_t out_cap, size_t *out_len)
{
	/* Too big for a kernel stack. Not reentrant; the kext calls this once. */
	static struct subsec_list list;
	struct iov iov;
	const uint8_t *hdr, *sec, *ptr;
	uint32_t num_sections, i, opcode, sec_len;
	size_t total = 0, added;
	unsigned int k;
	int project_id, err;

	*out_len = 0;
	err = rtl_fw_project_id(fw, fw_len, &project_id);
	if (err)
		return err;
	for (k = 0; k < sizeof(project_ids) / sizeof(project_ids[0]); k++)
		if (project_ids[k].id == project_id)
			break;
	if (k == sizeof(project_ids) / sizeof(project_ids[0]) ||
	    project_ids[k].lmp_subver != lmp_subver)
		return RTL_FW_ERR_PROJECT;
	if (memcmp(fw, SIG_V2, 8))
		return RTL_FW_ERR_UNSUPPORTED;

	list.count = 0;
	iov.data = fw;
	iov.len = fw_len - 7; /* "Cut the tail" */

	hdr = pull(&iov, V2_HDR_LEN);
	if (!hdr)
		return RTL_FW_ERR_INVAL;
	num_sections = le32(hdr + 16);

	for (i = 0; i < num_sections; i++) {
		sec = pull(&iov, SECTION_LEN);
		if (!sec)
			break;
		opcode = le32(sec);
		sec_len = le32(sec + 4);
		ptr = pull(&iov, sec_len);
		if (!ptr)
			break;

		switch (opcode) {
		case PATCH_SECURITY_HEADER:
			if (!key_id)
				continue; /* unsigned chip: ignore security headers */
			/* fall through */
		case PATCH_SNIPPETS:
		case PATCH_DUMMY_HEADER:
			err = parse_section(&list, opcode, ptr, sec_len,
					    rom_version, key_id, &added);
			if (err)
				return err;
			total += added;
			break;
		default:
			continue;
		}
	}

	if (!total)
		return RTL_FW_ERR_NODATA;
	*out_len = total;
	if (!out)
		return RTL_FW_OK;
	if (out_cap < total)
		return RTL_FW_ERR_NOSPACE;

	total = 0;
	for (k = 0; k < list.count; k++) {
		memcpy(out + total, list.item[k].data, list.item[k].len);
		total += list.item[k].len;
	}
	return RTL_FW_OK;
}

uint32_t rtl_fw_frag(const uint8_t *payload, size_t len, uint32_t i, uint32_t n,
		     uint8_t *index_state, uint8_t *params)
{
	uint32_t frag_len = RTL_FRAG_LEN;
	uint8_t index = (*index_state)++;

	if (index == 0x7f)
		*index_state = 1;
	if (i == n - 1) {
		index |= 0x80; /* data end */
		frag_len = (uint32_t)(len % RTL_FRAG_LEN);
	}
	params[0] = index;
	memcpy(params + 1, payload + (size_t)i * RTL_FRAG_LEN, frag_len);
	return frag_len + 1;
}

const char *rtl_fw_strerror(int err)
{
	switch (err) {
	case RTL_FW_OK: return "ok";
	case RTL_FW_ERR_INVAL: return "malformed firmware file";
	case RTL_FW_ERR_NOSIG: return "not a Realtek epatch file";
	case RTL_FW_ERR_PROJECT: return "firmware is for a different chip";
	case RTL_FW_ERR_UNSUPPORTED: return "v1 epatch files are not supported";
	case RTL_FW_ERR_NODATA: return "no patch for this ROM version";
	case RTL_FW_ERR_TOOMANY: return "too many subsections";
	case RTL_FW_ERR_NOSPACE: return "output buffer too small";
	default: return "unknown error";
	}
}
