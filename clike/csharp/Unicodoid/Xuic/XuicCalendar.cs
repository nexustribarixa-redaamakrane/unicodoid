namespace Unicodoid.Xuic;

/// <summary>
/// Calendar data for a locale (the managed counterpart of ICU's ucal).
/// </summary>
public sealed class XuicCalendar
{
    private readonly string _locale;

    public XuicCalendar(string? locale = null) => _locale = locale ?? "";

    public string Locale => _locale;

    private string EffectiveLocale => _locale.Length == 0 ? "en" : _locale;

    /// <summary>Calendar name (e.g. "gregory").</summary>
    public string CalendarName => Cldr.Calendar(EffectiveLocale);

    /// <summary>First day of the week (0 = Sunday .. 6 = Saturday).</summary>
    public int FirstDayOfWeek => Cldr.FirstWeekday(EffectiveLocale);

    /// <summary>Number of months in a year.</summary>
    public int MonthCount => Cldr.MonthCount(EffectiveLocale);

    /// <summary>Number of days in a month (1-based month, leap-year flag).</summary>
    public int DaysInMonth(int month, bool leap) => Cldr.DayCount(EffectiveLocale, month, leap);
}
