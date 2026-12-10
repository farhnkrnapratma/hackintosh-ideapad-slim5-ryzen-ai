// SPDX-FileCopyrightText: 2026 Game-5040
// SPDX-FileCopyrightText: 2021-2023 Advanced Micro Devices, Inc.
// SPDX-FileCopyrightText: 2026 Farhan Kurnia Pratama
// SPDX-License-Identifier: MIT AND BSD-3-Clause
//
// AMDACP70Mic: internal digital microphones through the AMD Audio
// Coprocessor 7.x (PCI 1022:15e2 rev 0x70-0x72), e.g. Ryzen AI 300 "Krackan".
//
// Based on ACPCapture.cpp from Game-5040/acp6x-pdm-macos (MIT), which does the
// same for ACP 6.x. Changes for ACP 7.x come from Linux sound/soc/amd/acp/
// (BSD-3-Clause option of AMD's dual license), see regs/acp70_regs.h:
//   - ACP init: PGFSM power-on, ACP_CONTROL=1, soft reset, then
//     ACP_ZSC_DSP_CTRL=0 (acp-legacy-common.c:375-451)
//   - DMIC ring window 0x4C00000 instead of 0x4000000 (acp-pdm.c:49-50)
//   - DMIC page table at scratch+0x6000 instead of slot 0 (acp-platform.c:163)
//   - ATU groups 1, 2 and 5 programmed like config_pte_for_stream()
//
// User-client ABI (selectors, 4 MB shared capture ring) is identical to
// ACPCapture, so the ACPMicPlugin HAL driver from acp6x-pdm-macos works with
// only its service name changed (see hal/build-hal-plugin.sh).
//
// Nothing touches the hardware at boot. The HAL plugin (or a test tool)
// drives Init -> Arm -> Ring -> Start through the user client. No interrupts:
// a 10 ms timer polls the DMA position, as in ACPCapture.
//
// Format: S32_LE, 2 channels, 48 kHz.

#include <IOKit/IOService.h>
#include <IOKit/IOLib.h>
#include <IOKit/IOBufferMemoryDescriptor.h>
#include <IOKit/IOTimerEventSource.h>
#include <IOKit/IOWorkLoop.h>
#include <IOKit/IOUserClient.h>
#include <IOKit/pci/IOPCIDevice.h>

#include "acp70_regs.h"
#include "acp70_logic.h"

#define LOG(fmt, ...) IOLog("AMDACP70Mic: " fmt "\n", ##__VA_ARGS__)

static const UInt32 kRingBytes = 32768;            // DMA ring, 8 pages
static const UInt32 kPeriodBytes = 8192;           // watermark
static const UInt32 kCapBytes = 4 * 1024 * 1024;   // shared capture ring (~21 s)
static const UInt32 kPollUs = 10000;
static const UInt32 kPage = 4096;

enum {
	kMethodGetStatus = 0, // out: writeBytes lo, hi, lastLinear, dmaEnable
	kMethodReset = 1,
	kMethodStart = 2,
	kMethodStop = 3,
	kMethodInfo = 4,      // out: ringBytes, capBytes, page size
	kMethodArm = 5,       // write page table
	kMethodRing = 6,      // ring registers + ATU enable
	kMethodInit = 7,      // map BAR, ACP init, allocate buffers
	kMethodSnap = 8,      // copy the raw DMA ring (diagnostics)
};

class AMDACP70Mic : public IOService {
	OSDeclareDefaultStructors(AMDACP70Mic)

public:
	IOService *probe(IOService *provider, SInt32 *score) override;
	bool start(IOService *provider) override;
	void stop(IOService *provider) override;

	IOReturn initHardware();
	IOReturn programPte();
	IOReturn ringOnly();
	IOReturn startCapture();
	IOReturn stopCapture();
	IOReturn snapshotRing();
	void timerTick();
	void publishStatus();

	bool isInit() const { return fInited; }
	UInt64 writeBytes() const { return fWriteBytes; }
	UInt64 lastLinear() const { return fLastLinear; }
	UInt32 dmaEnable() const { return rd32(ACP_WOV_PDM_DMA_ENABLE); }
	IOMemoryDescriptor *capBuffer() const { return fCapBuf; }

private:
	IOPCIDevice *fPci = nullptr;
	IOMemoryMap *fMap = nullptr;
	volatile UInt8 *fBase = nullptr;
	IOByteCount fBarLen = 0;

	IOBufferMemoryDescriptor *fDmaBuf = nullptr;
	IOBufferMemoryDescriptor *fCapBuf = nullptr;
	IOWorkLoop *fWorkLoop = nullptr;
	IOTimerEventSource *fTimer = nullptr;

