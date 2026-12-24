# ACPI

What the laptop's DSDT contains and the two SSDTs the build adds.

## Dump the DSDT

```bash
sudo cp /sys/firmware/acpi/tables/DSDT .
iasl -d DSDT        # writes DSDT.dsl
```

`build-usb.sh` does the same on every build (one password prompt through `PRIV_CMD`) and warns if the paths below have changed, for example after a BIOS update. Dump the tables from a Linux session started **without** OpenCore, or you read OpenCore's injected tables mixed with the firmware's.

## What the DSDT shows

| Thing | Found at | Why it matters |
| --- | --- | --- |
| Embedded controller | `\_SB.PCI0.LPC0.EC0` (`PNP0C09`) | macOS wants a device named `EC`; the real `EC0` must stay enabled, so a dummy `EC` is added |
| CPUs | `\_SB.PLTF.C000` … `C007`, `Device` with `_HID "ACPI0007"` | macOS only understands `Processor()` objects |
| Touchpad | `\_SB.I2CA.TPD0`, `ELAN06FA` | enabled when `TPOS >= 0x60`; `TPOS` is a fixed `0x80`, so no `_OSI`/XOSI patch is needed |
| I²C controllers | `\_SB.I2CA` … `I2CD`, `AMDI0010` | used by VoodooI2C |
| GPIO | `\_SB.GPIO`, `AMDI0030` | not supported by VoodooGPIO for interrupts, hence polling mode |
| Keyboard | `PNP0303` | standard PS/2 |

## SSDT-EC-USBX

Source: [`acpi/SSDT-EC-USBX.dsl`](../../acpi/SSDT-EC-USBX.dsl).

- Adds a dummy `\_SB.PCI0.LPC0.EC`, visible to macOS only.
- Adds `\_SB.USBX` with USB port power values, as Dortania's laptop SSDT-EC-USBX does, wrapped in `If (!CondRefOf (\_SB.USBX))` so it cannot collide with another table.

## SSDT-CPUR

Source: [`acpi/SSDT-CPUR.dsl`](../../acpi/SSDT-CPUR.dsl).

Adds `Processor (CP00 … CP07)` under `\_SB`, present only when `_OSI ("Darwin")`, so Linux and Windows keep the firmware's `ACPI0007` devices. The script counts the `ACPI0007` devices in the DSDT, so the CPU count adjusts automatically. `iasl` warns that `Processor()` is a legacy keyword; that is intended and silenced.

## See also

- [OpenCore config](04-opencore-config.md)

---

← [Hardware specs](05-hardware-specs.md) · [Index](../README.md) · [Repository layout](07-repository-layout.md) →
