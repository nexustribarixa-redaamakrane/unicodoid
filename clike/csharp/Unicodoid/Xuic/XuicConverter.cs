namespace Unicodoid.Xuic;

/// <summary>
/// One-directional converter between two encoding systems (the managed
/// counterpart of ICU's ucnv).
/// </summary>
public sealed class XuicConverter
{
    private readonly IEncodingSystem _from;
    private readonly IEncodingSystem _to;
    private readonly TranscodeConfig _config;

    public XuicConverter(
        IEncodingSystem from, IEncodingSystem to, TranscodeConfig? config = null)
    {
        _from = from ?? throw new ArgumentNullException(nameof(from));
        _to = to ?? throw new ArgumentNullException(nameof(to));
        _config = config ?? new TranscodeConfig();
    }

    public IEncodingSystem From => _from;
    public IEncodingSystem To => _to;

    /// <summary>
    /// Convert into <paramref name="destination"/>.  On
    /// <see cref="XuicStatus.BufferTooSmall"/>, <paramref name="bytesWritten"/>
    /// receives the required size.
    /// </summary>
    public XuicStatus Convert(
        ReadOnlySpan<byte> input, Span<byte> destination, out int bytesWritten)
    {
        UnicodoidStatus status =
            Transcoding.Bytes(_from, input, _to, destination, out bytesWritten, _config);
        return Xuic.Map(status);
    }

    /// <summary>Convert into a newly allocated array.</summary>
    public byte[] Convert(ReadOnlySpan<byte> input)
    {
        UnicodoidStatus status = Transcoding.Bytes(
            _from, input, _to, Span<byte>.Empty, out int required, _config);
        if (status == UnicodoidStatus.Ok && required == 0) return Array.Empty<byte>();
        if (status != UnicodoidStatus.BufferTooSmall)
            throw new XuicException(Xuic.Map(status));

        byte[] buffer = new byte[required];
        status = Transcoding.Bytes(_from, input, _to, buffer, out int written, _config);
        if (status != UnicodoidStatus.Ok) throw new XuicException(Xuic.Map(status));
        Array.Resize(ref buffer, written);
        return buffer;
    }
}
