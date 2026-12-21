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
}
