#!/usr/bin/env python3
"""Hinweis: Die Bibliothek auf GitHub Pages pflegst du jetzt in der Zentrale (Bereich „Azan-Bibliothek“).
Dieses Skript bereitet nur noch Dateien in muezzins/ vor (z. B. die Werks-Stimmen); tools/publish.sh lädt azans/ nicht mehr hoch.

Azan-Bibliothek pflegen: Stimmen aufnehmen und die signierte Liste für die Uhren erzeugen.

Die Stimmen liegen in muezzins/ als <id>.mp3 und optional <id>_fajr.mp3. Ihre Angaben (Namen, Land, Quelle,
Lizenz) stehen in muezzins/voices.json. GitHub Pages veröffentlicht den Ordner unter
https://faresbadawi.github.io/adhan-wecker/azans/ (tools/publish.sh); die Uhr lädt dort nur die gewählte Stimme.

Neue Stimme aufnehmen (wandelt in Mono, 22,05 kHz, 32 kbit/s um und gleicht die Lautstärke an):
    python3 tools/library.py add <id> <datei> [--fajr <datei>] --ar "…" --de "…" --en "…" [--tr "…"]
                                 [--country XX] [--source URL] [--license "…"]

Liste erzeugen und unterschreiben (muezzins/library.json + library.sig; ruft tools/publish.sh auf):
    python3 tools/library.py sign

Der private Schlüssel liegt nur hier: ~/.config/azan-wecker/library-key.pem (nicht ins Repository!).
"""
import argparse, hashlib, json, os, re, subprocess, sys, tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DIR = os.path.join(ROOT, 'muezzins')
VOICES = os.path.join(DIR, 'voices.json')
KEY = os.path.expanduser('~/.config/azan-wecker/library-key.pem')
ID_RE = re.compile(r'^[a-z0-9_]{1,24}$')


def load():
    with open(VOICES, encoding='utf-8') as f:
        return json.load(f)


def store(voices):
    with open(VOICES, 'w', encoding='utf-8') as f:
        json.dump(voices, f, ensure_ascii=False, indent=2)
        f.write('\n')


def sha(path):
    h = hashlib.sha256()
    with open(path, 'rb') as f:
        for b in iter(lambda: f.read(65536), b''):
            h.update(b)
    return h.hexdigest()


def duration(path):
    out = subprocess.run(['ffprobe', '-v', 'error', '-show_entries', 'format=duration', '-of', 'csv=p=0', path],
                         capture_output=True, text=True, check=True).stdout
    return round(float(out.strip()))


def encode(src, dst):
    """Mono, 22,05 kHz, 32 kbit/s (wie die mitgelieferten Azane), Lautheit angeglichen, Stille am Anfang und Ende weg."""
    trim = 'silenceremove=start_periods=1:start_threshold=-50dB,areverse,silenceremove=start_periods=1:start_threshold=-50dB,areverse'
    with tempfile.NamedTemporaryFile(suffix='.mp3', dir=DIR, delete=False) as t:
        tmp = t.name
    try:
        subprocess.run(['ffmpeg', '-v', 'error', '-y', '-i', src, '-vn', '-map_metadata', '-1',
                        '-af', trim + ',loudnorm=I=-16:TP=-1.5:LRA=11', '-ac', '1', '-ar', '22050',
                        '-c:a', 'libmp3lame', '-b:a', '32k', tmp], check=True)
        os.chmod(tmp, 0o644)
        os.replace(tmp, dst)
    finally:
        if os.path.exists(tmp):
            os.remove(tmp)


def add(a):
    if not ID_RE.match(a.id) or a.id in ('custom', 'ramadan', 'upload'):
        sys.exit('Kennung: nur a-z, 0-9 und _, höchstens 24 Zeichen (nicht custom/ramadan/upload)')
    voices = load()
    encode(a.file, os.path.join(DIR, a.id + '.mp3'))
    if a.fajr:
        encode(a.fajr, os.path.join(DIR, a.id + '_fajr.mp3'))
    v = next((x for x in voices if x['id'] == a.id), None)
    if not v:
        v = {'id': a.id}
        voices.append(v)
    v['name'] = {k: val for k, val in (('ar', a.ar), ('de', a.de), ('en', a.en), ('tr', a.tr or a.en)) if val}
    for k in ('country', 'source', 'license'):
        if getattr(a, k):
            v[k] = getattr(a, k)
    store(voices)
    print(f'{a.id}: aufgenommen ({duration(os.path.join(DIR, a.id + ".mp3"))} s' + (', mit Fajr' if a.fajr else '') + ')')


def sign(_):
    """library.json: alles, was Uhr und App brauchen; Dateinamen ergeben sich aus der Kennung."""
    if not os.path.exists(KEY):
        sys.exit('Schlüssel fehlt: ' + KEY)
    out = []
    for v in load():
        files = {}
        for key, suffix in (('n', ''), ('f', '_fajr')):
            p = os.path.join(DIR, v['id'] + suffix + '.mp3')
            if os.path.exists(p):
                files[key] = [os.path.getsize(p), sha(p), duration(p)]
        if 'n' not in files:
            sys.exit(f'{v["id"]}: {v["id"]}.mp3 fehlt')
        e = {'id': v['id'], 'name': v['name'], 'files': files}
        if v.get('country'):
            e['country'] = v['country']
        out.append(e)
    raw = json.dumps({'v': 1, 'voices': out}, ensure_ascii=False, separators=(',', ':')).encode()
    with open(os.path.join(DIR, 'library.json'), 'wb') as f:
        f.write(raw)
    sig = subprocess.run(['openssl', 'dgst', '-sha256', '-sign', KEY], input=raw, capture_output=True, check=True).stdout
    with open(os.path.join(DIR, 'library.sig'), 'w') as f:
        f.write(sig.hex() + '\n')
    print(f'Bibliothek: {len(out)} Stimmen, {len(raw)} Bytes, unterschrieben')


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    s = p.add_subparsers(dest='cmd', required=True)
    a = s.add_parser('add')
    a.add_argument('id')
    a.add_argument('file')
    a.add_argument('--fajr')
    a.add_argument('--ar', required=True)
    a.add_argument('--de', required=True)
    a.add_argument('--en', required=True)
    a.add_argument('--tr')
    a.add_argument('--country')
    a.add_argument('--source')
    a.add_argument('--license')
    a.set_defaults(fn=add)
    s.add_parser('sign').set_defaults(fn=sign)
    args = p.parse_args()
    args.fn(args)


if __name__ == '__main__':
    main()
