# Consulted specifications

DeviceTree Specification **v0.4**, official tag commit
`112f53cc57e5931f1503dfcaa1644caf15362c30`:
https://github.com/devicetree-org/devicetree-specification/tree/v0.4
and https://www.devicetree.org/specifications/.

- Chapter2: node/property naming, primitive types, compatible/status/phandle,
  address/size cells, reg/ranges and interrupt-parent/specifiers.
- Chapter3: aliases and standard nodes.
- Chapter5 §§5.2–5.6: header, reservation/structure/strings blocks and alignment.

The retained chapter2 and5 excerpts are unmodified Apache-2.0 upstream sources;
see DTSpec-LICENSE and DTSpec-NOTICE. Bytewise reads accept unaligned host views
as an extension; boot blobs should still be8-byte aligned.

`bindings.json` records retrieved URLs and SHA-256 hashes for clock/GPIO/DMA
binding references. Provider arguments follow each provider's #*-cells count and
remain opaque. This library is not a dt-schema validator.

## Local hardware manuals

`vendor-sha256.json` pins the consulted PDF copies retained under ignored
`vendor/`. Redistributable source packages contain hashes, not vendor PDFs.

| Document | Sections used |
|---|---|
| ST RM0033 rev10 | §2 memory map; §32.6.1 DBGMCU ID; §32.14 DWT/trace |
| ST RM0090 | §2 SRAM map; DBGMCU device-ID and core debug registers |
| ST RM0433 rev9 | AXI SRAM map; debug infrastructure DWT control/cycle count and lock registers |
| ST PM0214, PM0253 rev6 | Cortex-M system registers, exception masking, stack alignment, cache/MPU behavior |
| ST ES0005 rev11 | Cortex-M3 limitations; interrupt-sensitive errata avoided by masked IRQs |
| ST ES0182 rev19 | F407 revision2 identification and applicable core/system errata |
| ST ES0392 rev16 | Core/cache limitations and §2.2.10 AXI SRAM read workaround; tested die0x2003 is the later revision |
| ST F207/F407/H743 datasheets | Core family and embedded RAM capacity |
| AMD UG585 | §3.2.8 PMU; §4 address map; §8 timers; DDR and CPU/debug chapters |
| AMD EN247 | Zynq-7000 production silicon errata |

Qualification does not change clock trees, peripheral drivers, Ethernet, flash,
SD or USB. Cortex-M test code runs with interrupts masked and reset-state caches;
A9 qualification uses preinitialized DDR with MMU/L1 caches disabled and PMU
cycle counting. It restarts the pre-existing DDR boot image afterward; it does
not preserve the prior application's live execution state. ZedBoard native USB
is never enabled or reconnected.
