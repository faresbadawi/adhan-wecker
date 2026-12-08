// Öffentlicher Schlüssel der Azan-Bibliothek (ECDSA P-256). Die Uhr lädt nur Azane aus einer Liste
// (azans/library.json), die mit dem passenden privaten Schlüssel unterschrieben ist
// (~/.config/azan-wecker/library-key.pem, nur beim Herausgeber; siehe tools/library.py).
#pragma once
static const char LIBRARY_PUBLIC_KEY[] =
"-----BEGIN PUBLIC KEY-----\n"
"MFkwEwYHKoZIzj0CAQYIKoZIzj0DAQcDQgAE1HZboO+I2/PJpXon+ORsbh+/v73+\n"
"07IMHO1aQl+59sAjT9oAqvxV4jWUZA4TOLYHJKO1Gk3A9Nqzf1eWRGk7uw==\n"
"-----END PUBLIC KEY-----\n";
