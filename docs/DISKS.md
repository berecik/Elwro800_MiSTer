# Making your own CP/J disks

[Po polsku](DISKS.pl.md) · [Back to the README](../README.md)

The core uses DSK images (extended CPC DSK) of 720 KB: 80 tracks, 2 sides, 9 sectors of 512 bytes. The programs below need only
Python 3 and run on a PC.

**A disk from a folder:**

    python3 tools/make_disk.py "CP-J 2.23 - system i narzedzia.dsk" my_folder my_disk.dsk

- The first file is a template: the disk layout and the system tracks come from it, but its files are not copied. A disk made from the
  system disk therefore also starts CP/J.
- File names must fit 8.3. There is room for 256 directory entries and about 700 KB.

**Listing a disk, and copying its files to a folder:**

    python3 tools/cpj.py disk.dsk
    python3 tools/cpj.py disk.dsk folder

**A raw image (737,280 bytes) to DSK:**

    python3 tools/img2dsk.py disk.img disk.dsk

To exchange files without disk images, use the [SD card folders](JUNET.md).
CP/M programs work if they need no more than the memory CP/J leaves them and either ordinary text output or a terminal type
supported by CP/J.
