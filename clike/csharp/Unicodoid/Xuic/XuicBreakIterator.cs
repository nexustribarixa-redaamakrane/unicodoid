namespace Unicodoid.Xuic;

/// <summary>
/// Segment iterator over immutable text (the managed counterpart of ICU's
/// ubrk).
/// </summary>
public sealed class XuicBreakIterator
{
    private readonly Segmenter _segmenter;

    public XuicBreakIterator(
        IEncodingSystem system, ReadOnlySpan<byte> text, BoundaryType boundaryType)
    {
        UnicodoidStatus status =
            Segmenter.TryCreate(system, text, boundaryType, out Segmenter? segmenter);
        if (status != UnicodoidStatus.Ok || segmenter is null)
            throw new XuicException(Xuic.Map(status));
        _segmenter = segmenter;
    }

    public BoundaryType BoundaryType => _segmenter.BoundaryType;
    public IEncodingSystem EncodingSystem => _segmenter.EncodingSystem;

    /// <summary>Produce the next segment; false at end of input.</summary>
    public bool Next(out TextSegment segment) => _segmenter.Next(out segment);

    /// <summary>All remaining segments.</summary>
    public TextSegment[] ToArray() => _segmenter.ToArray();
}
