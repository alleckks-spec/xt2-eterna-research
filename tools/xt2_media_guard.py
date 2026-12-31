"""Conservative local media checks. A volume identifier is not hardware identity."""
MAX_CHECK_MS = 2300


def enough_margin(milliseconds):
    return type(milliseconds) is int and 0 < milliseconds <= MAX_CHECK_MS


def identity(serial, size, filesystem):
    uuid = (serial or '').strip().upper()
    if not uuid.replace('-', '').strip('0') or size <= 0 or not filesystem:
        return None
    return [uuid, size, filesystem.upper()]


def different(left, right):
    return bool(left and right and left[0] != right[0])


def is_photo(name):
    key = name.upper()
    return key.startswith('DCIM/') and key.endswith('.JPG')


def inventory(names, digest):
    prior = {n.upper(): digest(n) for n in names if is_photo(n)}
    if None in prior.values():
        raise ValueError('Unreadable image')
    return prior


def fresh(prior, name, checksum):
    return (is_photo(name) and name.upper() not in prior
            and bool(checksum) and checksum not in prior.values())
