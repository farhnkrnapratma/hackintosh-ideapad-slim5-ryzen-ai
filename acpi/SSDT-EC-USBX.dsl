DefinitionBlock ("", "SSDT", 2, "HACK", "ECUSBX", 0x00001000)
{
    External (_SB_.PCI0.LPC0, DeviceObj)
    External (_SB_.USBX, DeviceObj)
    Scope (\_SB.PCI0.LPC0)
    {
        Device (EC)
        {
            Name (_HID, "ACID0001")
            Method (_STA, 0, NotSerialized)
            {
                If (_OSI ("Darwin")) { Return (0x0F) }
                Return (Zero)
            }
        }
    }
    If (!CondRefOf (\_SB.USBX))
    {
        Scope (\_SB)
        {
            Device (USBX)
            {
                Name (_ADR, Zero)
                Method (_DSM, 4, NotSerialized)
                {
                    If ((Arg2 == Zero)) { Return (Buffer (One) { 0x03 }) }
                    Return (Package (0x08)
                    {
                        "kUSBSleepPowerSupply", 0x13EC,
                        "kUSBSleepPortCurrentLimit", 0x0834,
                        "kUSBWakePowerSupply", 0x13EC,
                        "kUSBWakePortCurrentLimit", 0x0834
                    })
                }
                Method (_STA, 0, NotSerialized)
                {
                    If (_OSI ("Darwin")) { Return (0x0F) }
                    Return (Zero)
                }
            }
        }
    }
}
