#!/usr/bin/env python3
"""Operator-only, bounded import of two explicitly selected CatAI headers."""
import argparse
import hashlib
import os
from pathlib import Path
import re
import secrets
import stat
import subprocess
import tempfile

ALLOWED = ('include/catai/Comfort.hpp', 'include/catai/Profile.hpp')
CAP = 65536
SANDBOX = 'catai-dev'
ROOT = Path(__file__).resolve().parent.parent


def snapshot(root, name):
    if name not in ALLOWED:
        raise ValueError('File not on the initial CatAI import allowlist')
    flags = os.O_RDONLY | os.O_NOFOLLOW | os.O_DIRECTORY
    fd = os.open(root, flags)
    try:
        parts = name.split('/')
        for part in parts[:-1]:
            nxt = os.open(part, flags, dir_fd=fd)
            os.close(fd)
            fd = nxt
        src = os.open(parts[-1], os.O_RDONLY | os.O_NOFOLLOW | os.O_NONBLOCK, dir_fd=fd)
        with os.fdopen(src, 'rb') as f:
            info = os.fstat(f.fileno())
            if not stat.S_ISREG(info.st_mode) or info.st_nlink != 1 or info.st_size > CAP:
                raise ValueError('Only regular single-link files up to 64 KiB are permitted')
            data = f.read(CAP + 1)
            if len(data) > CAP or not data or any(c < 32 and c not in (9, 10, 13) or c == 127 for c in data):
                raise ValueError('Empty, oversized or non-text file denied')
            data.decode('utf-8', errors='strict')
            return data
    finally:
        os.close(fd)


def runner(args):
    binary = next((p for p in ('/opt/homebrew/bin/openshell', '/usr/local/bin/openshell') if os.access(p, os.X_OK)), None)
    if binary is None:
        raise RuntimeError('OpenShell executable not found in approved installation locations')
    result = subprocess.run([binary, *args], stdin=subprocess.DEVNULL,
                            stdout=subprocess.PIPE, stderr=subprocess.PIPE,
                            timeout=25, check=False)
    if result.returncode or len(result.stdout) > 65536 or len(result.stderr) > 65536:
        raise RuntimeError('OpenShell operation failed or returned oversized output; remote cleanup unverified')
    return result.stdout.decode('utf-8', errors='strict')


def remote(run, *args):
    return run(['sandbox', 'exec', '-n', SANDBOX, '--timeout', '15', '--no-tty', '--', *args])


def transfer(files, run=runner):
    # Fresh private directory; never overwrite an existing import.
    dest = '/sandbox/catai-import-' + secrets.token_hex(12)
    print('Remote snapshot path:', dest, flush=True)
    try:
        remote(run, '/bin/mkdir', '-m', '700', '--', dest)
        remote(run, '/bin/mkdir', '-p', '--', dest + '/include/catai')
        with tempfile.TemporaryDirectory(prefix='catai-import-') as temp:
            for name, data in files.items():
                if name not in ALLOWED:
                    raise ValueError('Unexpected file')
                local = Path(temp) / Path(name).name
                with local.open('xb') as f:
                    f.write(data)
                local.chmod(0o600)
                target = dest + '/' + name
                run(['sandbox', 'upload', SANDBOX, str(local), target, '--no-git-ignore'])
                digest = hashlib.sha256(data).hexdigest()
                out = remote(run, '/usr/bin/sha256sum', '--', target)
                if not re.fullmatch(re.escape(digest + '  ' + target) + r'\n?', out):
                    raise RuntimeError('Remote checksum mismatch')
    except Exception:
        print('[CatAI: ERROR] Import not accepted. Partial remote data may remain at ' + dest, flush=True)
        raise
    print('[CatAI: SUCCESS] Uploaded and checksum-verified selected snapshot: ' + dest)
    return dest


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('files', nargs='+', choices=ALLOWED)
    args = parser.parse_args()
    try:
        if len(args.files) != len(set(args.files)) or len(args.files) > 2:
            raise ValueError('Select one or two distinct headers')
        files = {name: snapshot(ROOT, name) for name in args.files}
        print('Review these exact snapshots (no other files will be transferred):')
        for name, data in files.items():
            print(f'{name}: {len(data)} bytes | SHA256 {hashlib.sha256(data).hexdigest()}')
        print('Check that openshell status shows the authenticated local gateway and catai-dev has the reviewed restrictive policy. Only non-confidential CatAI headers are intended.')
        if input('Type IMPORT to approve: ') != 'IMPORT':
            print('Cancelled; no upload performed.')
            return 1
        transfer(files)
        return 0
    except (OSError, ValueError, RuntimeError, subprocess.SubprocessError, EOFError) as exc:
        print('[CatAI: ERROR]', exc)
        return 1


if __name__ == '__main__':
    raise SystemExit(main())
