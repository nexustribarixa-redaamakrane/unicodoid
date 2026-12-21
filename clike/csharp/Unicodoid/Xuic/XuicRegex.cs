namespace Unicodoid.Xuic;

/// <summary>
/// UTS #18 property-escape matcher (the managed counterpart of ICU's uregex).
/// </summary>
public sealed class XuicRegex
{
    private readonly string _pattern;

    public XuicRegex(string pattern)
    {
        if (pattern is null || !Uts18.IsValidEscape(pattern))
            throw new XuicException(XuicStatus.InvalidArgument);
        _pattern = pattern;
    }

    public string Pattern => _pattern;

    /// <summary>Test one character value against the pattern.</summary>
    public XuicStatus Matches(
        IEncodingSystem system, CharacterValue ch, out bool result)
    {
        result = false;
        if (system is null) return XuicStatus.InvalidArgument;
        if (!system.HasUnicodeProfile) return XuicStatus.Unsupported;
        if (!system.UnicodeProfile!.TryToUnicode(ch, out uint scalar))
            return XuicStatus.NotFound;
        int kind = Uts18.PropertyMatch(_pattern, scalar);
        if (kind == Uts18.Invalid) return XuicStatus.InvalidArgument;
        result = kind != Uts18.None;
        return XuicStatus.Ok;
    }

    /// <summary>Test one character value, throwing on failure.</summary>
    public bool Matches(IEncodingSystem system, CharacterValue ch)
    {
        XuicStatus status = Matches(system, ch, out bool result);
        Xuic.Check(status);
        return result;
    }
}
