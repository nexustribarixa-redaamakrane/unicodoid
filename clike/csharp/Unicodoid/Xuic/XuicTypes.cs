namespace Unicodoid.Xuic;

/// <summary>Status codes of the XUIC services (ICU UErrorCode shape).</summary>
public enum XuicStatus
{
    Ok = 0,
    InvalidArgument = -1,
    BufferTooSmall = -2,
    Unsupported = -3,
    NotFound = -4,
    Allocation = -5,
    Internal = -6,
}

/// <summary>Service families, mirroring ICU's module families.</summary>
public enum XuicServiceKind
{
    Property,
    Normalizer,
    Converter,
    Collator,
    BreakIterator,
    Set,
}

/// <summary>Exception carrying an XUIC status code.</summary>
public sealed class XuicException : Exception
{
    public XuicException(XuicStatus status)
        : base(Xuic.StatusName(status)) => Status = status;

    public XuicException(XuicStatus status, string message)
        : base(message) => Status = status;

    public XuicStatus Status { get; }
}

/// <summary>XUIC version and status helpers.</summary>
public static class Xuic
{
    public const string Version = "0.1.0";

    public static string StatusName(XuicStatus status) => status switch
    {
        XuicStatus.Ok => "ok",
        XuicStatus.InvalidArgument => "invalid argument",
        XuicStatus.BufferTooSmall => "buffer too small",
        XuicStatus.Unsupported => "unsupported",
        XuicStatus.NotFound => "not found",
        XuicStatus.Allocation => "allocation failed",
        _ => "internal error",
    };

    /// <summary>Translate an SDK status into the XUIC status model.</summary>
    internal static XuicStatus Map(UnicodoidStatus status) => status switch
    {
        UnicodoidStatus.Ok => XuicStatus.Ok,
        UnicodoidStatus.BufferTooSmall => XuicStatus.BufferTooSmall,
        UnicodoidStatus.Unsupported => XuicStatus.Unsupported,
        UnicodoidStatus.UnmappableChar or UnicodoidStatus.NotFound =>
            XuicStatus.NotFound,
        UnicodoidStatus.InvalidParam or UnicodoidStatus.InvalidCodeUnit or
            UnicodoidStatus.IncompleteSequence => XuicStatus.InvalidArgument,
        UnicodoidStatus.AllocationFailed => XuicStatus.Allocation,
        _ => XuicStatus.Internal,
    };

    /// <summary>Throw a <see cref="XuicException"/> when the status is an error.</summary>
    internal static void Check(XuicStatus status)
    {
        if (status != XuicStatus.Ok) throw new XuicException(status);
    }
}
