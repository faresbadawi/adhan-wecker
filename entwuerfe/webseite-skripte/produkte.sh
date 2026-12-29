cd "$(dirname "$0")"
while read -r z; do [ -n "$z" ] && ./alle.sh $z; done <<L
hero-weiss weiss 24 14 1253 842 dev-2
rueckseite weiss 156 18 1287 863 aus
front-uhr weiss 0 26.565 1398 796 dev-1
schwarz-nacht schwarz 17 16 1362 928 dev-6
hero-schwarz schwarz -24 14 1470 842 dev-2
weiss-kalender weiss 22 16 1291 884 dev-4
schwarz-mond schwarz -15 16 1480 909 dev-7
weiss-wetter weiss -20 16 1432 885 dev-3
duo-weiss weiss -30 20 1307 938 dev-1
duo-schwarz schwarz 30 20 1202 938 dev-1
widmung schwarz -18 16 1477 927 widmung
aus-schwarz schwarz 24 18 1156 825 aus
og schwarz -22 14 900 560 dev-2
L
# Rueckseiten-Paar und Hochformate: siehe rueck-weiss / rueck-schwarz (./alle.sh NAME farbe dreh 18 1307 900 aus)
