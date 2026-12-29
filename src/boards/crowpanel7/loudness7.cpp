// Bilal 7 Zoll: Azan lauter machen. Der Verstärker auf der Platine hat keinen Codec und keine eigene Lautstärke.
//
// Diese Datei darf Audio.h NICHT einbinden: dort ist audio_process_i2s als "weak" deklariert, die eigene Fassung
// wäre dann auch nur "weak" und der Linker nahm die leere aus der Bibliothek (so war es bis zum 27.12.2026).
//
// Auf Stimme und kleine Lautsprecher (8 Ohm, 3 W) abgestimmt; seit C38/C39 auf der Platine
// gebrückt sind (Baufehler, siehe entwuerfe/Bilal_7Zoll_Loeten.png), reicht eine saubere Verstärkung ohne Kratzen.
#include <math.h>
#include <stdint.h>

namespace
{
    constexpr float FS = 44100.0f;   // Abtastrate der Azan-Dateien; bei 48 kHz verschieben sich die Filter nur leicht
    constexpr float CEIL = 0.95f;    // ab hier regelt der Begrenzer herunter
    float s_gain, s_release, s_drive, s_env = 0;

    struct Biquad
    {
        float b0, b1, b2, a1, a2, x1, x2, y1, y2;
        float run(float x)
        {
            const float y = b0 * x + b1 * x1 + b2 * x2 - a1 * y1 - a2 * y2;
            x2 = x1; x1 = x;
            y2 = y1; y1 = y;
            return y;
        }
    } s_hp, s_presence;

    void setup()
    {
        s_gain = powf(10, 11 / 20.0f);            // +11 dB
        s_drive = 1;                              // keine zusätzliche Kappung
        s_release = expf(-1 / (0.12f * FS));      // Begrenzer gibt in 120 ms wieder frei
        float w = 2 * (float)M_PI * 180 / FS, c = cosf(w), a = sinf(w) / 1.4142f, n = 1 + a;
        s_hp = {(1 + c) / 2 / n, -(1 + c) / n, (1 + c) / 2 / n, -2 * c / n, (1 - a) / n, 0, 0, 0, 0}; // tiefe Töne weg
        const float A = powf(10, 2 / 40.0f);      // +2 dB um 2,8 kHz: dort hört man Stimme am besten
        w = 2 * (float)M_PI * 2800 / FS; c = cosf(w); a = sinf(w) / 1.6f; n = 1 + a / A;
        s_presence = {(1 + a * A) / n, -2 * c / n, (1 - a * A) / n, -2 * c / n, (1 - a / A) / n, 0, 0, 0, 0};
    }
}

void audio_process_i2s(int32_t *buf, int16_t n, bool *cont)
{
    (void)cont;
    if (s_gain == 0)
        setup();
    for (int i = 0; i < n; i++)
    {
        // Ein Verstärker, ein Signal: links und rechts zusammen
        float x = (buf[i * 2] * 0.5f + buf[i * 2 + 1] * 0.5f) / 2147483648.0f * s_gain;
        x = s_presence.run(s_hp.run(x));
        const float peak = fabsf(x);
        s_env = peak > s_env ? peak : s_env * s_release; // sofort zu, danach langsam auf
        if (s_env < 1e-9f)
            s_env = 0;
        if (s_env > CEIL)
            x *= CEIL / s_env;
        x *= s_drive;
        float a = fabsf(x);
        if (a > 0.6f) // Spitzen weich abrunden statt abschneiden
        {
            a = 0.6f + 0.4f * tanhf((a - 0.6f) / 0.4f);
            x = x < 0 ? -a : a;
        }
        buf[i * 2] = buf[i * 2 + 1] = (int32_t)(x * 0.98f * 2147483000.0f);
    }
}
