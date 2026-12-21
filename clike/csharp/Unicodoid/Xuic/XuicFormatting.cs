using System.Text;

namespace Unicodoid.Xuic;

/// <summary>
/// Locale-aware number formatting (the managed counterpart of ICU's unum).
/// </summary>
public sealed class XuicNumberFormatter
{
    private readonly Cldr.NumberSymbols _symbols;

    public XuicNumberFormatter(string? region = null) =>
        _symbols = Cldr.GetNumberSymbols(region);

    public string GroupSeparator => _symbols.Group;
    public string DecimalSeparator => _symbols.Decimal;
    public string MinusSign => _symbols.Minus;

    /// <summary>Format a signed 64-bit integer with grouping every three digits.</summary>
    public string FormatInt64(long value)
    {
        var builder = new StringBuilder(24);
        if (value < 0) builder.Append(_symbols.Minus);

        ulong magnitude = value < 0 ? (ulong)(-(value + 1)) + 1 : (ulong)value;
        Span<char> digits = stackalloc char[20];
        int n = 0;
        do
        {
            digits[n++] = (char)('0' + (int)(magnitude % 10));
            magnitude /= 10;
        } while (magnitude != 0);

        for (int i = n - 1; i >= 0; --i)
        {
            builder.Append(digits[i]);
            if (i > 0 && i % 3 == 0) builder.Append(_symbols.Group);
        }
        return builder.ToString();
    }

    /// <summary>Format into a caller-provided buffer.</summary>
    public XuicStatus FormatInt64(long value, Span<char> destination, out int charsWritten)
    {
        string text = FormatInt64(value);
        charsWritten = text.Length;
        if (text.Length > destination.Length) return XuicStatus.BufferTooSmall;
        text.AsSpan().CopyTo(destination);
        return XuicStatus.Ok;
    }
}

/// <summary>Calendar fields to format.  Month and day are 1-based.</summary>
public readonly record struct XuicDateTime(
    int Year, int Month, int Day, int Hour, int Minute, int Second);

/// <summary>
/// Date/time pattern formatting (the managed counterpart of ICU's udat).
/// </summary>
public sealed class XuicDateFormatter
{
    public const string DefaultPattern = "yyyy-MM-dd HH:mm:ss";

    private readonly string _pattern;
    private readonly string _calendar;

    public XuicDateFormatter(string? locale = null, string? pattern = null)
    {
        _pattern = pattern ?? DefaultPattern;
        _calendar = Cldr.Calendar(locale ?? "en");
    }

    public string Pattern => _pattern;
    public string CalendarName => _calendar;

    /// <summary>Format a date/time.</summary>
    public string Format(XuicDateTime datetime)
    {
        var builder = new StringBuilder(_pattern.Length + 8);
        bool quoted = false;
        int i = 0;
        while (i < _pattern.Length)
        {
            char c = _pattern[i];
            if (c == '\'')
            {
                quoted = !quoted;
                ++i;
                continue;
            }
            if (!quoted && c is 'y' or 'M' or 'd' or 'H' or 'm' or 's')
            {
                int width = 0;
                while (i + width < _pattern.Length && _pattern[i + width] == c) ++width;
                AppendNumber(builder, FieldValue(datetime, c), width);
                i += width;
                continue;
            }
            builder.Append(c);
            ++i;
        }
        return builder.ToString();
    }

    /// <summary>Format into a caller-provided buffer.</summary>
    public XuicStatus Format(
        XuicDateTime datetime, Span<char> destination, out int charsWritten)
    {
        string text = Format(datetime);
        charsWritten = text.Length;
        if (text.Length > destination.Length) return XuicStatus.BufferTooSmall;
        text.AsSpan().CopyTo(destination);
        return XuicStatus.Ok;
    }

    private static int FieldValue(XuicDateTime datetime, char field) => field switch
    {
        'y' => datetime.Year,
        'M' => datetime.Month,
        'd' => datetime.Day,
        'H' => datetime.Hour,
        'm' => datetime.Minute,
        's' => datetime.Second,
        _ => 0,
    };

    private static void AppendNumber(StringBuilder builder, int value, int width)
    {
        uint magnitude = value < 0 ? 0u : (uint)value;
        string digits = magnitude.ToString(System.Globalization.CultureInfo.InvariantCulture);
        if (digits.Length < width) builder.Append('0', width - digits.Length);
        builder.Append(digits);
    }
}

/// <summary>
/// Message pattern formatting with integer arguments (the managed
/// counterpart of ICU's umsg).
/// </summary>
public sealed class XuicMessageFormatter
{
    private readonly string _pattern;
    private readonly string _locale;

    public XuicMessageFormatter(string? locale, string pattern)
    {
        _pattern = pattern ?? throw new ArgumentNullException(nameof(pattern));
        _locale = locale ?? "";
    }

    public string Pattern => _pattern;
    public string Locale => _locale;

    /// <summary>Format the pattern with integer arguments.</summary>
    public XuicStatus Format(
        ReadOnlySpan<long> args, Span<char> destination, out int charsWritten)
    {
        charsWritten = 0;
        var builder = new StringBuilder(_pattern.Length + 8);
        bool quoted = false;
        int i = 0;
        while (i < _pattern.Length)
        {
            char c = _pattern[i];
            if (c == '\'')
            {
                if (i + 1 < _pattern.Length && _pattern[i + 1] == '\'')
                {
                    builder.Append('\'');
                    i += 2;
                    continue;
                }
                quoted = !quoted;
                ++i;
                continue;
            }

            if (!quoted && c == '{')
            {
                int index = 0;
                bool any = false;
                int j = i + 1;
                while (j < _pattern.Length && _pattern[j] >= '0' && _pattern[j] <= '9')
                {
                    index = index * 10 + (_pattern[j] - '0');
                    any = true;
                    ++j;
                }
                if (any && j < _pattern.Length && _pattern[j] == '}')
                {
                    if (index >= args.Length) return XuicStatus.InvalidArgument;
                    builder.Append(args[index].ToString(
                        System.Globalization.CultureInfo.InvariantCulture));
                    i = j + 1;
                    continue;
                }
            }

            builder.Append(c);
            ++i;
        }

        string text = builder.ToString();
        charsWritten = text.Length;
        if (text.Length > destination.Length) return XuicStatus.BufferTooSmall;
        text.AsSpan().CopyTo(destination);
        return XuicStatus.Ok;
    }

    /// <summary>Format the pattern into a new string.</summary>
    public string Format(params long[] args)
    {
        XuicStatus status = Format(args, Span<char>.Empty, out int required);
        if (status == XuicStatus.Ok && required == 0) return "";
        if (status != XuicStatus.BufferTooSmall) Xuic.Check(status);
        char[] buffer = new char[required];
        Xuic.Check(Format(args, buffer, out int written));
        return new string(buffer, 0, written);
    }
}
