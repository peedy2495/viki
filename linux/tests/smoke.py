#!/usr/bin/env python3
"""Exercise the real GUI and CLI without audio, credentials or provider calls."""
import argparse
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import time


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--bin-dir', type=Path, required=True)
    parser.add_argument('--isolated', action='store_true', help=argparse.SUPPRESS)
    args = parser.parse_args()
    binaries = args.bin_dir.resolve()
    if not args.isolated:
        with tempfile.TemporaryDirectory() as root:
            env = dict(os.environ, HOME=root, XDG_CONFIG_HOME=root + '/config',
                       XDG_RUNTIME_DIR=root, XDG_DATA_HOME=root + '/data',
                       QT_QPA_PLATFORM='offscreen', VIKI_UI_LANGUAGE='en')
            for name in ('DISPLAY', 'WAYLAND_DISPLAY', 'AT_SPI_BUS_ADDRESS', 'DBUS_SESSION_BUS_ADDRESS'):
                env.pop(name, None)
            # No activation directories. Desktop portals must not mount a
            # document filesystem underneath the temporary runtime directory.
            config = Path(root) / 'bus.conf'
            config.write_text('<busconfig><type>session</type><listen>unix:tmpdir=/tmp</listen>'
                              '<policy context="default"><allow send_destination="*"/>'
                              '<allow receive_sender="*"/><allow own="*"/></policy></busconfig>')
            subprocess.run(['dbus-run-session', '--config-file=' + str(config),
                            '--', sys.executable, __file__,
                            '--bin-dir', str(binaries), '--isolated'], check=True, env=env)
        return
    gui = binaries / 'viki'
    if not gui.exists() and binaries.name == 'debug':
        gui = binaries.parent / 'release/viki'
    cli = binaries / 'vikictl'

    def run(action, language='en'):
        return subprocess.run([cli, action], text=True, capture_output=True, timeout=8,
                              env=dict(os.environ, VIKI_UI_LANGUAGE=language))

    assert '[desktop-unavailable]' in run('status').stderr
    assert 'not running' in run('doctor').stdout
    assert run('preview').returncode == 2
    proc = subprocess.Popen([gui])
    try:
        for _ in range(100):
            if run('status').returncode == 0:
                break
            assert proc.poll() is None
            time.sleep(.05)
        assert 'state: idle' in run('status', 'fr').stdout
        assert 'Status: bereit' in run('status', 'de').stdout
        assert run('show').returncode == 0
        # The isolated config is missing. Every start alias must stop
        # before microphone capture, secret lookup or socket creation.
        for action in ('start', 'live', 'dictate', 'toggle'):
            assert '[not-configured]' in run(action).stderr, action
        for action in ('stop', 'cancel', 'live-cancel'):
            assert '[idle]' in run(action).stderr
        info = run('doctor').stdout
        assert 'state: idle' in info and 'api-config:' in info and 'last-error:' in info, info
        assert 'Unknown message' not in info
        assert run('quit').returncode == 0
        assert proc.wait(timeout=5) == 0
        assert '[desktop-unavailable]' in run('live').stderr
    finally:
        if proc.poll() is None:
            proc.kill()
            proc.wait()
    print('Desktop lifecycle and direct CLI controls passed offline.')


if __name__ == '__main__':
    main()