	UInt64 fWriteBytes = 0;
	UInt64 fSkipBytes = 0;
	UInt64 fLastLinear = 0;
	bool fRunning = false;
	bool fInited = false;

	UInt32 rd32(UInt32 off) const;
	void wr32(UInt32 off, UInt32 val);
	UInt64 linearNow() const;
	bool pollReg(UInt32 off, UInt32 mask, UInt32 want, UInt32 timeoutUs);
	IOReturn acpInit();
};

class AMDACP70MicUserClient : public IOUserClient {
	OSDeclareDefaultStructors(AMDACP70MicUserClient)

public:
	bool start(IOService *provider) override;
	void stop(IOService *provider) override;
	IOReturn clientClose() override;
	IOReturn clientMemoryForType(UInt32 type, IOOptionBits *options,
				     IOMemoryDescriptor **memory) override;
	IOReturn externalMethod(uint32_t selector, IOExternalMethodArguments *args,
				IOExternalMethodDispatch *dispatch, OSObject *target,
				void *reference) override;

private:
	AMDACP70Mic *fProvider = nullptr;
};

OSDefineMetaClassAndStructors(AMDACP70Mic, IOService)
OSDefineMetaClassAndStructors(AMDACP70MicUserClient, IOUserClient)

// ---------------------------------------------------------------- registers

UInt32 AMDACP70Mic::rd32(UInt32 off) const
{
	if (!fBase || off + 4 > fBarLen)
		return 0xDEADBEEF;
	return *(volatile UInt32 *)(fBase + off);
}

void AMDACP70Mic::wr32(UInt32 off, UInt32 val)
{
	if (!fBase || off + 4 > fBarLen)
		return;
	*(volatile UInt32 *)(fBase + off) = val;
	OSSynchronizeIO();
}

UInt64 AMDACP70Mic::linearNow() const
{
	return ((UInt64)rd32(ACP_WOV_RX_LINEARPOSITIONCNTR_HIGH) << 32) |
	       (UInt64)rd32(ACP_WOV_RX_LINEARPOSITIONCNTR_LOW);
}

bool AMDACP70Mic::pollReg(UInt32 off, UInt32 mask, UInt32 want, UInt32 timeoutUs)
{
	for (UInt32 t = 0; t <= timeoutUs; t += 5) {
		if ((rd32(off) & mask) == want)
			return true;
		IODelay(5);
	}
	return false;
}

// ---------------------------------------------------------------- lifecycle

IOService *AMDACP70Mic::probe(IOService *provider, SInt32 *score)
{
	auto pci = OSDynamicCast(IOPCIDevice, provider);
	if (!pci)
		return nullptr;
	UInt8 rev = pci->configRead8(kIOPCIConfigRevisionID);
	if (rev < ACP70_REV_MIN || rev > ACP70_REV_MAX) {
		LOG("revision 0x%02x is not ACP 7.x, skipping", rev);
		return nullptr;
	}
	return IOService::probe(provider, score);
}

bool AMDACP70Mic::start(IOService *provider)
{
	if (!IOService::start(provider))
		return false;
	fPci = OSDynamicCast(IOPCIDevice, provider);
	if (!fPci)
		return false;
	IODeviceMemory *mem = fPci->getDeviceMemoryWithIndex(0);
	if (!mem) {
		LOG("no BAR0");
		return false;
	}
	fBarLen = mem->getLength();

	// Deliberately no hardware access here; see the header comment.
	setProperty("state", "loaded");
	setProperty("revision", (unsigned long long)fPci->configRead8(kIOPCIConfigRevisionID), 32);
	setProperty("barLen", (unsigned long long)fBarLen, 64);
	LOG("loaded, BAR0 length 0x%llx, waiting for a client", (unsigned long long)fBarLen);
	registerService();
	return true;
}

void AMDACP70Mic::stop(IOService *provider)
{
	stopCapture();
	if (fTimer) {
		fTimer->disable();
		if (fWorkLoop)
			fWorkLoop->removeEventSource(fTimer);
		OSSafeReleaseNULL(fTimer);
	}
	OSSafeReleaseNULL(fWorkLoop);
	if (fDmaBuf) {
		fDmaBuf->complete(kIODirectionIn);
		OSSafeReleaseNULL(fDmaBuf);
	}
	OSSafeReleaseNULL(fCapBuf);
	OSSafeReleaseNULL(fMap);
	fBase = nullptr;
	fPci = nullptr;
	IOService::stop(provider);
}

