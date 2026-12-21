namespace Unicodoid.Xuic;

/// <summary>
/// UTS #39 spoof/confusable detection (the managed counterpart of ICU's
/// uspoof).
/// </summary>
public sealed class XuicSpoof
{
    /// <summary>Write the skeleton into <paramref name="output"/>; returns the required length.</summary>
    public int Skeleton(ReadOnlySpan<uint> cps, Span<uint> output) =>
        Uts39.Skeleton(cps, output);

    /// <summary>Confusable skeleton of a scalar sequence.</summary>
    public uint[] Skeleton(ReadOnlySpan<uint> cps) => Uts39.Skeleton(cps);

    /// <summary>True when two scalar sequences share a skeleton.</summary>
    public bool AreConfusable(ReadOnlySpan<uint> a, ReadOnlySpan<uint> b) =>
        Uts39.AreConfusable(a, b);
}
