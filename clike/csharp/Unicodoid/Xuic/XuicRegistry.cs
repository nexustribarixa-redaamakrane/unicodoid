namespace Unicodoid.Xuic;

/// <summary>Factory for a registered XUIC service.</summary>
/// <param name="system">Encoding system the service operates on.</param>
/// <param name="options">Service-specific options (may be null).</param>
public delegate object? XuicServiceFactory(IEncodingSystem system, object? options);

/// <summary>
/// Extensible service registry (the "eXtensible" part of XUIC): the managed
/// counterpart of the C <c>xuic_register_service</c> / <c>xuic_open_service</c>.
/// </summary>
public sealed class XuicRegistry
{
    /// <summary>Capacity shared with the C reference registry.</summary>
    private const int MaxServices = 64;

    private sealed class Entry
    {
        public XuicServiceKind Kind;
        public string Id = string.Empty;
        public XuicServiceFactory Factory = null!;
    }

    private readonly List<Entry> _entries = new();

    /// <summary>Number of registered factories (excluding built-in defaults).</summary>
    public int Count => _entries.Count;

    /// <summary>
    /// Register a factory for a service id. A later registration for the same
    /// (kind, id) replaces the earlier one.
    /// </summary>
    public void Register(XuicServiceKind kind, string id, XuicServiceFactory factory)
    {
        ArgumentNullException.ThrowIfNull(id);
        ArgumentNullException.ThrowIfNull(factory);
        if (!Enum.IsDefined(kind))
            throw new XuicException(XuicStatus.InvalidArgument, "unknown service kind");
        foreach (Entry entry in _entries)
        {
            if (entry.Kind == kind && entry.Id == id)
            {
                entry.Factory = factory; // replace
                return;
            }
        }
        if (_entries.Count >= MaxServices)
            throw new XuicException(XuicStatus.Unsupported, "registry is full");
        _entries.Add(new Entry { Kind = kind, Id = id, Factory = factory });
    }

    /// <summary>
    /// Open a service by id, or the built-in default of its family when
    /// <paramref name="id"/> is null or unregistered.
    /// </summary>
    public object? Open(
        XuicServiceKind kind, string? id, IEncodingSystem system, object? options = null)
    {
        ArgumentNullException.ThrowIfNull(system);
        if (!Enum.IsDefined(kind))
            throw new XuicException(XuicStatus.InvalidArgument, "unknown service kind");
        if (id is not null)
        {
            foreach (Entry entry in _entries)
            {
                if (entry.Kind == kind && entry.Id == id)
                    return entry.Factory(system, options);
            }
        }
        return OpenDefault(kind, system, options);
    }

    /// <summary>Remove every registration (built-in defaults remain).</summary>
    public void Reset() => _entries.Clear();

    private static object? OpenDefault(
        XuicServiceKind kind, IEncodingSystem system, object? options)
    {
        switch (kind)
        {
            case XuicServiceKind.Property:
                // The property API is stateless: the handle is the system.
                return system;
            case XuicServiceKind.Normalizer:
                if (options is not NormalizationForm form)
                    throw new XuicException(
                        XuicStatus.InvalidArgument, "normalizer options are required");
                return new XuicNormalizer(system, form);
            default:
                throw new XuicException(XuicStatus.Unsupported, "no default service");
        }
    }
}
