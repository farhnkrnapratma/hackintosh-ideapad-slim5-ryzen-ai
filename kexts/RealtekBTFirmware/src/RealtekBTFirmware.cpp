// SPDX-FileCopyrightText: 2026 Farhan Kurnia Pratama
// SPDX-License-Identifier: GPL-2.0-or-later
//
// macOS side of the Realtek Bluetooth firmware loader. The protocol follows
// Linux btrtl.c / btusb.c:
//   HCI commands go out as USB class requests on the control endpoint
//   (bmRequestType 0x20) and events come back on interface 0's interrupt IN
//   endpoint.
//
// Sequence (btrtl_initialize + btrtl_download_firmware):
//   1. HCI Read Local Version (0x1001). lmp_subver 0x8922 / hci_rev 0x000a
//      means the ROM code is running and needs a patch.
//   2. Read ROM version (0xfc6d).
//   3. Read the security key id, vendor register read (0xfc61, RTL_SEC_PROJ).
//   4. Build the patch from the v2 epatch, append the config if key id is 0.
//   5. Send it in 252-byte fragments with 0xfc20.
//   6. Read Local Version again; the version changes once the patch runs.

#include "RealtekBTFirmware.hpp"
#include <IOKit/IOLib.h>
#include <IOKit/usb/StandardUSB.h>
#include <libkern/libkern.h>

extern "C" {
#include "rtl_fw.h"
#include "fw_data.h"
}

#define LOG(fmt, ...) IOLog("RealtekBTFirmware: " fmt "\n", ##__VA_ARGS__)

static constexpr uint16_t kOpReadLocalVersion = 0x1001;
static constexpr uint16_t kOpReadRomVersion = 0xfc6d;
static constexpr uint16_t kOpReadReg16 = 0xfc61;
static constexpr uint16_t kOpDownload = 0xfc20;
static constexpr uint8_t kEvtCommandComplete = 0x0e;
static constexpr uint32_t kEventBufferSize = 256;
static const uint8_t kSecProj[5] = { 0x10, 0xA4, 0xAD, 0x00, 0xb0 }; // RTL_SEC_PROJ

OSDefineMetaClassAndStructors(RealtekBTFirmware, IOService)

bool RealtekBTFirmware::start(IOService *provider)
{
	auto dev = OSDynamicCast(IOUSBHostDevice, provider);
	if (!dev || !IOService::start(provider))
		return false;

	if (openDevice(dev)) {
		bool ok = upload();
		LOG("%s", ok ? "firmware upload finished" : "firmware upload failed");
	}
	closeDevice();
	return false; // hand the device on to the regular driver
}

bool RealtekBTFirmware::openDevice(IOUSBHostDevice *dev)
{
	if (!dev->open(this)) {
		LOG("cannot open the USB device");
		return false;
	}
	device = dev;

	if (!device->getConfigurationDescriptor()) {
		// matchInterfaces=false: nothing else grabs the interfaces while we work.
		IOReturn ret = device->setConfiguration(1, false);
		if (ret != kIOReturnSuccess) {
			LOG("setConfiguration failed 0x%x", ret);
			return false;
		}
	}

	for (int attempt = 0; attempt < 40 && !interface; attempt++) {
		OSIterator *it = device->getChildIterator(gIOServicePlane);
		if (it) {
			OSObject *obj;
			while ((obj = it->getNextObject())) {
				auto intf = OSDynamicCast(IOUSBHostInterface, obj);
				if (intf && intf->getInterfaceDescriptor()->bInterfaceNumber == 0) {
					intf->retain();
					interface = intf;
					break;
				}
			}
			it->release();
		}
		if (!interface)
			IOSleep(50);
	}
	if (!interface) {
		LOG("interface 0 not found");
		return false;
	}
	if (!interface->open(this)) {
		LOG("cannot open interface 0");
		interface->release();
		interface = nullptr;
		return false;
	}

	const StandardUSB::ConfigurationDescriptor *config = interface->getConfigurationDescriptor();
	const StandardUSB::InterfaceDescriptor *intfDesc = interface->getInterfaceDescriptor();
	const StandardUSB::EndpointDescriptor *ep = nullptr;
	while ((ep = StandardUSB::getNextEndpointDescriptor(config, intfDesc,
			reinterpret_cast<const StandardUSB::Descriptor *>(ep)))) {
		if (StandardUSB::getEndpointType(ep) == kIOUSBEndpointTypeInterrupt &&
		    StandardUSB::getEndpointDirection(ep) == kIOUSBEndpointDirectionIn)
			break;
	}
	if (!ep) {
		LOG("no interrupt IN endpoint on interface 0");
		return false;
	}
	eventPipe = interface->copyPipe(StandardUSB::getEndpointAddress(ep));
	eventBuffer = interface->createIOBuffer(kIODirectionIn, kEventBufferSize);
	if (!eventPipe || !eventBuffer) {
		LOG("cannot set up the event pipe");
		return false;
	}
	return true;
}

