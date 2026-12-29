// Beispieldaten für die CrowPanel-Vorschau: aus website/sim/sim_main.cpp übernommen
// (Gebetszeiten nach Muslim World League für einen festen Ort, Beispielwetter, Sekundentakt).
#pragma once

// ---------- Gebetszeiten (Muslim World League: Fajr 18°, Isha 17°, Asr Schafi'i)

static double dsin(double d) { return sin(d * M_PI / 180); }
static double dcos(double d) { return cos(d * M_PI / 180); }
static double dtan(double d) { return tan(d * M_PI / 180); }
static double darcsin(double x) { return asin(x) * 180 / M_PI; }
static double darccos(double x) { return acos(x) * 180 / M_PI; }
static double darctan2(double y, double x) { return atan2(y, x) * 180 / M_PI; }
static double darccot(double x) { return atan(1 / x) * 180 / M_PI; }
static double fix(double a, double b) { a = a - b * floor(a / b); return a < 0 ? a + b : a; }

static long jdn(int y, int m, int d)
{
    const int a = (14 - m) / 12;
    const long yy = y + 4800 - a, mm = m + 12 * a - 3;
    return d + (153 * mm + 2) / 5 + 365 * yy + yy / 4 - yy / 100 + yy / 400 - 32045;
}

static void sunPosition(double jd, double &decl, double &eqt)
{
    const double D = jd - 2451545.0;
    const double g = fix(357.529 + 0.98560028 * D, 360);
    const double q = fix(280.459 + 0.98564736 * D, 360);
    const double L = fix(q + 1.915 * dsin(g) + 0.020 * dsin(2 * g), 360);
    const double e = 23.439 - 0.00000036 * D;
    const double RA = fix(darctan2(dcos(e) * dsin(L), dcos(L)) / 15, 24);
    eqt = q / 15 - RA;
    decl = darcsin(dsin(e) * dsin(L));
}

// Stunden zwischen Mittag und dem Zeitpunkt, an dem die Sonne `angle` Grad unter dem Horizont steht
static double hourAngle(double angle, double decl)
{
    return darccos((-dsin(angle) - dsin(decl) * dsin(LAT)) / (dcos(decl) * dcos(LAT))) / 15;
}

static void computeDay(int y, int m, int d, double tz, model::PrayerDay &out)
{
    double decl, eqt;
    sunPosition(jdn(y, m, d) - LNG / 360.0, decl, eqt);
    const double noon = 12 + tz - LNG / 15 - eqt;
    const double sun = hourAngle(0.833, decl);
    double fajr = hourAngle(18, decl), isha = hourAngle(17, decl);
    const double night = 24 - 2 * sun;
    if (isnan(fajr) || fajr - sun > night / 7) fajr = sun + night / 7; // hohe Breiten im Sommer
    if (isnan(isha) || isha - sun > night / 7) isha = sun + night / 7;
    const double asrAngle = -darccot(1 + dtan(fabs(LAT - decl)));
    const double asr = hourAngle(asrAngle, decl);
    const double h[model::PRAYER_COUNT] = {noon - fajr, noon - sun, noon + 2 / 60.0, noon + asr, noon + sun + 1 / 60.0, noon + isha};
    out.valid = true;
    out.year = y;
    out.month = m;
    out.day = d;
    for (int i = 0; i < model::PRAYER_COUNT; i++)
        out.minutes[i] = (uint16_t)constrain((int)lround(h[i] * 60), 0, 24 * 60 - 1);

    // Hijri-Datum nach dem arithmetischen Kalender (kann um einen Tag abweichen)
    long l = jdn(y, m, d) - 1948440 + 10632;
    const long n = (l - 1) / 10631;
    l = l - 10631 * n + 354;
    const long j = ((10985 - l) / 5316) * ((50 * l) / 17719) + (l / 5670) * ((43 * l) / 15238);
    l = l - ((30 - j) / 15) * ((17719 * j) / 50) - (j / 16) * ((15238 * j) / 43) + 29;
    const long hm = (24 * l) / 709;
    out.hijriDay = (int8_t)(l - (709 * hm) / 24);
    out.hijriMonth = (int8_t)hm;
    out.hijriYear = (int16_t)(30 * n + j - 30);
}

// Abstand der Ortszeit zu UTC an diesem Tag (newlib kennt kein tm_gmtoff)
static double tzHours(const struct tm &day)
{
    struct tm t = day;
    t.tm_isdst = -1;
    const time_t s = mktime(&t);
    struct tm g;
    gmtime_r(&s, &g);
    g.tm_isdst = 0;
    return (double)(s - mktime(&g)) / 3600.0 + (t.tm_isdst > 0 ? 1 : 0);
}

static bool forDay(const struct tm &day, model::PrayerDay &out)
{
    out = {};
    computeDay(day.tm_year + 1900, day.tm_mon + 1, day.tm_mday, tzHours(day), out);
    return true;
}

static void nextPrayer(const struct tm &now, const model::PrayerDay &day, model::Prayer &prayer, int32_t &secondsLeft)
{
    const int32_t nowSec = now.tm_hour * 3600 + now.tm_min * 60 + now.tm_sec;
    for (model::Prayer p : model::DAILY_PRAYERS)
        if (day.minutes[p] * 60 > nowSec)
        {
            prayer = p;
            secondsLeft = day.minutes[p] * 60 - nowSec;
            return;
        }
    prayer = model::FAJR;
    secondsLeft = day.minutes[model::FAJR] * 60 + 24 * 3600 - nowSec;
}

