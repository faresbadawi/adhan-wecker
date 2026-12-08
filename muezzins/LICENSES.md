# Azan-Bibliothek

Alle Stimmen liegen hier als `<id>.mp3` (normaler Azan) und optional `<id>_fajr.mp3` (Azan mit „as-salatu chairun minan-naum“ für Fajr).
Fehlt die Fajr-Fassung, wird der normale Azan benutzt. Namen, Land, Quelle und Lizenz jeder Stimme stehen in `voices.json`.

GitHub Pages veröffentlicht den Ordner unter <https://faresbadawi.github.io/adhan-wecker/azans/>. Die Uhr lädt daraus nur die gewählte Stimme
(signierte Liste `library.json` + `library.sig`). Neue Stimme aufnehmen und Liste unterschreiben: siehe `tools/library.py`.

## Freie Lizenz

Bei CC BY muss der Urheber genannt werden: Er steht hier und in `voices.json` (wird mit veröffentlicht).

| Stimme | Name | Lizenz | Quelle |
|---|---|---|---|
| `sabah_fakhri` | Sabah Fakhri | Gemeinfrei (Wikimedia Commons) | <https://commons.wikimedia.org/wiki/File:Call_to_prayer_by_Sabah_Fakhry.mp3> |
| `aaqib_azeez` | Aaqib Azeez | CC0 (Wikimedia Commons) | <https://commons.wikimedia.org/wiki/File:The_Adhan_-_Muslim_Call_to_Prayer_-_Aaqib_Azeez.mp3> |
| `asim_javed` | Asim Javed | CC0 (archive.org) | <https://archive.org/details/icr-friday-prayer-1st-adhan-17th-may-2024-9th-dhul-qadah-1445-by-asim-javed> |
| `doha` | Moschee in Doha (Katar) | Public Domain Mark (archive.org) | <https://archive.org/details/adhan.recordings.from.doha.qatar> |
| `al_ain` | Moschee in Al Ain (VAE) | CC0, Agim (Freesound) | <https://freesound.org/people/Agim/sounds/417865/> |
| `abu_dhabi` | Moschee in Abu Dhabi (VAE) | CC0, nikitralala (Freesound) | <https://freesound.org/people/nikitralala/sounds/331438/> |
| `diafarabe` | Muezzin in Diafarabé (Mali), ohne Lautsprecher | CC0, felix.blume (Freesound) | <https://freesound.org/people/felix.blume/sounds/133832/> |
| `azemour` | Moschee in Azemmour (Marokko) | CC BY 3.0, Gvido (Freesound) | <https://freesound.org/people/Gvido/sounds/36997/> |
| `aroumd` | Moschee in Aroumd (Marokko) | CC BY 4.0, Iain McCurdy (Freesound) | <https://freesound.org/people/iainmccurdy/sounds/807484/> |
| `hamtramck` | Moschee in Hamtramck (USA) | CC BY 3.0, R.J. Stefanski (Freesound) | <https://freesound.org/people/RJStefanski/sounds/255231/> |
| `leh` | Moschee in Leh, Ladakh (Indien) | CC BY 4.0, snotch (Freesound) | <https://freesound.org/people/snotch/sounds/73206/> |

## Lizenz ungeklärt

Bekannte Muezzine aus Sammlungen im Internet. Wer die Aufnahme gemacht hat und ob die Weitergabe erlaubt ist, ist nicht belegt;
„Hochlader“ heißt: die Lizenz hat nur das Konto angegeben, das die Datei hochgeladen hat. Vor einem öffentlichen Verkauf klären.

| Stimme | Name | Lizenz | Quelle |
|---|---|---|---|
| `alafasy` | Scheich Mishary Rashid Alafasy | ungeklärt (war schon im Projekt) | war schon im Projekt |
| `islam_sobhi` | Scheich Islam Sobhi | ungeklärt (war schon im Projekt) | war schon im Projekt |
| `abdulbasit` | Abdul Basit Abdus-Samad | ungeklärt | https://github.com/abodehq/Athan-MP3 (islamweb.net) |
| `ahmed_naina` | Ahmed Naina | ungeklärt | https://github.com/abodehq/Athan-MP3 (islamweb.net) |
| `mohamed_refaat` | Mohamed Refaat | ungeklärt | https://github.com/abodehq/Athan-MP3 (islamweb.net) |
| `minshawi` | Mohamed Siddiq al-Minshawi | ungeklärt | https://github.com/abodehq/Athan-MP3 |
| `harak` | Abdel Nasser Harak | ungeklärt (Hochlader: Public Domain Mark) | https://archive.org/details/adhan-from-egypt-abdulnasser-harak |
| `suraihi` | Abdulmajid Al-Suraihi (Quba-Moschee) | ungeklärt (Hochlader: Public Domain Mark) | https://archive.org/details/zied_hadj_hassen1 |
| `qatami` | Nasser Al-Qatami | ungeklärt | https://github.com/abodehq/Athan-MP3 (tvquran.com) |
| `zahrani` | Mansour Az-Zahrani | ungeklärt | https://github.com/abodehq/Athan-MP3 (tvquran.com) |
| `daghriri` | Hamad Al-Daghriri | ungeklärt | https://github.com/abodehq/Athan-MP3 (tvquran.com) |
| `arkani` | Ibrahim Al-Arkani | ungeklärt | https://github.com/abodehq/Athan-MP3 (tvquran.com) |
| `hamathani` | Majed Al-Hamathani | ungeklärt | https://github.com/abodehq/Athan-MP3 (tvquran.com) |
| `hamdan_malki` | Hamdan Al-Malki (König-Fahd-Moschee, Nadschran) | ungeklärt | https://github.com/abodehq/Athan-MP3 (islamweb.net) |
| `ghoriri` | Abdullah Al-Ghoriri (Schaqra) | ungeklärt (Hochlader: Public Domain Mark) | https://archive.org/details/abdullah-alghoriri-shaqra |
| `makkah` | Masjid al-Haram (Mekka) | ungeklärt (Fajr, Hochlader: CC0) | https://github.com/abodehq/Athan-MP3 (islamweb.net); Fajr: https://archive.org/details/28MayFajrAdhanMakkah |
| `suhaib_hani` | Suhaib Hani (Palästina) | ungeklärt | https://github.com/abodehq/Athan-MP3 (islamweb.net) |
