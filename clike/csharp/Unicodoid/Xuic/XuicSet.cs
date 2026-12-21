namespace Unicodoid.Xuic;

/// <summary>
/// 64-bit range set algebra (the managed counterpart of ICU's uset).
/// A set is an ordered list of closed ranges, covering the whole Unicodoid
/// value space rather than only Unicode scalars.
/// </summary>
public sealed class XuicSet
{
    private readonly struct Range
    {
        public Range(ulong start, ulong end)
        {
            Start = start;
            End = end;
        }

        public ulong Start { get; }
        public ulong End { get; }
    }

    private readonly List<Range> _ranges = new();

    /// <summary>Number of stored ranges.</summary>
    public int RangeCount => _ranges.Count;

    /// <summary>True when the set holds no values.</summary>
    public bool IsEmpty => _ranges.Count == 0;

    /// <summary>Add one value.</summary>
    public XuicStatus Add(ulong value) => AddRange(value, value);

    /// <summary>Add a closed range.</summary>
    public XuicStatus AddRange(ulong start, ulong end)
    {
        if (start > end) return XuicStatus.InvalidArgument;
        InsertRange(start, end);
        return XuicStatus.Ok;
    }

    /// <summary>Remove one value.</summary>
    public XuicStatus Remove(ulong value) => RemoveRange(value, value);

    /// <summary>Remove a closed range.</summary>
    public XuicStatus RemoveRange(ulong start, ulong end)
    {
        if (start > end) return XuicStatus.InvalidArgument;

        int i = 0;
        while (i < _ranges.Count)
        {
            Range range = _ranges[i];
            if (range.End < start || range.Start > end)
            {
                ++i;
                continue;
            }
            if (range.Start < start && range.End > end)
            {
                _ranges.Insert(i + 1, new Range(end + 1, range.End));
                _ranges[i] = new Range(range.Start, start - 1);
                return XuicStatus.Ok;
            }
            if (range.Start < start)
            {
                _ranges[i] = new Range(range.Start, start - 1);
                ++i;
                continue;
            }
            if (range.End > end)
            {
                _ranges[i] = new Range(end + 1, range.End);
                return XuicStatus.Ok;
            }
            _ranges.RemoveAt(i);
        }
        return XuicStatus.Ok;
    }

    /// <summary>Membership test.</summary>
    public bool Contains(ulong value)
    {
        int low = 0;
        int high = _ranges.Count;
        while (low < high)
        {
            int mid = low + (high - low) / 2;
            Range range = _ranges[mid];
            if (value < range.Start)
                high = mid;
            else if (value > range.End)
                low = mid + 1;
            else
                return true;
        }
        return false;
    }

    /// <summary>Number of values, or 0 when the count overflows.</summary>
    public ulong Size
    {
        get
        {
            ulong total = 0;
            foreach (Range range in _ranges)
            {
                ulong span = range.End - range.Start;
                if (span == ulong.MaxValue || total > ulong.MaxValue - span - 1)
                    return 0;
                total += span + 1;
            }
            return total;
        }
    }

    /// <summary>Range at <paramref name="index"/>, or false when out of bounds.</summary>
    public bool TryRangeAt(int index, out ulong start, out ulong end)
    {
        if (index < 0 || index >= _ranges.Count)
        {
            start = 0;
            end = 0;
            return false;
        }
        start = _ranges[index].Start;
        end = _ranges[index].End;
        return true;
    }

    /// <summary>Replace the set with its complement within the closed range.</summary>
    public XuicStatus Complement(ulong start, ulong end)
    {
        if (start > end) return XuicStatus.InvalidArgument;

        var inside = new XuicSet();
        XuicStatus status = inside.AddRange(start, end);
        if (status != XuicStatus.Ok) return status;
        Intersect(inside);

        List<Range> old = new(_ranges);
        _ranges.Clear();
        ulong cursor = start;
        foreach (Range range in old)
        {
            if (range.Start > cursor)
            {
                status = AddRange(cursor, range.Start - 1);
                if (status != XuicStatus.Ok) return status;
            }
            if (range.End >= cursor)
                cursor = range.End == ulong.MaxValue ? ulong.MaxValue : range.End + 1;
            if (cursor > end) break;
        }
        if (cursor <= end) status = AddRange(cursor, end);
        return status;
    }

    /// <summary>Intersect with another set.</summary>
    public void Intersect(XuicSet other)
    {
        ArgumentNullException.ThrowIfNull(other);
        var result = new XuicSet();
        int a = 0;
        int b = 0;
        while (a < _ranges.Count && b < other._ranges.Count)
        {
            ulong start = Math.Max(_ranges[a].Start, other._ranges[b].Start);
            ulong end = Math.Min(_ranges[a].End, other._ranges[b].End);
            if (start <= end) result.InsertRange(start, end);
            if (_ranges[a].End < other._ranges[b].End)
                ++a;
            else
                ++b;
        }
        _ranges.Clear();
        _ranges.AddRange(result._ranges);
    }

    private void InsertRange(ulong start, ulong end)
    {
        ulong lo = start == 0 ? 0 : start - 1;
        ulong hi = end == ulong.MaxValue ? ulong.MaxValue : end + 1;

        int i = 0;
        while (i < _ranges.Count && _ranges[i].End < lo) ++i;
        int first = i;
        while (i < _ranges.Count && _ranges[i].Start <= hi)
        {
            if (_ranges[i].Start < start) start = _ranges[i].Start;
            if (_ranges[i].End > end) end = _ranges[i].End;
            ++i;
        }

        int merged = i - first;
        if (merged == 0)
        {
            _ranges.Insert(first, new Range(start, end));
        }
        else
        {
            _ranges[first] = new Range(start, end);
            if (merged > 1) _ranges.RemoveRange(first + 1, merged - 1);
        }
    }
}