void RealtekBTFirmware::closeDevice()
{
	if (eventPipe) {
		eventPipe->abort(IOUSBHostIOSource::kAbortSynchronous);
		eventPipe->release();
		eventPipe = nullptr;
	}
	OSSafeReleaseNULL(eventBuffer);
	if (interface) {
		interface->close(this);
		interface->release();
		interface = nullptr;
	}
	if (device) {
		device->close(this);
		device = nullptr;
	}
}

IOReturn RealtekBTFirmware::sendCommand(uint16_t opcode, const uint8_t *params, uint8_t plen)
{
	uint8_t pkt[3 + 255];
	uint32_t sent = 0;

	pkt[0] = opcode & 0xff;
	pkt[1] = opcode >> 8;
	pkt[2] = plen;
	if (plen)
		memcpy(pkt + 3, params, plen);

	StandardUSB::DeviceRequest req = {};
	req.bmRequestType = 0x20; // class, host-to-device, recipient device
	req.bRequest = 0;
	req.wValue = 0;
	req.wIndex = 0;
	req.wLength = (uint16_t)(3 + plen);
	return device->deviceRequest(this, req, pkt, sent, kUSBHostClassRequestCompletionTimeout);
}

IOReturn RealtekBTFirmware::waitCommandComplete(uint16_t opcode, uint8_t *ret, uint32_t retCap,
						uint32_t *retLen, uint32_t timeoutMs)
{
	uint8_t evt[kEventBufferSize];
	uint32_t have = 0;

	// Events can be split over several interrupt transfers; keep reading until
	// one whole event is buffered, and skip anything that isn't ours.
	for (int tries = 0; tries < 16; tries++) {
		uint32_t got = 0;
		IOReturn r = eventPipe->io(eventBuffer, kEventBufferSize, got, timeoutMs);
		if (r != kIOReturnSuccess)
			return r;
		if (got > sizeof(evt) - have)
			got = sizeof(evt) - have;
		memcpy(evt + have, eventBuffer->getBytesNoCopy(), got);
		have += got;
		if (have < 2 || have < 2u + evt[1])
			continue;

		uint32_t evLen = 2u + evt[1];
		if (evt[0] == kEvtCommandComplete && evt[1] >= 3 &&
		    (uint16_t)(evt[3] | (evt[4] << 8)) == opcode) {
			uint32_t n = evt[1] - 3; // minus num_hci_command_packets + opcode
			if (n > retCap)
				n = retCap;
			memcpy(ret, evt + 5, n);
			*retLen = n;
			return kIOReturnSuccess;
		}
		// Not our event: drop it and keep any bytes that followed.
		memmove(evt, evt + evLen, have - evLen);
		have -= evLen;
	}
	return kIOReturnTimeout;
}

IOReturn RealtekBTFirmware::command(uint16_t opcode, const uint8_t *params, uint8_t plen,
				    uint8_t *ret, uint32_t retCap, uint32_t *retLen,
				    uint32_t timeoutMs)
{
	IOReturn r = sendCommand(opcode, params, plen);
	if (r != kIOReturnSuccess) {
		LOG("command 0x%04x send failed 0x%x", opcode, r);
		return r;
	}
	r = waitCommandComplete(opcode, ret, retCap, retLen, timeoutMs);
	if (r != kIOReturnSuccess)
		LOG("command 0x%04x: no reply (0x%x)", opcode, r);
	return r;
}

