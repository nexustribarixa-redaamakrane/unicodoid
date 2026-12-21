namespace Unicodoid.Xuic;

/// <summary>
/// Normalization service bound to an <see cref="IEncodingSystem"/>
/// (the managed counterpart of ICU's unorm2).
/// </summary>
public sealed class XuicNormalizer
{
    private readonly IEncodingSystem _system;
    private readonly NormalizationForm _form;

    public XuicNormalizer(IEncodingSystem system, NormalizationForm form)
    {
        _system = system ?? throw new ArgumentNullException(nameof(system));
        if (form == NormalizationForm.Custom)
            throw new ArgumentOutOfRangeException(nameof(form), "custom form is not supported");
        _form = form;
    }

    public IEncodingSystem System => _system;

    public NormalizationForm Form => _form;

    /// <summary>
    /// Normalizes <paramref name="input"/> into <paramref name="destination"/>.
    /// </summary>
    public XuicStatus Normalize(
        ReadOnlySpan<byte> input, Span<byte> destination, out int bytesWritten)
    {
        UnicodoidStatus status =
            Normalization.Normalize(_system, input, _form, destination, out bytesWritten);
        return Map(status);
    }

    /// <summary>Normalizes into a newly allocated array.</summary>
    public byte[] Normalize(ReadOnlySpan<byte> input) =>
        Normalization.Normalize(_system, input, _form);

    /// <summary>True when the buffer is already in this form.</summary>
    public bool IsNormalized(ReadOnlySpan<byte> input)
    {
        byte[] normalized = Normalize(input);
        return normalized.AsSpan().SequenceEqual(input);
    }

    private static XuicStatus Map(UnicodoidStatus status) => status switch
    {
        UnicodoidStatus.Ok => XuicStatus.Ok,
        UnicodoidStatus.BufferTooSmall => XuicStatus.BufferTooSmall,
        UnicodoidStatus.Unsupported => XuicStatus.Unsupported,
        UnicodoidStatus.InvalidParam => XuicStatus.InvalidArgument,
        UnicodoidStatus.AllocationFailed => XuicStatus.Allocation,
        _ => XuicStatus.Internal,
    };
}