// wie prayers::night() auf der Uhr
static bool nightTimes(const struct tm &now, model::NightTimes &out)
{
    out = {};
    auto dayAt = [&](int offset, model::PrayerDay &d) {
        struct tm t = now;
        t.tm_mday += offset;
        t.tm_hour = 12;
        t.tm_isdst = -1;
        mktime(&t);
        return forDay(t, d);
    };
    model::PrayerDay today, tomorrow, evening;
    dayAt(0, today);
    dayAt(1, tomorrow);
    const int32_t nowSec = now.tm_hour * 3600 + now.tm_min * 60 + now.tm_sec;
    const bool before = nowSec < today.minutes[model::FAJR] * 60;
    int32_t frameSec = nowSec;
    int32_t fajr;
    if (before)
    {
        dayAt(-1, evening);
        frameSec += 24 * 3600;
        fajr = today.minutes[model::FAJR] + 24 * 60;
    }
    else
    {
        evening = today;
        fajr = tomorrow.minutes[model::FAJR] + 24 * 60;
    }
    out.maghrib = evening.minutes[model::MAGHRIB];
    out.fajr = fajr;
    out.lengthMin = fajr - out.maghrib;
    if (out.lengthMin <= 0)
        return false;
    out.midnight = out.maghrib + (out.lengthMin + 1) / 2;
    out.lastThird = out.maghrib + (out.lengthMin * 2 + 1) / 3;
    out.sunrise = nowSec < today.minutes[model::SUNRISE] * 60 ? today.minutes[model::SUNRISE]
                                                              : tomorrow.minutes[model::SUNRISE] + 24 * 60;
    out.secondsToLastThird = out.lastThird * 60 - frameSec;
    out.valid = true;
    return true;
}

// ---------- Wetter: Beispiel, bis die Webseite echtes Wetter liefert (sim_set_weather)

static model::Weather s_weather;
static bool s_haveWeather = false;

static model::Weather sampleWeather(bool isDay)
{
    if (s_haveWeather)
    {
        model::Weather w = s_weather;
        w.isDay = isDay;
        return w;
    }
    model::Weather w;
    w.valid = true;
    w.isDay = isDay;
    w.sky = model::Sky::PARTLY_CLOUDY;
    w.temp = 9;
    w.feelsLike = 6;
    w.humidity = 76;
    w.windKmh = 14;
    w.tempMax = 11;
    w.tempMin = 4;
    w.rainChance = 20;
    w.forecast[0] = {model::Sky::PARTLY_CLOUDY, 11, 4};
    w.forecast[1] = {model::Sky::CLEAR, 12, 3};
    w.forecast[2] = {model::Sky::RAIN, 9, 5};
    return w;
}

// ---------- jede Sekunde, wie refreshEverySecond() auf der Uhr

static model::PrayerDay s_today;

static void refreshCalendar(const struct tm &now)
{
    calendar_screen::Hijri h;
    struct tm d = now;
    for (int day = 1; day <= 31; day++)
    {
        d.tm_mday = day;
        struct tm t = d;
        t.tm_isdst = -1;
        mktime(&t);
        if (t.tm_mon != now.tm_mon)
            break;
        model::PrayerDay p;
        forDay(t, p);
        h.day[day - 1] = p.hijriDay;
        h.holiday[day - 1] = model::holidayOf(p.hijriMonth, p.hijriDay) != model::NO_HOLIDAY;
        if (!h.firstMonth)
            h.firstMonth = p.hijriMonth;
        h.lastMonth = p.hijriMonth;
        h.year = p.hijriYear;
    }
    calendar_screen::setMonth(now, h);
}

static int shownDay = -1, moonHour = -1; // -1 erzwingt Neuberechnung (z. B. neuer Ort)

static void everySecond(const struct tm &now)
{
    prayer_screen::setClock(now);
    clock_screen::setClock(now);

    if (now.tm_mday != shownDay)
    {
        shownDay = now.tm_mday;
        forDay(now, s_today);
        theme::setFriday(now.tm_wday == 5);
        prayer_screen::setPrayers(s_today);
        clock_screen::setHijri(s_today);
        const model::Holiday hol = model::holidayOf(s_today.hijriMonth, s_today.hijriDay);
        prayer_screen::setHoliday(hol);
        clock_screen::setHoliday(hol);
        refreshCalendar(now);
        prayer_screen::setAlarm(-1);
        clock_screen::setAlarm(-1);
    }
    if (now.tm_hour != moonHour)
    {
        moonHour = now.tm_hour;
        struct tm t = now;
        moon_screen::update(mktime(&t), s_today);
        const int m = now.tm_hour * 60 + now.tm_min;
        const model::Weather w = sampleWeather(m >= s_today.minutes[model::SUNRISE] && m < s_today.minutes[model::MAGHRIB]);
        prayer_screen::setWeather(w);
        weather_screen::setWeather(w);
    }

    model::WifiInfo wifi;
    fillWifi(wifi); // echter WLAN-Zustand, in main_demo.cpp
    prayer_screen::setWifi(wifi);
    settings_screen::setWifi(wifi, "http://bilal.local", "https://faresbadawi.github.io/adhan-wecker/");

    model::NightTimes n;
    nightTimes(now, n);
    night_screen::set(n);

    model::Prayer next;
    int32_t left;
    nextPrayer(now, s_today, next, left);
    const int32_t nowSec = now.tm_hour * 3600 + now.tm_min * 60 + now.tm_sec;
    const int32_t sunriseSec = s_today.minutes[model::SUNRISE] * 60, fajrSec = s_today.minutes[model::FAJR] * 60;
    if (nowSec >= fajrSec && nowSec < sunriseSec)
    {
        next = model::SUNRISE;
        left = sunriseSec - nowSec;
    }
    prayer_screen::setNext(next, left);
}
