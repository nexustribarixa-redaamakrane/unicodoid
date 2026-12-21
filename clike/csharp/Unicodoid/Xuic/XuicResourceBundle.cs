namespace Unicodoid.Xuic;

/// <summary>Resource value kinds (the managed counterpart of ICU's ures).</summary>
public enum XuicResourceType
{
    None,
    String,
    Int,
}

/// <summary>Typed key/value resource bundle.</summary>
public sealed class XuicResourceBundle
{
    private sealed class Entry
    {
        public Entry(string key)
        {
            Key = key;
        }

        public string Key { get; }
        public XuicResourceType Type { get; set; }
        public string? Text { get; set; }
        public long Integer { get; set; }
    }

    private readonly List<Entry> _entries = new();

    /// <summary>Number of entries.</summary>
    public int Count => _entries.Count;

    /// <summary>Set (or replace) a string entry.</summary>
    public XuicStatus PutString(string key, string value)
    {
        if (key is null || value is null) return XuicStatus.InvalidArgument;
        Entry entry = Obtain(key);
        entry.Type = XuicResourceType.String;
        entry.Text = value;
        entry.Integer = 0;
        return XuicStatus.Ok;
    }

    /// <summary>Set (or replace) an integer entry.</summary>
    public XuicStatus PutInt(string key, long value)
    {
        if (key is null) return XuicStatus.InvalidArgument;
        Entry entry = Obtain(key);
        entry.Type = XuicResourceType.Int;
        entry.Text = null;
        entry.Integer = value;
        return XuicStatus.Ok;
    }

    /// <summary>Kind of an entry.</summary>
    public XuicResourceType Type(string key) => Find(key)?.Type ?? XuicResourceType.None;

    /// <summary>String entry, or <paramref name="fallback"/> when absent.</summary>
    public string GetString(string key, string fallback)
    {
        Entry? entry = Find(key);
        return entry?.Type == XuicResourceType.String ? entry.Text! : fallback;
    }

    /// <summary>Integer entry; false when absent or not an integer.</summary>
    public bool TryGetInt(string key, out long value)
    {
        Entry? entry = Find(key);
        if (entry?.Type == XuicResourceType.Int)
        {
            value = entry.Integer;
            return true;
        }
        value = 0;
        return false;
    }

    private Entry Obtain(string key)
    {
        Entry? entry = Find(key);
        if (entry is not null) return entry;
        entry = new Entry(key);
        _entries.Add(entry);
        return entry;
    }

    private Entry? Find(string key)
    {
        foreach (Entry entry in _entries)
        {
            if (string.Equals(entry.Key, key, StringComparison.Ordinal)) return entry;
        }
        return null;
    }
}
