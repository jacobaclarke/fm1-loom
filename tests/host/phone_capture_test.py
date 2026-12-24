#!/usr/bin/env python3
"""Exercise the FM-1 USB Audio picker and capture routing with the host simulator.

Run after ./build.sh --host: python3 tests/host/phone_capture_test.py OUTPUT_DIR
"""
import argparse
from pathlib import Path
import struct
import subprocess
import wave


def frames(path):
    with wave.open(str(path), 'rb') as audio:
        assert audio.getsampwidth() == 2 and audio.getframerate() == 44100
        return list(struct.iter_unpack('<' + 'h' * audio.getnchannels(), audio.readframes(audio.getnframes())))


def automatic(host, out):
    # Hold a synth note. The default USB mix must come back after every exit.
    wire = bytes.fromhex('f0 7d 4c 52 01')
    def claim(token):
        return 'sysex ' + (wire + bytes([10, token, 0xf7])).hex(' ')

    script = out / 'auto-capture.xy'
    script.write_text(f'''wait 1200
master 4096
tap HOME
expect pages 2
usb_play {out / 'playback.wav'}
midi 90 40 7f
wait 100
sysex_log out:auto.syx
ble connect
ble link
ble_{claim(5)}
ble disconnect
{claim(5).replace('0a 05', '0a 05 00')}
{claim(5).replace('52 01', '52 02')}
usbwav before.wav
wait 60
usbwavstop
{claim(127)}
wait 25
expect pages 2
usbwav auto.wav
wait 600
{claim(1)}
wait 600
usbwavstop
{claim(0)}
wait 25
midi 90 44 7f
wait 60
usbwav stopped.wav
wait 60
usbwavstop
midi 80 44 00
{claim(2)}
wait 25
usb unplug
usb plug
wait 60
usbwav reconnected.wav
wait 60
usbwavstop
{claim(3)}
wait 1050
usbwav expired.wav
wait 60
usbwavstop
sysex_log off
midi 80 40 00
''')
    subprocess.run([host, script, out], cwd=out, check=True)
    stream = (out / 'auto.syx').read_bytes()
    acks = [f for f in stream.split(b'\xf7') if f.startswith(wire)]
    assert acks == [wire + bytes([11, t]) for t in (127, 1, 2, 3)], acks
    audio = frames(out / 'auto.wav')
    assert len(audio) > 44100 and all(f == (1200, -3600) + (0,) * 8 for f in audio)
    for name in ('before', 'stopped', 'reconnected', 'expired'):
        data = frames(out / (name + '.wav'))
        assert data and all(f[:2] != (1200, -3600) for f in data), name
        assert len(set(data)) > 20 and any(any(f[2:]) for f in data), name
    print('auto-capture: USB only, exact ACKs, lease renewal, stop, reconnect and expiry')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('out', type=Path)
    out = parser.parse_args().out.resolve()
    out.mkdir(parents=True, exist_ok=True)
    with wave.open(str(out / 'playback.wav'), 'wb') as audio:
        audio.setparams((2, 2, 44100, 0, 'NONE', 'not compressed'))
        audio.writeframes(struct.pack('<hh', 1200, -3600) * 44100 * 3)
    scenario = out / 'phone_capture.xy'
    scenario.write_text(f'''wait 600
master 4096
tap GLO
tap SEL
row USB AUDIO
turn ALGO 3
wait 150
shot phone-capture.png
tap HOME
wait 300
usb_play {out / 'playback.wav'}
key w0 down 120
wait 100
usbwav capture.wav
wav monitor.wav
wait 250
usbwavstop
wavstop
master 0
wait 100
usbwav quiet-monitor.wav
wait 250
usbwavstop
usb_play off
usbwav no-playback.wav
wait 250
usbwavstop
key w0 up
usb_play {out / 'playback.wav'}
sysex f0 7d 4c 52 01 0a 0b f7
wait 100
sysex f0 7d 4c 52 01 0a 00 f7
wait 100
usbwav manual-restored.wav
wait 100
usbwavstop
''')
    host = Path(__file__).resolve().parents[2] / 'app/build/host/loom_host'
    automatic(host, out)
    subprocess.run([host, scenario, out], cwd=out, check=True)
    for name in ('capture.wav', 'quiet-monitor.wav', 'manual-restored.wav'):
        capture = frames(out / name)
        assert capture and all(f == (1200, -3600) + (0,) * 8 for f in capture), name
    silence = frames(out / 'no-playback.wav')
    assert silence and all(f == (0,) * 10 for f in silence), 'synth leaked into capture'
    monitor = frames(out / 'monitor.wav')
    assert len(set(monitor)) > 20, 'the FM-1 synth is missing from the monitor'
    print('phone_capture: stereo capture at both monitor levels; silent stems and no synth bleed')


if __name__ == '__main__':
    main()
