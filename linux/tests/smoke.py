#!/usr/bin/env python3
"""Exercise the native service on a private D-Bus with synthetic data only."""
import argparse
import os
from pathlib import Path
import select
import subprocess
import time


def run(binary_dir):
    environment = {**os.environ, 'PATH': str(binary_dir) + os.pathsep + os.environ.get('PATH', ''),
                   'VIKI_UI_LANGUAGE': 'en', 'LC_ALL': 'C'}
    daemon = subprocess.Popen([str(binary_dir / 'vikid'), '--demo', '--max-seconds', '2'],
                              env=environment, stdout=subprocess.PIPE, stderr=subprocess.PIPE)

    def cli(*args, success=True, language='en'):
        result = subprocess.run([str(binary_dir / 'vikictl'), *args], env={**environment, 'VIKI_UI_LANGUAGE': language},
                                capture_output=True, text=True, timeout=10)
        if success and result.returncode:
            raise AssertionError(f'CLI failed: {args}: {result.stderr}')
        return result

    def wait_state(state):
        deadline = time.monotonic() + 10
        while time.monotonic() < deadline:
            if daemon.poll() is not None:
                raise AssertionError('daemon exited unexpectedly')
            result = cli('status', success=False)
            if result.returncode == 0 and f'state: {state}\n' in result.stdout:
                return result.stdout
            time.sleep(0.03)
        raise AssertionError(f'state not reached: {state}')

    try:
        readable, _, _ = select.select([daemon.stderr], [], [], 10)
        assert readable and daemon.stderr.readline() == b'vikid: ready\n', 'daemon did not become ready'
        wait_state('idle')
        assert 'Aufruf:' in cli('--help', language='de').stdout
        assert 'Aufnahme starten oder stoppen' in cli('toggle', '--help', language='de').stdout
        assert 'Status: bereit' in cli('status', language='de').stdout
        assert 'state: idle' in cli('status', language='fr-FR').stdout
        assert 'Texteingabe: deaktiviert' in cli('doctor', language='de').stdout
        assert 'ungelesene Vorschau' in cli('preview', language='de', success=False).stderr
        assert 'Ungültige Argumente' in cli('--invalid-option', language='de', success=False).stderr
        daemon_help = subprocess.run([str(binary_dir / 'vikid'), '--help'],
                                     env={**environment, 'VIKI_UI_LANGUAGE': 'de'},
                                     capture_output=True, text=True, timeout=10)
        assert daemon_help.returncode == 0 and 'Aufnahmedauer' in daemon_help.stdout
        assert cli('preview', success=False).returncode != 0
        cli('start')
        wait_state('recording')
        assert cli('start', success=False).returncode != 0
        assert 'Grüße' not in cli('status').stdout
        cli('stop')
        wait_state('preview')
        assert cli('toggle', success=False).returncode != 0
        assert cli('preview').stdout == 'VIKI – synthetischer Test. Grüße 👋\n'
        wait_state('idle')
        assert cli('preview', success=False).returncode != 0
        cli('start')
        cli('cancel')
        wait_state('idle')
        time.sleep(0.05)
        assert cli('preview', success=False).returncode != 0
        cli('cancel')
        cli('stop')
        cli('toggle')
        wait_state('recording')
        cli('toggle')
        wait_state('preview')
        cli('cancel')
        cli('start')
        wait_state('preview')  # automatic duration limit, no real microphone
        diagnostics = cli('doctor').stdout
        assert 'synthetic demo; no microphone/network' in diagnostics
        assert 'Grüße' not in diagnostics
        assert 'text-input: disabled' in diagnostics
        assert cli('preview', language='de').stdout == 'VIKI – synthetischer Test. Grüße 👋\n'
        cli('cancel')
        print('Native D-Bus smoke test passed (synthetic audio/provider, no microphone/API).')
    finally:
        daemon.terminate()
        try:
            stdout, stderr = daemon.communicate(timeout=10)
        except subprocess.TimeoutExpired:
            daemon.kill()
            stdout, stderr = daemon.communicate()
        assert b'Gr\xc3\xbc\xc3\x9fe' not in stdout + stderr, 'transcript leaked into daemon logs'


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--bin-dir', type=Path, default=Path('target/debug'))
    args = parser.parse_args()
    run(args.bin_dir.resolve())
