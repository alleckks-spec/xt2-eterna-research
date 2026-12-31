"""Read-only SDXC media selection rules for the X-T2 card helper on macOS."""
SMALL = 33_000_000_000
SDXC = ((55_000_000_000, 69_000_000_000), (110_000_000_000, 138_000_000_000))


def size_class(size):
    for category, (low, high) in zip((64, 128), SDXC):
        if low <= size <= high:
            return category
    return 32 if 0 < size <= SMALL else None


def mac_layout(disk, whole, part):
    """Use diskutil plist values. Fail closed for ambiguous large media."""
    size = int(whole.get('Size') or whole.get('TotalSize') or 0)
    volume = int(part.get('Size') or part.get('TotalSize') or 0)
    if not (whole.get('RemovableMedia') or whole.get('Removable')):
        return False
    if (whole.get('VirtualOrPhysical') == 'Virtual' or whole.get('SystemImage')
            or whole.get('BusProtocol') == 'Disk Image' or not size_class(size)):
        return False
    if size <= SMALL:
        return True
    parts = disk.get('Partitions', [])
    if len(parts) != 1 or disk.get('Content') != 'FDisk_partition_scheme':
        return False
    if not (size * 0.95 <= volume <= size and size_class(volume) == size_class(size)):
        return False
    if (whole.get('DeviceBlockSize') != 512 or whole.get('WritableMedia') is False
            or whole.get('ReadOnlyMedia') or part.get('ReadOnlyVolume')):
        return False
    if part.get('FilesystemType', '').lower() not in ('msdos', 'exfat'):
        return False
    key = disk['DeviceIdentifier']
    return (whole.get('DeviceNode') == '/dev/' + key
            and parts[0].get('DeviceIdentifier') == key + 's1'
            and part.get('DeviceNode') == '/dev/' + key + 's1'
            and part.get('ParentWholeDisk', key) == key)


def accepts(size, filesystem, role, confirmed=False):
    """Only Daily may use exFAT, with a previously confirmed automatic start."""
    if not size_class(size):
        return False
    if filesystem == 'FAT32':
        return True
    return (filesystem == 'EXFAT' and size > SMALL and role == 'daily'
            and confirmed is True)
