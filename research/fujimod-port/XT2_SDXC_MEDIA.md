# X-T2 SDXC media selection on macOS

The [read-only rules](../../tools/xt2_sdxc_policy.py) separate a computer's drive size filter from a camera's boot path. They accept diskutil property lists already obtained by the caller and perform no device I/O. Use mac_layout for candidate identification, then accepts for the intended card role. Pass confirmed=True only after verifying installation and normal-start checks on the target camera. This code cannot establish that state.

Fujifilm lists [64 to 256 GB SDXC support](https://www.fujifilm-x.com/global/support/compatibility/cameras/x-t2/) for stock operation. For this integration we considered 64 and 128 GB. The original November card was a full-size 128 GB MBR volume with FAT32 and 32 KiB clusters. Its owner reported manual startup and menu operation. Capture was untested.

| Stage | Filesystem admitted by this integration |
| --- | --- |
| Manual trial, manual everyday and service cards | FAT32 |
| Daily after automatic start and normal-start checks | FAT32 or exFAT on 64/128 GB media |

The manual ROM path and the [optional automatic reader](https://github.com/henrikx/fujifilm-x-t2-cfw/blob/720c8ed0f6a4ca834cd60402aeb7cc29cdc5ac7e/docs/sd-start.md) have different filesystem support. Changing automatic start writes internal flash. Recovery is unproven. Do not reformat a working FAT32 boot card in the camera. A normal SDXC format can replace FAT32 with exFAT.

The new macOS filter checks removable media, one MBR partition, sector size and capacity. These properties alone cannot identify a camera card. Preserve the user's explicit device selection, JPEG and firmware checks, foreign-file protections and readback.

## Test coverage

Mock macOS metadata covered both capacities and filesystems, 80 combinations of role and confirmation, and nine excluded layouts. A host test compiled the upstream filesystem reader with simulated sector reads, native-width destination pointers and a host CRC routine. It loaded identical application bytes from eight sparse layouts, with linear and fragmented files for each capacity and filesystem, and rejected an invalid marker on each. A virtual camera exercised the guided workflow with two simulated capacities and a switch to exFAT for Daily.

No real controller, ROM boot, hardware timing, formatting, camera flash write or image capture was tested in this work. On a real card, verify that the stock camera can take and play back a JPEG before trying the manual build. Stop on a card error.
