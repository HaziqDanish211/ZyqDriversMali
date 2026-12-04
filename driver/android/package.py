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

def license_documents(source_root):
    paths = [
        os.path.join(ROOT, 'LICENSE'),
        os.path.join(ROOT, 'android', 'NOTICE.txt'),
        os.path.join(ROOT, 'THIRD_PARTY_NOTICES.md'),
        os.path.join(ROOT, '..', 'LICENSE'),
    ]
    for dirname in ('LICENSES',):
        license_root = os.path.join(ROOT, dirname)
        if os.path.isdir(license_root):
            for current, dirs, files in os.walk(license_root):
                dirs.sort()
                paths.extend(os.path.join(current, name) for name in sorted(files))
    for dirname in ('LICENSES', 'licenses'):
        license_root = os.path.join(source_root, dirname)
        if os.path.isdir(license_root):
            for current, dirs, files in os.walk(license_root):
                dirs.sort()
                paths.extend(os.path.join(current, name) for name in sorted(files))

    documents = []
    seen = set()
    project_license = os.path.abspath(os.path.join(ROOT, '..', 'LICENSE'))
    for path in paths:
        path = os.path.abspath(path)
        if path in seen or not os.path.isfile(path):
            continue
        seen.add(path)
        with open(path, encoding='utf-8') as license_file:
            text = license_file.read()
        if path == project_license:
            display_path = 'PROJECT/LICENSE'
        elif os.path.commonpath((path, os.path.abspath(source_root))) == os.path.abspath(source_root):
            display_path = os.path.join(
                'Mesa',
                os.path.relpath(path, os.path.abspath(source_root)),
            )
        else:
            display_path = os.path.relpath(path, ROOT)
        documents.append({
            'path': display_path,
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

    source_root = os.environ.get('MESA_SOURCE_DIR')
    source_commit = os.environ.get('MESA_SOURCE_COMMIT')
    source_tree = os.environ.get('MESA_SOURCE_TREE')
    patch_stack_id = os.environ.get('PATCH_STACK_ID')
    patch_stack_source_commit = os.environ.get('PATCH_STACK_SOURCE_COMMIT')
    port_patch_sha256 = os.environ.get('PATCH_STACK_SHA256')
    profile = os.environ.get('KBASE_PROFILE')
    ndk_revision = os.environ.get('ANDROID_NDK_REVISION')
    api_level = os.environ.get('ANDROID_API_LEVEL')
    if not all((source_root, source_commit, source_tree, patch_stack_id,
                patch_stack_source_commit, port_patch_sha256, profile,
                ndk_revision, api_level)):
        sys.exit('error: missing pinned source/toolchain metadata in environment')
    if not os.path.isdir(source_root):
        sys.exit('error: MESA_SOURCE_DIR is not a Mesa source checkout')
    if not re.fullmatch(r'[0-9a-f]{40}', source_commit):
        sys.exit('error: Mesa source commit must be a full lowercase Git SHA')
    if not re.fullmatch(r'[0-9a-f]{40}', source_tree):
        sys.exit('error: Mesa source tree must be a full lowercase Git tree SHA')
    if not re.fullmatch(r'[0-9a-f]{40}', patch_stack_source_commit):
        sys.exit('error: patch stack source commit must be a full lowercase Git SHA')
    if not re.fullmatch(r'sha256:[0-9a-f]{64}', port_patch_sha256):
        sys.exit('error: patch stack SHA-256 must use sha256:<64 lowercase hex digits>')

    mesa_version = open(os.path.join(source_root, 'VERSION')).read().strip()
    header = open(os.path.join(source_root, 'include', 'vulkan', 'vulkan_core.h')).read()
    api = re.search(r'VK_HEADER_VERSION_COMPLETE VK_MAKE_API_VERSION\(0, (\d+), (\d+), VK_HEADER_VERSION\)', header)
    patch = re.search(r'#define VK_HEADER_VERSION (\d+)', header)
    # The G57 v9 JM port reports Vulkan 1.3.
    vulkan = 'Vulkan 1.3.%s' % patch.group(1)

    commit = git('rev-parse', '--short', 'HEAD')
    count = git('rev-list', '--count', 'HEAD') or '1'
    suffix = '-' + commit if commit else ''

    documents = license_documents(source_root)
    meta = {
        'schemaVersion': 1,
        'name': 'ZyqDriversMali_G57_0.1.3_Experimental (Mesa %s%s)' %
                (mesa_version, suffix),
        'description': 'Experimental PanVK build for Mali-G57 Valhall v9 job-manager '
                              'devices on Android kbase. Uses DMA-BUF aliases for placed '
                              'memory maps when the kbase DMA heap is available; capability '
                              'reporting is conditional. Not runtime-validated. Based on '
                              'Mesa %s and patch stack %s.' %
                       (mesa_version, patch_stack_id),
        'author': 'ZyqDriversMali',
        'packageVersion': count,
        'vendor': 'Mesa',
        'driverVersion': vulkan,
        'minApi': 29,
        'libraryName': 'libvulkan_panfrost.so',
        'targetGpu': 'Mali-G57',
        'backend': 'Valhall v9 job manager',
        'sourceCommit': source_commit,
        'sourceTree': source_tree,
        'patchStackSourceCommit': patch_stack_source_commit,
        'portPatch': patch_stack_id,
        'portPatchSha256': port_patch_sha256,
        'profile': profile,
        'abi': 'android-aarch64-bionic',
        'androidNdk': ndk_revision,
        'androidApi': int(api_level),
    }
    meta_json = json.dumps(meta, indent=2) + '\n'
    if len(meta_json.encode('utf-8')) > MAX_META_BYTES:
        sys.exit('error: meta.json exceeds the 60 KiB Android driver package limit')

    os.makedirs(out_dir, exist_ok=True)
    package_id = os.environ.get(
        'PACKAGE_ID', 'ZyqDriversMali_G57_0.1.3_Experimental')
    if not re.fullmatch(r'[A-Za-z0-9][A-Za-z0-9._-]*', package_id):
        sys.exit('error: PACKAGE_ID must contain only letters, digits, dot, underscore, or hyphen')
    zip_path = os.path.join(out_dir, '%s-%s%s.adpkg.zip' % (package_id, mesa_version, suffix))
    with zipfile.ZipFile(zip_path, 'w', zipfile.ZIP_DEFLATED) as z:
        z.writestr('meta.json', meta_json)
        z.write(lib, 'libvulkan_panfrost.so')
        z.writestr('LICENSES.txt', license_bundle(documents))
    print('packaged %s (%s, %.1f MB)' % (zip_path, vulkan, os.path.getsize(zip_path) / 1e6))


if __name__ == '__main__':
    main()