// acp_power_on() + acp_reset() + acp_init() from acp-legacy-common.c
IOReturn AMDACP70Mic::acpInit()
{
	UInt32 st = rd32(ACP70_PGFSM_STATUS);
	if (st != ACP_POWERED_ON) {
		if ((st & ACP_PGFSM_STATUS_MASK) != ACP_POWER_ON_IN_PROGRESS)
			wr32(ACP70_PGFSM_CONTROL, ACP_PGFSM_CNTL_POWER_ON_MASK);
		if (!pollReg(ACP70_PGFSM_STATUS, 0xFFFFFFFFu, 0, 500)) {
			LOG("power on timed out, PGFSM_STATUS=0x%x", rd32(ACP70_PGFSM_STATUS));
			return kIOReturnTimeout;
		}
	}
	wr32(ACP_CONTROL, 0x01);

	// acp_reset(): wait for any "reset done" bit, then release the reset
	wr32(ACP_SOFT_RESET, 1);
	bool done = false;
	for (UInt32 t = 0; t <= 500 && !done; t += 5) {
		done = (rd32(ACP_SOFT_RESET) & ACP_SOFT_RST_DONE_MASK) != 0;
		if (!done)
			IODelay(5);
	}
	if (!done) {
		LOG("soft reset timed out");
		return kIOReturnTimeout;
	}
	wr32(ACP_SOFT_RESET, 0);
	if (!pollReg(ACP_SOFT_RESET, 0xFFFFFFFFu, 0, 500)) {
		LOG("soft reset release timed out");
		return kIOReturnTimeout;
	}
	wr32(ACP_ZSC_DSP_CTRL, 0); // ACP 7.x only

	UInt32 pin = rd32(ACP_PIN_CONFIG);
	setProperty("pinConfig", (unsigned long long)pin, 32);
	LOG("ACP ready, PIN_CONFIG=%u (%s)", pin,
	    ACP70_PIN_CONFIG_HAS_PDM(pin) ? "PDM" : "no PDM per BIOS, trying anyway");
	return kIOReturnSuccess;
}

IOReturn AMDACP70Mic::initHardware()
{
	if (fInited)
		return kIOReturnSuccess;

	fPci->setMemoryEnable(true);
	fPci->setBusMasterEnable(true);
	fMap = fPci->mapDeviceMemoryWithIndex(0);
	if (!fMap) {
		LOG("cannot map BAR0");
		return kIOReturnNoResources;
	}
	fBase = (volatile UInt8 *)fMap->getVirtualAddress();

	IOReturn r = acpInit();
	if (r != kIOReturnSuccess)
		return r;

	fDmaBuf = IOBufferMemoryDescriptor::withOptions(
		kIOMemoryPhysicallyContiguous | kIOMemoryUnshared | kIODirectionIn,
		kRingBytes, kPage);
	if (!fDmaBuf || fDmaBuf->prepare(kIODirectionIn) != kIOReturnSuccess) {
		LOG("DMA buffer allocation failed");
		return kIOReturnNoMemory;
	}
	bzero(fDmaBuf->getBytesNoCopy(), kRingBytes);

	fCapBuf = IOBufferMemoryDescriptor::withCapacity(kCapBytes, kIODirectionInOut);
	if (!fCapBuf) {
		LOG("capture ring allocation failed");
		return kIOReturnNoMemory;
	}
	bzero(fCapBuf->getBytesNoCopy(), kCapBytes);

	fWorkLoop = IOWorkLoop::workLoop();
	if (!fWorkLoop)
		return kIOReturnNoResources;
	fTimer = IOTimerEventSource::timerEventSource(this,
		OSMemberFunctionCast(IOTimerEventSource::Action, this, &AMDACP70Mic::timerTick));
	if (!fTimer || fWorkLoop->addEventSource(fTimer) != kIOReturnSuccess) {
		OSSafeReleaseNULL(fTimer);
		return kIOReturnNoResources;
	}
	fTimer->enable();

	fInited = true;
	setProperty("state", "inited");
	return kIOReturnSuccess;
}

