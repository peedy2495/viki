#!/usr/bin/env python3
"""Build DEB/RPM from tested release binaries. No privileges or install scripts."""
import argparse
from pathlib import Path
import re
import shutil
import subprocess

ROOT = Path(__file__).resolve().parents[1]


def stage_payload(stage, binary_dir):
    for binary in ('vikid', 'vikictl', 'viki'):
        destination = stage / 'usr/bin' / binary
        destination.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(binary_dir / binary, destination)
        destination.chmod(0o755)
    module = stage / 'usr/lib64/gtk-4.0/4.0.0/immodules/libim-viki.so'
    module.parent.mkdir(parents=True)
    shutil.copy2(binary_dir / module.name, module)
    for source, target in [
        ('linux/gui/io.github.peedy2495.Viki.desktop', 'usr/share/applications/io.github.peedy2495.Viki.desktop'),
        ('linux/gui/io.github.peedy2495.Viki.svg', 'usr/share/icons/hicolor/scalable/apps/io.github.peedy2495.Viki.svg'),
        ('linux/packaging/systemd/viki.service', 'usr/lib/systemd/user/viki.service'),
        ('linux/packaging/dbus/io.github.peedy2495.Viki1.service', 'usr/share/dbus-1/services/io.github.peedy2495.Viki1.service'),
        ('LICENSE', 'usr/share/licenses/viki/LICENSE'),
        ('LICENSE', 'usr/share/doc/viki/copyright'),
    ]:
        destination = stage / target
        destination.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(ROOT / source, destination)
    for directory in ('schemas', 'providers', 'profiles', 'layouts', 'vocabulary', 'locales'):
        shutil.copytree(ROOT / 'shared' / directory, stage / 'usr/share/viki' / directory)

    documentation = stage / 'usr/share/doc/viki'
    for name in ('README.md', 'ARCHITECTURE.md', 'ROADMAP.md', 'CHANGELOG.md',
                 'SECURITY.md', 'description.md', 'LICENSE'):
        shutil.copy2(ROOT / name, documentation / name)
    shutil.copytree(ROOT / 'docs', documentation / 'docs')
    for platform in ('linux', 'android'):
        (documentation / platform).mkdir()
        shutil.copy2(ROOT / platform / 'README.md', documentation / platform / 'README.md')
    # Preserve source-relative links without duplicating installed shared catalogs.
    (documentation / 'shared').symlink_to('../../viki', target_is_directory=True)


def build(output, binary_dir):
    version = (ROOT / 'VERSION').read_text().strip()
    if not re.fullmatch(r'\d+\.\d+\.\d+', version):
        raise ValueError('invalid VERSION')
    output = output.resolve()
    output.mkdir(parents=True, exist_ok=True)
    work = ROOT / 'build/packaging'
    if work.exists():
        shutil.rmtree(work)
    stage = work / 'stage'
    stage_payload(stage, binary_dir)

    deb_root = work / 'deb'
    shutil.copytree(stage, deb_root, symlinks=True)
    (deb_root / 'usr/lib64').rename(deb_root / 'usr/lib/x86_64-linux-gnu')
    (deb_root / 'DEBIAN').mkdir()
    control = (ROOT / 'linux/packaging/debian/control.in').read_text().replace('@VERSION@', version)
    (deb_root / 'DEBIAN/control').write_text(control)
    deb = output / f'viki_{version}_amd64.deb'
    subprocess.run(['dpkg-deb', '--root-owner-group', '--build', str(deb_root), str(deb)], check=True)

    rpm_top = work / 'rpm'
    for directory in ('BUILD', 'BUILDROOT', 'RPMS', 'SOURCES', 'SPECS', 'SRPMS'):
        (rpm_top / directory).mkdir(parents=True, exist_ok=True)
    subprocess.run(['rpmbuild', '-bb', '--define', f'_topdir {rpm_top}', '--define', f'_sourcedir {work}',
                    '--define', f'viki_version {version}', '--target', 'x86_64',
                    str(ROOT / 'linux/packaging/rpm/viki.spec')], check=True)
    rpms = list((rpm_top / 'RPMS').rglob('*.rpm'))
    if len(rpms) != 1:
        raise ValueError('expected exactly one binary RPM')
    shutil.copy2(rpms[0], output / rpms[0].name)
    return deb, output / rpms[0].name


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--output', type=Path, default=ROOT / 'dist')
    parser.add_argument('--binary-dir', type=Path, default=ROOT / 'target/release')
    args = parser.parse_args()
    build(args.output, args.binary_dir.resolve())
