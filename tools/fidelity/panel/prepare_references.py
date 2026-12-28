"""Soukromá kontrola a příprava místních kontrolních nahrávek pro panel."""
import argparse
from contextlib import nullcontext
import csv
from decimal import Decimal
import hashlib
import io
import json
import math
import os
from pathlib import Path
import re
import tempfile

import numpy as np
import pyloudnorm as pyln
from scipy.signal import resample_poly
import soundfile as sf

TRAITS = Path(__file__).resolve().parents[1] / 'traits.tsv'
HEADER = ['style', 'round', 'artist_id', 'path', 'offset_s', 'authorized']
RATE, SECONDS = 48000, 56
FORMATS = {'WAV', 'WAVEX', 'RF64', 'W64', 'FLAC', 'AIFF', 'CAF'}
PCM = {'PCM_S8', 'PCM_U8', 'PCM_16', 'PCM_24', 'PCM_32', 'FLOAT', 'DOUBLE'}


class Invalid(ValueError):
    """Only non-sensitive messages may be printed by the CLI."""


def catalogue():
    with TRAITS.open(encoding='utf-8-sig', newline='') as f:
        ids = [r['style'] for r in csv.DictReader(f, delimiter='\t')]
    if len(set(ids)) != 150 or len(ids) != 150:
        raise Invalid('Neúplný katalog stylů.')
    return set(ids)


def plan(raw, labels, pilot):
    reader = csv.reader(io.StringIO(raw.decode('utf-8-sig'), newline=''), delimiter='\t', strict=True)
    if next(reader, None) != HEADER:
        raise Invalid('Očekávaná hlavička TSV je ' + ' '.join(HEADER))
    slots, artists, paths = {}, {}, {}
    for fields in reader:
        n = reader.line_num
        if len(fields) != len(HEADER):
            raise Invalid(f'Řádek {n} nemá šest polí.')
        style, number, artist, path, offset, authorized = fields
        if authorized != 'yes':
            raise Invalid(f'Řádek {n} nemá potvrzené oprávnění k použití.')
        if style not in labels or number not in ('0', '1'):
            raise Invalid(f'Řádek {n} má neplatný styl nebo kolo.')
        if not re.fullmatch(r'[a-z0-9][a-z0-9._-]{0,63}', artist):
            raise Invalid(f'Řádek {n} vyžaduje stálý anonymní kód interpreta.')
        if not re.fullmatch(r'[0-9]{1,9}(?:\.[0-9]{1,9})?', offset):
            raise Invalid(f'Řádek {n} má neplatný čas začátku.')
        src = Path(path)
        if not src.parts or src.is_absolute() or '..' in src.parts or ':' in path or '\x00' in path:
            raise Invalid(f'Řádek {n} vyžaduje místní cestu uvnitř složky manifestu.')
        slot = (style, int(number))
        if slot in slots:
            raise Invalid(f'Řádek {n} opakuje styl a kolo.')
        if (style, artist) in artists:
            raise Invalid(f'Řádek {n} opakuje interpreta ve stejném stylu.')
        if src in paths:
            raise Invalid(f'Řádek {n} opakuje zdroj z řádku {paths[src]}.')
        paths[src] = artists[style, artist] = n
        slots[slot] = (n, src, artist, Decimal(offset))
    if not slots:
        raise Invalid('Manifest neobsahuje žádné položky.')
    for style in sorted(labels):
        if (style, 1) in slots and (style, 0) not in slots:
            raise Invalid(f'Pro {style} chybí kolo 0. Bez něj se pořadí posune.')
    missing = [k for k in sorted(labels) if (k, 1) not in slots]
    if missing and not pilot:
        raise Invalid(f'Obě kola chybí nebo nejsou úplná u {len(missing)} stylů. '
                      + 'První z nich jsou ' + ', '.join(missing[:8]) + '. Pro dílčí pokus zvolte --pilot.')
    return slots


def local_source(folder, src, n):
    path = folder
    for part in src.parts:
        path /= part
        if path.is_symlink():
            raise Invalid(f'Řádek {n} odkazuje mimo přímé místní soubory.')
    if not path.is_file():
        raise Invalid(f'Řádek {n} nemá dostupný soubor.')
    return path