// config_pte_for_stream() + config_acp_dma() for DMIC_INSTANCE on ACP 7.x
IOReturn AMDACP70Mic::programPte()
{
	UInt64 pa = fDmaBuf->getPhysicalSegment(0, nullptr, kIOMemoryMapperNone);
	if (!pa)
		return kIOReturnNoMemory;

	wr32(ACPAXI2AXI_ATU_BASE_ADDR_GRP_1, (ACP70_SRAM_PTE_OFFSET + GRP1_OFFSET) | 0x80000000u);
	wr32(ACPAXI2AXI_ATU_PAGE_SIZE_GRP_1, PAGE_SIZE_4K_ENABLE);
	wr32(ACPAXI2AXI_ATU_BASE_ADDR_GRP_2, (ACP70_SRAM_PTE_OFFSET + GRP2_OFFSET) | 0x80000000u);
	wr32(ACPAXI2AXI_ATU_PAGE_SIZE_GRP_2, PAGE_SIZE_4K_ENABLE);
	wr32(ACPAXI2AXI_ATU_BASE_ADDR_GRP_5, ACP70_SRAM_PTE_OFFSET | 0x80000000u);
	wr32(ACPAXI2AXI_ATU_PAGE_SIZE_GRP_5, PAGE_SIZE_4K_ENABLE);
	wr32(ACPAXI2AXI_ATU_CTRL, 1);

	for (UInt32 i = 0; i < kRingBytes / kPage; i++) {
		UInt32 reg = acp70_pte_reg(ACP70_SCRATCH_REG_OFFSET, ACP70_DMIC_PTE_SLOT, i);
		wr32(reg, acp70_pte_lo(pa));
		wr32(reg + 4, acp70_pte_hi(pa));
		pa += kPage;
	}
	return kIOReturnSuccess;
}

// acp_dmic_prepare() (acp-pdm.c:27-58)
IOReturn AMDACP70Mic::ringOnly()
{
	wr32(ACP_WOV_RX_RINGBUFADDR, ACP7X_DMIC_MEM_WINDOW_START);
	wr32(ACP_WOV_RX_RINGBUFSIZE, kRingBytes);
	wr32(ACP_WOV_RX_INTR_WATERMARK_SIZE, kPeriodBytes);
	wr32(ACPAXI2AXI_ATU_CTRL, 1);
	return kIOReturnSuccess;
}

IOReturn AMDACP70Mic::startCapture()
{
	if (fRunning)
		return kIOReturnSuccess;
	IOReturn r = programPte();
	if (r != kIOReturnSuccess)
		return r;
	ringOnly();

	// acp_dmic_prepare(): default PDM clock and gain bits
	wr32(ACP_WOV_CLK_CTRL, PDM_CLK_FREQ_MASK);
	wr32(ACP_WOV_MISC_CTRL, rd32(ACP_WOV_MISC_CTRL) | PDM_MISC_CTRL_MASK);
	// acp_dmic_hwparams(): 2 channels, decimation 64
	wr32(ACP_WOV_PDM_NO_OF_CHANNELS, PDM_CH_MASK_2CH);
	wr32(ACP_WOV_PDM_DECIMATION_FACTOR, PDM_DEC_64);
	// Flush stale FIFO data first (avoids the start-up pop seen on ACP 6.x)
	wr32(ACP_WOV_PDM_FIFO_FLUSH, 1);
	IOSleep(20);

	// acp_dmic_dai_trigger(START) (acp-pdm.c:70-83)
	if (!(rd32(ACP_WOV_PDM_DMA_ENABLE) & DMA_EN_MASK)) {
		wr32(ACP_WOV_PDM_ENABLE, PDM_ENABLE);
		wr32(ACP_WOV_PDM_DMA_ENABLE, PDM_ENABLE);
	}
	if (!pollReg(ACP_WOV_PDM_DMA_ENABLE, DMA_EN_MASK, DMA_EN_MASK, 1000 * 100)) {
		LOG("DMA did not start: PDM_ENABLE=0x%x DMA_ENABLE=0x%x ERR=0x%x",
		    rd32(ACP_WOV_PDM_ENABLE), rd32(ACP_WOV_PDM_DMA_ENABLE),
		    rd32(ACP_WOV_ERROR_STATUS_REGISTER));
		return kIOReturnTimeout;
	}

	fLastLinear = linearNow();
	fWriteBytes = 0;
	fSkipBytes = (UInt64)(48000 / 5) * 8; // drop the first 200 ms
	fRunning = true;
	fTimer->setTimeoutUS(kPollUs);
	LOG("capture running");
	return kIOReturnSuccess;
}

IOReturn AMDACP70Mic::stopCapture()
{
	if (!fRunning)
		return kIOReturnSuccess;
	fRunning = false;
	if (fTimer)
		fTimer->cancelTimeout();
	// acp_dmic_dai_trigger(STOP)
	wr32(ACP_WOV_PDM_ENABLE, PDM_DISABLE);
	wr32(ACP_WOV_PDM_DMA_ENABLE, PDM_DISABLE);
	pollReg(ACP_WOV_PDM_DMA_ENABLE, DMA_EN_MASK, 0, 1000 * 100);
	wr32(ACP_WOV_PDM_FIFO_FLUSH, 1);
	LOG("capture stopped");
	return kIOReturnSuccess;
}

