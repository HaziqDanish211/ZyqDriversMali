#!/usr/bin/env python3
"""Package a stripped driver as an .adpkg.zip containing meta.json and libvulkan_panfrost.so.

usage: package.py <stripped libvulkan_panfrost.so> <output dir>
"""
import json
import os
import re
import subprocess
import sys
import zipfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
MAX_META_BYTES = 60 * 1024


def git(*args):
    try:
        run = lambda *a: subprocess.run(['git', '-C', ROOT, *a], capture_output=True, text=True,
                                        check=True).stdout.strip()
        # Only this repository's history, never an enclosing one.
        if os.path.normcase(os.path.abspath(run('rev-parse', '--show-toplevel'))) != os.path.normcase(ROOT):
            return ''
        return run(*args)
    except (OSError, subprocess.CalledProcessError):
        return ''


def unstripped_sections(path):
    """Names of symbol-table and debug sections left in an ELF64 little-endian file."""
    data = open(path, 'rb').read()
    if data[:4] != b'\x7fELF' or data[4] != 2 or data[5] != 1:
        sys.exit('error: %s is not a 64-bit little-endian ELF file' % path)
    shoff = int.from_bytes(data[0x28:0x30], 'little')
    shentsize = int.from_bytes(data[0x3a:0x3c], 'little')
    shnum = int.from_bytes(data[0x3c:0x3e], 'little')
    shstrndx = int.from_bytes(data[0x3e:0x40], 'little')
    sections = [data[shoff + i * shentsize:shoff + (i + 1) * shentsize] for i in range(shnum)]
    strtab = sections[shstrndx]
    str_off = int.from_bytes(strtab[0x18:0x20], 'little')
    names = []
    for s in sections:
        name_off = str_off + int.from_bytes(s[0:4], 'little')
        names.append(data[name_off:data.index(b'\0', name_off)].decode('ascii', 'replace'))
    return [n for n in names if n == '.symtab' or n.startswith('.debug')]

def license_documents():
    paths = [
        os.path.join(ROOT, 'LICENSE'),
        os.path.join(ROOT, 'android', 'NOTICE.txt'),
        os.path.join(ROOT, 'THIRD_PARTY_NOTICES.md'),
        os.path.join(ROOT, '..', 'LICENSE'),
    ]
    for dirname in ('LICENSES', 'licenses'):
        license_root = os.path.join(ROOT, dirname)
        if os.path.isdir(license_root):
            for current, dirs, files in os.walk(license_root):
                dirs.sort()
                paths.extend(os.path.join(current, name) for name in sorted(files))

    documents = []
    seen = set()
    for path in paths:
        path = os.path.abspath(path)
        if path in seen or not os.path.isfile(path):
            continue
        seen.add(path)
        with open(path, encoding='utf-8') as license_file:
            text = license_file.read()
        documents.append({
            'path': os.path.relpath(path, ROOT),
            'text': text,
        })
    return documents


def license_bundle(documents):
    sections = []
    for document in documents:
        sections.extend((
            '=' * 78,
            document['path'],
            '=' * 78,
            document['text'].rstrip(),
            '',
        ))
    return '\n'.join(sections)


def main():
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    lib, out_dir = sys.argv[1], sys.argv[2]

    leftovers = unstripped_sections(lib)
    if leftovers:
        sys.exit('error: %s is not stripped (%s); run llvm-strip first' % (lib, ', '.join(leftovers[:4])))

    source_commit = os.environ.get('MESA_SOURCE_COMMIT')
    support_tag = os.environ.get('KBASE_PATCH_TAG')
    support_commit = os.environ.get('KBASE_PATCH_COMMIT')
    patch_series_id = os.environ.get('PATCH_SERIES_ID')
    profile = os.environ.get('KBASE_PROFILE')
    ndk_revision = os.environ.get('ANDROID_NDK_REVISION')
    api_level = os.environ.get('ANDROID_API_LEVEL')
    if not all((source_commit, support_tag, support_commit, patch_series_id,
                profile, ndk_revision, api_level)):
        sys.exit('error: missing pinned source/toolchain metadata in environment')

    mesa_version = open(os.path.join(ROOT, 'VERSION')).read().strip()
    header = open(os.path.join(ROOT, 'include', 'vulkan', 'vulkan_core.h')).read()
    api = re.search(r'VK_HEADER_VERSION_COMPLETE VK_MAKE_API_VERSION\(0, (\d+), (\d+), VK_HEADER_VERSION\)', header)
    patch = re.search(r'#define VK_HEADER_VERSION (\d+)', header)
    # The headers say 1.4; PanVK reports 1.4 on Valhall and most Bifrost GPUs, but 1.3 on
    # Bifrost GPUs with fewer than 8 colour attachments (G71). The package states what every
    # supported GPU gets.
    vulkan = 'Vulkan 1.3.%s' % patch.group(1)

    commit = git('rev-parse', '--short', 'HEAD')
    count = git('rev-list', '--count', 'HEAD') or '1'
    suffix = '-' + commit if commit else ''

    documents = license_documents()
    meta = {
        'schemaVersion': 1,
        # Launchers (Winlator, Bannerlator) install a driver into a directory named after this:
        # no path separators, or the install is left behind as "tmp".
        'name': 'Ziquや PanVK Mali Bifrost and Valhall (kbase) (Mesa %s%s)' %
                (mesa_version, suffix),
        'description': 'Ziquや community build of PanVK for Mali Bifrost and Valhall GPUs on '
                       'the stock Arm kbase kernel driver, based on Mesa %s and '
                       'panvk-kbase-v0.1.0-rc4.' % mesa_version,
        'author': 'Ziquや',
        'packageVersion': count,
        'vendor': 'Mesa',
        'driverVersion': vulkan,
        'minApi': 29,
        'libraryName': 'libvulkan_panfrost.so',
        'sourceCommit': source_commit,
        'kbasePatchTag': support_tag,
        'kbasePatchCommit': support_commit,
        'patchSeriesId': patch_series_id,
        'profile': profile,
        'abi': 'android-aarch64-bionic',
        'androidNdk': ndk_revision,
        'androidApi': int(api_level),
    }
    meta_json = json.dumps(meta, indent=2) + '\n'
    if len(meta_json.encode('utf-8')) > MAX_META_BYTES:
        sys.exit('error: meta.json exceeds the 60 KiB Android driver package limit')

    os.makedirs(out_dir, exist_ok=True)
    zip_path = os.path.join(out_dir, 'mali-panvk-%s%s.adpkg.zip' % (mesa_version, suffix))
    with zipfile.ZipFile(zip_path, 'w', zipfile.ZIP_DEFLATED) as z:
        z.writestr('meta.json', meta_json)
        z.write(lib, 'libvulkan_panfrost.so')
        z.writestr('LICENSES.txt', license_bundle(documents))
    print('packaged %s (%s, %.1f MB)' % (zip_path, vulkan, os.path.getsize(zip_path) / 1e6))


if __name__ == '__main__':
    main()
