# flasher

A minimal CLI tool to write bootable images to block devices on Linux.

## Build

```sh
make
```

## Install

```sh
sudo make install
```

Installs to `/usr/local/bin/flasher` by default.  
Override with `PREFIX=/custom/path sudo make install`.

## Usage

```
flasher <command> [options]

COMMANDS
  list                         List available block devices
  write <image> <device>       Write image to device
    --force, -f                Skip confirmation prompt
  version                      Print version
  help                         Show help
```

## Examples

```sh
# List all block devices
flasher list

# Flash an ISO (prompts for confirmation)
sudo flasher write ubuntu.iso /dev/sdb

# Flash without prompt
sudo flasher write --force arch.iso /dev/sdc
```

## Notes

- `write` requires root privileges to open a block device for writing.
- The tool refuses to write to a mounted device.
- Progress is reported in real time with speed in MB/s.

## Uninstall

```sh
sudo make uninstall
```