IOReturn AMDACP70Mic::snapshotRing()
{
	if (!fDmaBuf || !fCapBuf)
		return kIOReturnNotReady;
	memcpy(fCapBuf->getBytesNoCopy(), fDmaBuf->getBytesNoCopy(), kRingBytes);
	fWriteBytes = kRingBytes;
	return kIOReturnSuccess;
}

void AMDACP70Mic::timerTick()
{
	if (!fRunning)
		return;
	UInt64 now = linearNow();
	UInt32 n = acp70_new_bytes(fLastLinear, now, kRingBytes);
	if (n) {
		if (fWriteBytes >= fSkipBytes)
			acp70_ring_copy((const uint8_t *)fDmaBuf->getBytesNoCopy(), kRingBytes,
					(uint8_t *)fCapBuf->getBytesNoCopy(), kCapBytes,
					fLastLinear, fWriteBytes, n);
		fWriteBytes += n;
	}
	fLastLinear = now;
	fTimer->setTimeoutUS(kPollUs);
}

void AMDACP70Mic::publishStatus()
{
	setProperty("running", fRunning);
	setProperty("writeBytes", (unsigned long long)fWriteBytes, 64);
	setProperty("linearNow", (unsigned long long)linearNow(), 64);
	setProperty("dmaEnable", (unsigned long long)rd32(ACP_WOV_PDM_DMA_ENABLE), 32);
	setProperty("errorStatus", (unsigned long long)rd32(ACP_WOV_ERROR_STATUS_REGISTER), 32);
	setProperty("ringAddr", (unsigned long long)rd32(ACP_WOV_RX_RINGBUFADDR), 32);
	setProperty("atuCtrl", (unsigned long long)rd32(ACPAXI2AXI_ATU_CTRL), 32);
}

// ---------------------------------------------------------------- user client

bool AMDACP70MicUserClient::start(IOService *provider)
{
	if (!IOUserClient::start(provider))
		return false;
	fProvider = OSDynamicCast(AMDACP70Mic, provider);
	return fProvider != nullptr;
}

void AMDACP70MicUserClient::stop(IOService *provider)
{
	fProvider = nullptr;
	IOUserClient::stop(provider);
}

IOReturn AMDACP70MicUserClient::clientClose()
{
	fProvider = nullptr;
	terminate();
	return kIOReturnSuccess;
}

IOReturn AMDACP70MicUserClient::clientMemoryForType(UInt32 type, IOOptionBits *options,
						     IOMemoryDescriptor **memory)
{
	if (type != 0 || !fProvider)
		return kIOReturnBadArgument;
	IOMemoryDescriptor *buf = fProvider->capBuffer();
	if (!buf)
		return kIOReturnNotReady;
	buf->retain();
	*memory = buf;
	*options = 0;
	return kIOReturnSuccess;
}

IOReturn AMDACP70MicUserClient::externalMethod(uint32_t selector, IOExternalMethodArguments *args,
						IOExternalMethodDispatch *dispatch, OSObject *target,
						void *reference)
{
	if (!fProvider)
		return kIOReturnNotOpen;
	if (selector == kMethodInit)
		return fProvider->initHardware();
	if (selector == kMethodInfo) {
		if (args->scalarOutputCount < 3)
			return kIOReturnBadArgument;
		args->scalarOutput[0] = kRingBytes;
		args->scalarOutput[1] = kCapBytes;
		args->scalarOutput[2] = kPage;
		return kIOReturnSuccess;
	}
	if (!fProvider->isInit())
		return kIOReturnNotReady;

	switch (selector) {
	case kMethodGetStatus: {
		if (args->scalarOutputCount < 4)
			return kIOReturnBadArgument;
		UInt64 wb = fProvider->writeBytes();
		args->scalarOutput[0] = (UInt32)(wb & 0xFFFFFFFFu);
		args->scalarOutput[1] = (UInt32)(wb >> 32);
		args->scalarOutput[2] = fProvider->lastLinear();
		args->scalarOutput[3] = fProvider->dmaEnable();
		fProvider->publishStatus();
		return kIOReturnSuccess;
	}
	case kMethodReset:
		return kIOReturnSuccess;
	case kMethodStart:
		return fProvider->startCapture();
	case kMethodStop:
		return fProvider->stopCapture();
	case kMethodArm:
		return fProvider->programPte();
	case kMethodRing:
		return fProvider->ringOnly();
	case kMethodSnap:
		return fProvider->snapshotRing();
	default:
		return kIOReturnUnsupported;
	}
}
