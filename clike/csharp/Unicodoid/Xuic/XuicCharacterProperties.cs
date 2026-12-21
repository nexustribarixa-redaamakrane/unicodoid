namespace Unicodoid.Xuic;

/// <summary>
/// Character property service bound to an <see cref="IEncodingSystem"/>
/// (the managed counterpart of ICU's uchar).
/// </summary>
public sealed class XuicCharacterProperties
{
    private readonly IEncodingSystem _system;

    public XuicCharacterProperties(IEncodingSystem system) =>
        _system = system ?? throw new ArgumentNullException(nameof(system));

    public IEncodingSystem System => _system;

    public XuicStatus GeneralCategory(CharacterValue ch, out UnicodeCategory category) =>
        Xuic.Map(UnicodeProperties.TryGetGeneralCategory(_system, ch, out category));

    public XuicStatus IsAlphabetic(CharacterValue ch, out bool value) =>
        Xuic.Map(UnicodeProperties.TryIsAlphabetic(_system, ch, out value));

    public XuicStatus IsWhitespace(CharacterValue ch, out bool value) =>
        Xuic.Map(UnicodeProperties.TryIsWhitespace(_system, ch, out value));

    public XuicStatus ToUppercase(CharacterValue ch, out CharacterValue result) =>
        Xuic.Map(UnicodeProperties.TryToUppercase(_system, ch, out result));

    public XuicStatus ToLowercase(CharacterValue ch, out CharacterValue result) =>
        Xuic.Map(UnicodeProperties.TryToLowercase(_system, ch, out result));

    public XuicStatus CombiningClass(CharacterValue ch, out int value)
    {
        value = 0;
        if (!_system.HasUnicodeProfile) return XuicStatus.Unsupported;
        if (!_system.UnicodeProfile!.TryToUnicode(ch, out uint scalar))
            return XuicStatus.NotFound;
        value = UnicodeProperties.CombiningClass(scalar);
        return XuicStatus.Ok;
    }

    /// <summary>General category, throwing on failure.</summary>
    public UnicodeCategory GeneralCategory(CharacterValue ch)
    {
        XuicStatus status = GeneralCategory(ch, out UnicodeCategory category);
        Xuic.Check(status);
        return category;
    }
}
