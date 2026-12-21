using System.Runtime.CompilerServices;
using Unicodoid.Systems;
using Unicodoid.Xuic;

namespace Unicodoid.Tests;

internal static partial class Program
{
    private static void CheckXuic(
        XuicStatus actual,
        XuicStatus expected,
        [CallerArgumentExpression("actual")] string expression = "",
        [CallerLineNumber] int line = 0)
    {
        ++s_checks;
        if (actual == expected) return;
        Console.Error.WriteLine(
            $"FAIL XuicTests.cs:{line}: {expression} returned {actual}, expected {expected}");
        ++s_failures;
    }

    private static void TestXuic()
    {
        IEncodingSystem utf8 = Utf8System.Instance;
        IEncodingSystem utf16 = Utf16LeSystem.Instance;
        IEncodingSystem ascii = AsciiSystem.Instance;
        IEncodingSystem conlang = KupoConlangSystem.Instance;

        // ---- core ----
        Check(global::Unicodoid.Xuic.Xuic.Version == "0.1.0", "xuic version");
        Check(global::Unicodoid.Xuic.Xuic.StatusName(XuicStatus.NotFound) == "not found",
            "xuic status name");

        // ---- registry ----
        {
            var registry = new XuicRegistry();
            Check(registry.Count == 0, "xuic registry empty");
            int opens = 0;
            registry.Register(XuicServiceKind.Property, "custom", (system, _) =>
            {
                ++opens;
                return system;
            });
            Check(registry.Count == 1, "xuic registry count");
            object? handle = registry.Open(XuicServiceKind.Property, "custom", utf8);
            Check(ReferenceEquals(handle, utf8), "xuic registry custom handle");
            Check(opens == 1, "xuic registry custom opens");
            // Re-registration replaces instead of growing the registry.
            registry.Register(XuicServiceKind.Property, "custom", (system, _) => system);
            Check(registry.Count == 1, "xuic registry replaces");
            registry.Reset();
            Check(registry.Count == 0, "xuic registry reset");

            // The built-in property service is stateless: the handle is the system.
            Check(ReferenceEquals(registry.Open(XuicServiceKind.Property, null, utf8), utf8),
                "xuic registry property default");
            object? normalizerHandle = registry.Open(
                XuicServiceKind.Normalizer, null, utf8, NormalizationForm.Nfc);
            Check(normalizerHandle is XuicNormalizer, "xuic registry normalizer default");
            bool threw = false;
            try
            {
                registry.Open(XuicServiceKind.Normalizer, null, utf8);
            }
            catch (XuicException error)
            {
                threw = error.Status == XuicStatus.InvalidArgument;
            }
            Check(threw, "xuic registry normalizer needs options");
            threw = false;
            try
            {
                registry.Open(XuicServiceKind.Collator, null, utf8);
            }
            catch (XuicException error)
            {
                threw = error.Status == XuicStatus.Unsupported;
            }
            Check(threw, "xuic registry unsupported default");

            // The registry holds at most 64 factories, like the C reference.
            var full = new XuicRegistry();
            for (int i = 0; i < 64; ++i)
                full.Register(XuicServiceKind.Set, $"s{i}", (system, _) => system);
            threw = false;
            try
            {
                full.Register(XuicServiceKind.Set, "overflow", (system, _) => system);
            }
            catch (XuicException error)
            {
                threw = error.Status == XuicStatus.Unsupported;
            }
            Check(threw, "xuic registry capacity");
        }

        // ---- normalization ----
        var normalizer = new XuicNormalizer(utf8, NormalizationForm.Nfc);
        byte[] nfc = normalizer.Normalize(new byte[] { 0x41, 0xCC, 0x81 });
        CheckBytes(nfc, new byte[] { 0xC3, 0x81 }, "xuic nfc");
        Check(normalizer.IsNormalized(nfc), "xuic nfc normalized");
        Check(!normalizer.IsNormalized(new byte[] { 0x41, 0xCC, 0x81 }), "xuic nfc not normalized");

        // ---- character properties ----
        var properties = new XuicCharacterProperties(utf8);
        Check(properties.GeneralCategory('A') == UnicodeCategory.UppercaseLetter,
            "xuic category");
        CheckXuic(properties.IsAlphabetic('A', out bool alphabetic), XuicStatus.Ok,
            "xuic is alphabetic");
        Check(alphabetic, "xuic alphabetic");
        CheckXuic(properties.IsWhitespace(' ', out bool whitespace), XuicStatus.Ok,
            "xuic is whitespace");
        Check(whitespace, "xuic whitespace");
        CheckXuic(properties.ToUppercase('a', out CharacterValue upper), XuicStatus.Ok,
            "xuic toupper");
        Check(upper == 'A', "xuic toupper value");
        CheckXuic(properties.ToLowercase('A', out CharacterValue lower), XuicStatus.Ok,
            "xuic tolower");
        Check(lower == 'a', "xuic tolower value");
        CheckXuic(properties.CombiningClass(0x0301, out int combining), XuicStatus.Ok,
            "xuic combining class");
        Check(combining == 230, "xuic combining class value");
        CheckXuic(properties.GeneralCategory(0x110000, out _), XuicStatus.NotFound,
            "xuic category out of profile");
        CheckXuic(new XuicCharacterProperties(conlang).GeneralCategory('A', out _),
            XuicStatus.Unsupported, "xuic category conlang");

        // ---- converter ----
        var forward = new XuicConverter(utf8, utf16);
        byte[] text = { 0x41, 0xE5, 0xAD, 0x97 };
        byte[] converted = forward.Convert(text);
        CheckBytes(converted, new byte[] { 0x41, 0x00, 0x57, 0x5B }, "xuic convert utf16");
        Check(ReferenceEquals(forward.From, utf8), "xuic converter from");
        Check(ReferenceEquals(forward.To, utf16), "xuic converter to");

        var reverse = new XuicConverter(utf16, utf8);
        CheckBytes(reverse.Convert(converted), text, "xuic convert round trip");

        var toAscii = new XuicConverter(utf8, ascii);
        CheckXuic(toAscii.Convert(new byte[] { 0xC3, 0xA9 }, Span<byte>.Empty, out _),
            XuicStatus.NotFound, "xuic convert strict unmappable");

        // ---- sets ----
        var set = new XuicSet();
        CheckXuic(set.Add(0x41), XuicStatus.Ok, "xuic set add");
        CheckXuic(set.AddRange(0x110000, 0x11FFFF), XuicStatus.Ok, "xuic set add range");
        Check(set.Contains(0x41) && set.Contains(0x110005), "xuic set contains");
        Check(!set.Contains(0x42), "xuic set not contains");
        Check(set.RangeCount == 2, "xuic set range count");
        Check(set.Size == 1 + 0x10000, "xuic set size");
        CheckXuic(set.Add(0x42), XuicStatus.Ok, "xuic set add 42");
        CheckXuic(set.AddRange(0x43, 0x100), XuicStatus.Ok, "xuic set add 43-100");
        Check(set.RangeCount == 2, "xuic set merged");
        CheckXuic(set.AddRange(0x10FFFF, 0x10FFFF), XuicStatus.Ok, "xuic set adjacent");
        Check(set.RangeCount == 2, "xuic set adjacent merged");
        CheckXuic(set.RemoveRange(0x110000, 0x11000F), XuicStatus.Ok, "xuic set remove");
        Check(!set.Contains(0x110000) && set.Contains(0x110010), "xuic set removed");
        CheckXuic(set.AddRange(ulong.MaxValue, ulong.MaxValue), XuicStatus.Ok,
            "xuic set max");
        Check(set.Contains(ulong.MaxValue), "xuic set max contains");
        Check(set.TryRangeAt(0, out ulong firstStart, out _) && firstStart == 0x41,
            "xuic set range at");
        Check(!set.TryRangeAt(set.RangeCount, out _, out _), "xuic set range out of bounds");
        CheckXuic(set.AddRange(2, 1), XuicStatus.InvalidArgument, "xuic set invalid range");

        var other = new XuicSet();
        CheckXuic(other.AddRange(0x41, 0x100), XuicStatus.Ok, "xuic set other");
        set.Intersect(other);
        Check(set.Contains(0x41) && !set.Contains(0x110010), "xuic set intersect");
        CheckXuic(set.Complement(0x40, 0x50), XuicStatus.Ok, "xuic set complement");
        Check(!set.Contains(0x41) && set.Contains(0x40) && !set.Contains(0x50),
            "xuic set complement result");

        // ---- collation ----
        var collator = new XuicCollator(utf8);
        Check(collator.Compare("a"u8, "b"u8) < 0, "xuic collate a<b");
        Check(collator.Compare("a"u8, "a"u8) == 0, "xuic collate a==a");
        byte[] keyA = collator.SortKey("a"u8);
        byte[] keyB = collator.SortKey("b"u8);
        Check(keyA.AsSpan().SequenceCompareTo(keyB) < 0, "xuic sort keys");
        CheckXuic(collator.SortKey("a"u8, Span<byte>.Empty, out int requiredKey),
            XuicStatus.BufferTooSmall, "xuic sort key too small");
        Check(requiredKey > 0, "xuic sort key required");
        Check(ThrowsXuic(XuicStatus.Unsupported,
            () => new XuicCollator(conlang)), "xuic collator conlang");

        // ---- break iteration ----
        var iterator = new XuicBreakIterator(utf8, "ab cd"u8, BoundaryType.Word);
        Check(iterator.BoundaryType == BoundaryType.Word, "xuic break type");
        int segments = 0;
        while (iterator.Next(out _)) ++segments;
        Check(segments > 0, "xuic break segments");

        // ---- resource bundles ----
        var bundle = new XuicResourceBundle();
        CheckXuic(bundle.PutString("locale", "en-US"), XuicStatus.Ok, "xuic bundle put");
        CheckXuic(bundle.PutInt("version", 18), XuicStatus.Ok, "xuic bundle put int");
        CheckXuic(bundle.PutString("locale", "fr-FR"), XuicStatus.Ok, "xuic bundle replace");
        Check(bundle.Count == 2, "xuic bundle count");
        Check(bundle.GetString("locale", "?") == "fr-FR", "xuic bundle get");
        Check(bundle.GetString("missing", "?") == "?", "xuic bundle fallback");
        Check(bundle.TryGetInt("version", out long number) && number == 18,
            "xuic bundle get int");
        Check(!bundle.TryGetInt("locale", out _), "xuic bundle wrong kind");
        Check(bundle.Type("locale") == XuicResourceType.String, "xuic bundle type");
        Check(bundle.Type("missing") == XuicResourceType.None, "xuic bundle missing type");

        // ---- number formatting ----
        var numbers = new XuicNumberFormatter("en");
        Check(numbers.GroupSeparator == ",", "xuic group separator");
        Check(numbers.DecimalSeparator == ".", "xuic decimal separator");
        Check(numbers.FormatInt64(1234567) == "1,234,567", "xuic format grouped");
        Check(numbers.FormatInt64(-42) == "-42", "xuic format negative");
        Check(numbers.FormatInt64(0) == "0", "xuic format zero");
        CheckXuic(numbers.FormatInt64(1234567, new char[4], out int requiredNumber),
            XuicStatus.BufferTooSmall, "xuic format too small");
        Check(requiredNumber >= 9, "xuic format required");
        Check(new XuicNumberFormatter().FormatInt64(1234567) == "1,234,567",
            "xuic format root");

        // ---- date formatting ----
        var dates = new XuicDateFormatter("en", "yyyy-MM-dd");
        var datetime = new XuicDateTime(2026, 12, 20, 13, 45, 7);
        Check(dates.Pattern == "yyyy-MM-dd", "xuic date pattern");
        Check(dates.CalendarName.Length > 0, "xuic date calendar");
        Check(dates.Format(datetime) == "2026-12-20", "xuic date format");
        Check(new XuicDateFormatter().Format(datetime) == "2026-12-20 13:45:07",
            "xuic date default");

        // ---- message formatting ----
        var message = new XuicMessageFormatter("en", "Hello {0}, you have {1} items");
        Check(message.Locale == "en", "xuic message locale");
        Check(message.Format(42, 3) == "Hello 42, you have 3 items", "xuic message format");
        CheckXuic(message.Format(new long[] { 42 }, Span<char>.Empty, out _),
            XuicStatus.InvalidArgument, "xuic message missing arg");
        var quoted = new XuicMessageFormatter("en", "'{0}' and {0}");
        Check(quoted.Format(7) == "{0} and 7", "xuic message quoted");

        // ---- calendar ----
        var calendar = new XuicCalendar("en");
        Check(calendar.CalendarName.Length > 0, "xuic calendar name");
        Check(calendar.FirstDayOfWeek is >= 0 and <= 6, "xuic first weekday");
        Check(calendar.MonthCount == 12, "xuic month count");
        Check(calendar.DaysInMonth(2, false) == 28, "xuic feb");
        Check(calendar.DaysInMonth(2, true) == 29, "xuic feb leap");

        // ---- regex property escapes ----
        var regex = new XuicRegex("\\p{Lu}");
        Check(regex.Pattern == "\\p{Lu}", "xuic regex pattern");
        Check(regex.Matches(utf8, 'A'), "xuic regex upper matches");
        Check(!regex.Matches(utf8, 'a'), "xuic regex upper rejects");
        Check(ThrowsXuic(XuicStatus.InvalidArgument, () => new XuicRegex("not an escape")),
            "xuic regex invalid");
        var negated = new XuicRegex("\\P{Lu}");
        Check(negated.Matches(utf8, 'a'), "xuic regex negated matches");
        Check(!negated.Matches(utf8, 'A'), "xuic regex negated rejects");
        CheckXuic(negated.Matches(utf8, 0x110000, out _), XuicStatus.NotFound,
            "xuic regex out of profile");

        // ---- IDNA ----
        var idna = new XuicIdna();
        uint[] label = { 'a', 'b', 'c' };
        Check(idna.Disposition('A') == Uts46.Mapped, "xuic idna disposition");
        Check(idna.Disposition(0x110000) == Uts46.Disallowed, "xuic idna disallowed");
        uint[] mapped = idna.MapLabel(label);
        Check(mapped.Length == 3 && mapped[0] == 'a', "xuic idna map");
        CheckXuic(idna.LabelInfo(label, out XuicIdnaInfo info), XuicStatus.Ok,
            "xuic idna label info");
        Check(info.Valid, "xuic idna valid");
        Check(info.MappedLength == mapped.Length, "xuic idna mapped length");
        Check(info.AllAscii, "xuic idna ascii");
        CheckXuic(idna.MapLabel(new uint[] { 'A', 'A', 'A', 'A' }, new uint[3], out _),
            XuicStatus.BufferTooSmall, "xuic idna map too small");

        // ---- spoof / confusables ----
        var spoof = new XuicSpoof();
        uint[] one = { 'l' };
        Check(spoof.AreConfusable(one, one), "xuic confusable self");
        uint[] skeleton = spoof.Skeleton(one);
        Check(skeleton.Length > 0, "xuic skeleton");
        uint[] buffer = new uint[skeleton.Length];
        Check(spoof.Skeleton(one, buffer) == skeleton.Length, "xuic skeleton into");

        // ---- transliteration ----
        var transliterator = new XuicTransliterator("Any-Null");
        uint[] cafe = { 'c', 'a', 'f', 0xE9 };
        Check(transliterator.Id == "Any-Null", "xuic translit id");
        Check(transliterator.Transliterate(cafe).AsSpan().SequenceEqual(cafe),
            "xuic translit identity");
        CheckXuic(transliterator.AddRule(0xE9, new uint[] { 'e' }), XuicStatus.Ok,
            "xuic translit rule");
        Check(transliterator.RuleCount == 1, "xuic translit rule count");
        uint[] transliterated = transliterator.Transliterate(cafe);
        Check(transliterated[3] == 'e', "xuic translit applied");
        CheckXuic(transliterator.Transliterate(cafe, new uint[2], out _),
            XuicStatus.BufferTooSmall, "xuic translit too small");
        CheckXuic(transliterator.Transliterate(cafe, new uint[8], out int written),
            XuicStatus.Ok, "xuic translit into");
        Check(written == 4, "xuic translit written");
    }

    private static bool ThrowsXuic(XuicStatus expected, Action action)
    {
        try
        {
            action();
            return false;
        }
        catch (XuicException error)
        {
            return error.Status == expected;
        }
    }
}