def excerpt(path, n, offset):
    with path.open('rb') as f:
        original = os.fstat(f.fileno())
        h = hashlib.sha256()
        for block in iter(lambda: f.read(1024 * 1024), b''):
            h.update(block)
        f.seek(0)
        with sf.SoundFile(f) as stream:
            rate, channels = stream.samplerate, stream.channels
            if stream.format not in FORMATS or stream.subtype not in PCM:
                raise Invalid(f'Řádek {n} vyžaduje podporovaný bezztrátový zdroj.')
            if channels not in (1, 2) or not 8000 <= rate <= 384000:
                raise Invalid(f'Řádek {n} vyžaduje mono nebo stereo při 8 až 384 kHz.')
            start = round(offset * rate)
            frames = SECONDS * rate
            if start + frames > len(stream):
                raise Invalid(f'Řádek {n} nemá po zvoleném začátku alespoň {SECONDS} s.')
            stream.seek(start)
            audio = stream.read(frames, always_2d=True, dtype='float32')
        now = path.stat()
        if (not os.path.samestat(original, now) or original.st_size != now.st_size
                or original.st_mtime_ns != now.st_mtime_ns or original.st_ctime_ns != now.st_ctime_ns):
            raise Invalid(f'Řádek {n} se během čtení změnil.')
    if audio.shape != (frames, channels) or not np.isfinite(audio).all():
        raise Invalid(f'Řádek {n} obsahuje poškozený zvuk.')
    if rate != RATE:
        audio = resample_poly(audio, RATE, rate, axis=0)
    if channels == 1:
        audio = np.repeat(audio, 2, axis=1)
    audio = np.ascontiguousarray(audio, dtype='<f4')
    if audio.shape != (SECONDS * RATE, 2) or not np.isfinite(audio).all():
        raise Invalid(f'Řádek {n} nelze převést.')
    audio[audio == 0] = 0  # Canonicalize signed zero before comparing decoded samples.
    if not np.any(audio) or not math.isfinite(pyln.Meter(RATE).integrated_loudness(audio)):
        raise Invalid(f'Řádek {n} nemá měřitelnou hlasitost.')
    return audio, dict(source_sha256=h.hexdigest(), pcm_sha256=hashlib.sha256(audio).hexdigest(),
                       source_rate=rate, source_channels=channels, start_frame=start)


def prepare(manifest, out=None, pilot=False):
    """Check all declarations first. Without out there are no output files."""
    if out is not None and (out.exists() or out.is_symlink() or not out.parent.is_dir()):
        raise Invalid('Výstup vyžaduje novou složku v existující soukromé složce.')
    if manifest.is_symlink() or not manifest.is_file():
        raise Invalid('Chybí místní manifest.')
    raw = manifest.read_bytes()
    slots = plan(raw, catalogue(), pilot)
    results, seen_files, seen_pcm = [], {}, {}
    where = tempfile.TemporaryDirectory(dir=out.parent) if out is not None else nullcontext()
    with where as temp:
        for (style, number), (n, rel, artist, offset) in sorted(slots.items()):
            try:
                path = local_source(manifest.parent, rel, n)
                audio, meta = excerpt(path, n, offset)
            except Invalid:
                raise
            except (OSError, ValueError, RuntimeError, OverflowError):
                raise Invalid(f'Řádek {n} nelze načíst nebo zpracovat.') from None
            for key, found in [('source_sha256', seen_files), ('pcm_sha256', seen_pcm)]:
                digest = meta[key]
                if digest in found:
                    raise Invalid(f'Řádky {found[digest]} a {n} obsahují stejný soubor nebo stejný úsek.')
                found[digest] = n
            if temp is not None:
                folder = Path(temp) / style
                folder.mkdir(exist_ok=True, mode=0o700)
                with (folder / f'{number}.wav').open('xb') as wav:
                    sf.write(wav, audio, RATE, format='WAV', subtype='FLOAT')
                with (folder / f'{number}.artist').open('x', encoding='utf-8') as code:
                    code.write(artist + '\n')
            del audio
            results.append(dict(row=n, style=style, round=number, **meta))
        if manifest.read_bytes() != raw:
            raise Invalid('Manifest se během zpracování změnil.')
        counts = [sum(k[1] == i for k in slots) for i in (0, 1)]
        if temp is not None:
            marker = 'PILOT.json' if pilot else 'PREPARED.json'
            record = dict(pilot=pilot, manifest_sha256=hashlib.sha256(raw).hexdigest(),
                          round_counts=counts, clips=results)
            with (Path(temp) / marker).open('x', encoding='utf-8') as f:
                json.dump(record, f, indent=2)
            # Exclusive mkdir prevents a race with any pre-existing file or directory.
            # Only publish after every clip passed. Move the completion marker last.
            out.mkdir(mode=0o700, exist_ok=False)
            for style in sorted({k[0] for k in slots}):
                (Path(temp) / style).rename(out / style)
            (Path(temp) / marker).rename(out / marker)
    return counts


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('manifest', type=Path, help='Soukromý seznam TSV')
    parser.add_argument('--out', type=Path, help='Nová výstupní složka. Bez ní proběhne pouze kontrola.')
    parser.add_argument('--pilot', action='store_true', help='Označit jako pilot a povolit neúplné pokrytí.')
    args = parser.parse_args()
    try:
        counts = prepare(args.manifest, args.out, args.pilot)
    except Invalid as exc:
        parser.exit(1, str(exc) + '\n')
    except (OSError, csv.Error, UnicodeError):
        parser.exit(1, 'Nelze přečíst místní seznam TSV nebo bezpečně uložit výstup.\n')
    print('PILOT' if args.pilot else 'Obě kola', '–', 'připraveno' if args.out else 'ověřeno bez zápisu',
          f'– pokrytí v kole 0 je {counts[0]}/150, v kole 1 je {counts[1]}/150.')


if __name__ == '__main__':
    main()
