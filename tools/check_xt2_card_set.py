"""Read-only integrity check for the 2026-12-31 experimental X-T2 4.41 card set."""
import argparse
import hashlib
from pathlib import Path
import struct
import zlib

TRIAL = '4e9700e9c69f44f159188f72c6d2d9aa914853cbd6f54afc7950dcfa7938dcf9'
EVERYDAY = '4f0d042909100c929c0146e23a1680093cb2a21385649b6e4ca171ffab261379'
SYSTEM = 'b1e52216d083b43b430b2abcb880ebf72ca055c0ff9623d23bc03bddcb539351'
MODES = {'trial': TRIAL, 'everyday': EVERYDAY, 'daily': EVERYDAY}
SERVICE = {'BACKUP.TXT', 'CHECK.TXT', 'RESCUE.TXT', 'INSTALL.TXT', 'REMOVE.TXT',
           'RESULT.TXT', 'FLASH1.BIN', 'FLASH2.BIN'}


def digest(data):
    return hashlib.sha256(data).hexdigest()


def validate(folder, mode):
    """Check selected mode against a fixed reference, independently of the manifest."""
    if mode not in MODES or folder.is_symlink() or not folder.is_dir():
        raise ValueError('Specify a card root and one supported mode')
    entries = {}
    for entry in folder.iterdir():
        name = entry.name.upper()
        if name in entries or entry.is_symlink():
            raise ValueError('Ambiguous name or symbolic link')
        if name in SERVICE or (name.startswith('FWUP') and name.endswith('.DAT')):
            raise ValueError('Service files or camera update present')
        entries[name] = entry

    def read(name, size):
        path = entries.get(name.upper())
        if not path or not path.is_file() or path.stat().st_size != size:
            raise ValueError('Missing file or unexpected size for ' + name)
        with path.open('rb') as stream:
            data = stream.read(size + 1)
        if len(data) != size:
            raise ValueError('File changed during read')
        return data

    boot = read('ffboot.bin', 262144)
    system = read('ffsys.bin', 2048)
    if digest(boot) != MODES[mode] or digest(system) != SYSTEM:
        raise ValueError('Image mismatch for ' + mode)
    files = {'ffboot.bin': boot, 'ffsys.bin': system}
    if mode == 'daily':
        marker = read('FFAUTO.BIN', 16)
        if struct.unpack('<4sIII', marker) != (b'FMAS', 1, len(boot), zlib.crc32(boot)):
            raise ValueError('Marker mismatch')
        files['FFAUTO.BIN'] = marker
    elif 'FFAUTO.BIN' in entries:
        raise ValueError('Unexpected automatic start marker')
    expected = ''.join(f'{digest(data)}  {name}\n' for name, data in sorted(files.items()))
    if read('SHA256SUMS', len(expected)) != expected.encode('ascii'):
        raise ValueError('Manifest mismatch')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('mode', choices=MODES)
    parser.add_argument('folder', type=Path)
    args = parser.parse_args()
    try:
        validate(args.folder, args.mode)
    except (ValueError, OSError) as exc:
        parser.exit(1, f'STOP: {exc}\n')
    print(f'{args.mode} files match. Camera and boot state remain unverified.')
