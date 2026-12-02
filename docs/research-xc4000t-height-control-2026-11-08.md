# XC4000T2: height-following ownership

Verified: 2026-11-08. Scope: nozzle-to-workpiece standoff / Z following, distinct from optical focus adjustment.

**Answer:** At the system level, height following belongs to the EDM3000 / EDS3000 realtime subsystem. IPC-E4000 provides the operator interface. The available manuals do not establish which processor executes every part of the height-control algorithm; claiming that the whole loop runs on the EDM3000 CPU would exceed the evidence.

## Confirmed evidence

| Component / mode | Manufacturer evidence |
|---|---|
| EDM3000 | Motion-control core with a LAN connection to the upper PC and a separate EtherCAT interface for drives/EDS boards. |
| EDS3000 | Dedicated height-sensor input receives capacitance-amplifier output and conditions it for CPU processing. The manual does not identify that CPU precisely or locate the entire control algorithm. |
| EtherCAT Z drive | XC4000T2 commissioning manual §1.2.1 specifies speed control. |
| Pulse-connected Z drive | §1.2.2 specifies position control; the board supplies the drive interface. |
| HMI | Operating manual §2.8 exposes calibration, follow settings, lift behavior and delay diagnostics. Seeing these controls in the HMI does not locate the realtime algorithm there. |

Primary sources: [XC4000T2 commissioning manual](https://www.empower.cn/uploads/upload/20250522/XC4000T%202.0%E7%AE%A1%E5%88%87%E8%B0%83%E8%AF%95%E6%89%8B%E5%86%8C.pdf), [current official operating manual](https://file.empower.cn/ebook/XC4000T2.0-zh.pdf).

An independent description of the **same EDS3000 board** in the [XC3000S V1.4 commissioning manual](https://www.empower.cn/uploads/upload/20251103/XC3000S%E7%B3%BB%E5%88%97%E6%BF%80%E5%85%89%E5%88%87%E5%89%B2%E7%B3%BB%E7%BB%9F%E8%B0%83%E8%AF%95%E6%89%8B%E5%86%8CV1.4.pdf), §2.3/2.3.8, corroborates its EtherCAT-slave and sensor-interface roles. This does not transfer another model's realtime PC or firmware to XC4000T2.

## Functional interpretation

```mermaid
flowchart TD
  H["IPC-E4000: HMI / configuration"] -->|"LAN: settings and commands"| M["EDM3000: realtime motion master"]
  N["Nozzle / workpiece capacitance"] --> A["Capacitance amplifier, e.g. TTA"]
  A --> S["EDS3000: height-sensor interface"]
  M <-->|EtherCAT| S
  M <-->|"EtherCAT: bus-mode axis control"| D["Z servo drive"]
  D --> Z["Z mechanics / nozzle standoff"]
  Z -. "changes measured gap" .-> N
```

This is a functional explanation of the documented bus configuration, not a firmware task diagram or wiring instruction. It intentionally does not assign the entire height algorithm to a processor. An EDS-computed correction forwarded by the master and a master-computed correction cannot be distinguished from these wiring diagrams alone. In pulse mode, the drive command path instead passes through the board's pulse interface.

For a controller design, separate supervisory setpoints, height measurement/processing, realtime Z correction and servo execution. The critical open question is where the height error becomes the Z command, including ownership across home/jog/follow/lift modes. A general motion-control period is not proof of height-sampling rate or loop bandwidth. Firmware/task documentation, signal/PDO semantics and manufacturer confirmation would be needed to settle the internal split.

## Visual evidence and limits

The local `raytools/XC4000T2.0-zh-ts.pdf` was rendered using Windows.Data.Pdf; three complete pages were visually inspected:

- [PDF page 12 / printed 10: bus topology](../debug_output/xc4000t-height-p12.png).
- [PDF page 13 / printed 11: pulse topology](../debug_output/xc4000t-height-p13.png).
- [PDF page 25 / printed 23: height-sensor input](../debug_output/xc4000t-height-p25.png).

Local and online editions have different pagination; use section headings when cross-checking. The sensor connector is specialized: its electrical/protocol details must not be assumed equivalent to a generic analog input. The drawings also separate focus adjustment from height tracking.

This finding does not prove a separate QC300 is required, that a generic EtherCAT terminal can replace EDS3000, or that the project's LinuxCNC configuration already implements height following. No hardware was connected or operated.
