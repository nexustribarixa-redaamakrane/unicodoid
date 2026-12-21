namespace Unicodoid.Xuic;

/// <summary>
/// Collation service bound to an <see cref="IEncodingSystem"/>
/// (the managed counterpart of ICU's ucol).
/// </summary>
public sealed class XuicCollator
{
    private readonly IEncodingSystem _system;
    private readonly CollationOptions _options;

    public XuicCollator(IEncodingSystem system, CollationOptions? options = null)
    {
        _system = system ?? throw new ArgumentNullException(nameof(system));
        if (!system.HasUnicodeProfile) throw new XuicException(XuicStatus.Unsupported);
        _options = options ?? CollationOptions.Default;
    }

    public IEncodingSystem System => _system;
    public CollationOptions Options => _options;

    /// <summary>Compare two encoded buffers.</summary>
    public XuicStatus Compare(ReadOnlySpan<byte> a, ReadOnlySpan<byte> b, out int result)
    {
        result = 0;
        XuicStatus status = ToText(a, out TextString? sa);
        if (status != XuicStatus.Ok) return status;
        status = ToText(b, out TextString? sb);
        if (status != XuicStatus.Ok) return status;
        return Xuic.Map(Collation.TryCompare(sa!, sb!, _options, out result));
    }

    /// <summary>Compare two encoded buffers, throwing on failure.</summary>
    public int Compare(ReadOnlySpan<byte> a, ReadOnlySpan<byte> b)
    {
        XuicStatus status = Compare(a, b, out int result);
        Xuic.Check(status);
        return result;
    }

    /// <summary>
    /// Binary sort key.  On <see cref="XuicStatus.BufferTooSmall"/>,
    /// <paramref name="bytesWritten"/> receives the required size.
    /// </summary>
    public XuicStatus SortKey(
        ReadOnlySpan<byte> input, Span<byte> destination, out int bytesWritten)
    {
        bytesWritten = 0;
        XuicStatus status = ToText(input, out TextString? text);
        if (status != XuicStatus.Ok) return status;
        return Xuic.Map(
            Collation.TryGetSortKey(text!, _options, destination, out bytesWritten));
    }

    /// <summary>Binary sort key for a buffer, allocating the result.</summary>
    public byte[] SortKey(ReadOnlySpan<byte> input)
    {
        XuicStatus status = ToText(input, out TextString? text);
        Xuic.Check(status);
        return Collation.GetSortKey(text!, _options);
    }

    private XuicStatus ToText(ReadOnlySpan<byte> data, out TextString? text) =>
        Xuic.Map(TextString.TryFromBytes(_system, data, out text));
}
