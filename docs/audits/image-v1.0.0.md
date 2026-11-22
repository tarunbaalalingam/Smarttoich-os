# Supplied v1.0.0 image audit

Audit date: 2026-11-22

## Result

`image/SmartTouch-OS-v1.0.0.img` is structurally an MBR disk image with a FAT32 boot partition and an ext4 root partition, but it is **not ready to flash** and has not been boot-tested.

The read-only validator reported:

- Image size: 8,589,934,592 bytes (8 GiB).
- FAT32 partition: start LBA 16,384; 268,435,456 bytes (256 MiB).
- ext4 partition: start LBA 540,672; 8,313,110,528 bytes.
- ext4 superblock present at the root partition offset.
- Required Pi 4 files missing from FAT: `kernel8.img`, `start4.elf`, and `bcm2711-rpi-4-b.dtb`.
- `cmdline.txt` contains `root=PARTUUID=XXXX-XX2`. The actual root PARTUUID from this image's MBR is `8a895ea7-02`.

The supplied Raspberry Pi OS base image has the expected Pi 4 firmware/kernel files and a matching `root=PARTUUID` value. This points to the custom image-generation step as the failure, not a missing firmware set in the base image.

## Source issue found

`build-final-img.py` defines `cmdline.txt` with the literal placeholder `PARTUUID=XXXX-XX2`. That script must derive the root device from the image instead of writing a placeholder. Its custom FAT32 directory/cluster handling also needs review before using it to rewrite the boot partition. The existing image does not have the same partition offsets as the supplied base image, so copying boot-sector bytes alone is unsafe.

## Integrity

Raw image SHA-256:

`c5cb2f0d8c764bc5f52d7f92d58c2a55777f4ecad4f2b12d4b784cb850bf9154`

A zstd-compressed audit copy is available locally as `image/SmartTouch-OS-v1.0.0.img.zst` (103,806,633 bytes). Its SHA-256 is:

`b8fd091eb98d5e42e1bb9f7b34b0cced321b00bd668dd07dab78c36b698463e2`

The zstd frame integrity check passed. The compressed copy is a preservation copy of the same non-bootable image, not a fixed image or release candidate.

## Recheck

Run the read-only validator against either the supplied custom image or a newly built image:

```powershell
python tools/validate-image.py image/SmartTouch-OS-v1.0.0.img
```

The supplied image should fail until the Pi firmware files are present and `cmdline.txt` points to the correct root filesystem. Structural checks cannot replace a boot test on a Raspberry Pi 4 with the target display, USB IR touch frame, and SSD.

