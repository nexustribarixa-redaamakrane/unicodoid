namespace Unicodoid.Xuic;

/// <summary>Result of analysing one IDNA label.</summary>
public readonly record struct XuicIdnaInfo(int MappedLength, bool Valid, bool AllAscii);

/// <summary>
/// UTS #46 IDNA processing (the managed counterpart of ICU's uidna).
/// </summary>
public sealed class XuicIdna
{
    /// <summary>UTS #46 disposition of one scalar.</summary>
    public int Disposition(uint cp)
    {
        if (cp > UnicodeScalars.MaxScalar ||
            (cp >= UnicodeScalars.SurrogateMin && cp <= UnicodeScalars.SurrogateMax))
        {
            return Uts46.Disallowed;
        }
        return Uts46.Disposition(cp);
    }

    /// <summary>Map and normalize a label (UTS #46 steps 4-6).</summary>
    public uint[] MapLabel(ReadOnlySpan<uint> input) => Uts46.Map(input);

    /// <summary>Map and normalize into a caller-provided buffer.</summary>
    public XuicStatus MapLabel(
        ReadOnlySpan<uint> input, Span<uint> destination, out int length)
    {
        uint[] mapped = Uts46.Map(input);
        length = mapped.Length;
        if (mapped.Length > destination.Length) return XuicStatus.BufferTooSmall;
        mapped.CopyTo(destination);
        return XuicStatus.Ok;
    }

    /// <summary>Analyse a label: mapped length, validity and ASCII-ness.</summary>
    public XuicStatus LabelInfo(ReadOnlySpan<uint> label, out XuicIdnaInfo info)
    {
        uint[] mapped = Uts46.Map(label);
        bool allAscii = true;
        foreach (uint cp in mapped)
        {
            if (cp >= 0x80)
            {
                allAscii = false;
                break;
            }
        }
        info = new XuicIdnaInfo(mapped.Length, Uts46.CheckLabel(mapped), allAscii);
        return XuicStatus.Ok;
    }
}