bool RealtekBTFirmware::readLocalVersion(LocalVersion *v)
{
	uint8_t rp[16];
	uint32_t len = 0;

	if (command(kOpReadLocalVersion, nullptr, 0, rp, sizeof(rp), &len) != kIOReturnSuccess)
		return false;
	if (len < 9 || rp[0]) {
		LOG("Read Local Version: bad reply (len %u status 0x%02x)", len, len ? rp[0] : 0xff);
		return false;
	}
	v->hciVer = rp[1];
	v->hciRev = (uint16_t)(rp[2] | (rp[3] << 8));
	v->lmpVer = rp[4];
	v->lmpSubver = (uint16_t)(rp[7] | (rp[8] << 8));
	return true;
}

bool RealtekBTFirmware::upload()
{
	LocalVersion v;
	uint8_t rp[16];
	uint32_t len = 0;

	if (!readLocalVersion(&v))
		return false;
	LOG("hci_ver=%02x hci_rev=%04x lmp_ver=%02x lmp_subver=%04x",
	    v.hciVer, v.hciRev, v.lmpVer, v.lmpSubver);

	// Same match as the 8922A entry in btrtl.c's ic_id_table.
	if (v.lmpSubver != RTL_ROM_LMP_8922A || v.hciRev != 0x000a || v.hciVer != 0x0c) {
		LOG("not an unpatched RTL8922A (already patched after a warm reboot?), nothing to do");
		return true;
	}

	if (command(kOpReadRomVersion, nullptr, 0, rp, sizeof(rp), &len) != kIOReturnSuccess ||
	    len != 2 || rp[0]) {
		LOG("Read ROM version failed");
		return false;
	}
	uint8_t romVersion = rp[1];

	if (command(kOpReadReg16, kSecProj, sizeof(kSecProj), rp, sizeof(rp), &len) != kIOReturnSuccess ||
	    len != 3 || rp[0]) {
		LOG("reading the key id failed");
		return false;
	}
	uint8_t keyId = rp[1];
	LOG("rom_version=%u key_id=%u", romVersion, keyId);

	size_t patchLen = 0;
	int err = rtl_fw_build_patch(rtl8922au_fw, rtl8922au_fw_len, v.lmpSubver,
				     romVersion, keyId, nullptr, 0, &patchLen);
	if (err) {
		LOG("firmware parse failed: %s", rtl_fw_strerror(err));
		return false;
	}

	// Linux only sends the config file to chips without a security key.
	size_t cfgLen = keyId ? 0 : rtl8922au_config_len;
	size_t total = patchLen + cfgLen;
	uint8_t *payload = static_cast<uint8_t *>(IOMalloc(total));
	if (!payload)
		return false;
	err = rtl_fw_build_patch(rtl8922au_fw, rtl8922au_fw_len, v.lmpSubver,
				 romVersion, keyId, payload, patchLen, &patchLen);
	if (err) {
		LOG("firmware parse failed: %s", rtl_fw_strerror(err));
		IOFree(payload, total);
		return false;
	}
	if (cfgLen)
		memcpy(payload + patchLen, rtl8922au_config, cfgLen);
	LOG("uploading %lu bytes (patch %lu + config %lu)",
	    (unsigned long)total, (unsigned long)patchLen, (unsigned long)cfgLen);

	uint32_t frags = rtl_fw_frag_count(total);
	uint8_t indexState = 0;
	uint8_t params[1 + RTL_FRAG_LEN];
	bool ok = true;
	for (uint32_t i = 0; i < frags; i++) {
		uint32_t plen = rtl_fw_frag(payload, total, i, frags, &indexState, params);
		if (command(kOpDownload, params, (uint8_t)plen, rp, sizeof(rp), &len) != kIOReturnSuccess ||
		    len != 2 || rp[0]) {
			LOG("download fragment %u/%u failed", i + 1, frags);
			ok = false;
			break;
		}
	}
	IOFree(payload, total);
	if (!ok)
		return false;

	if (!readLocalVersion(&v))
		return false;
	LOG("patched, fw version 0x%04x%04x", v.hciRev, v.lmpSubver);
	return true;
}
