namespace Unicodoid.Xuic;

/// <summary>
/// Rule-based transliteration (the managed counterpart of ICU's utrans).
/// "Any-Null" is the identity transliterator; other ids are application
/// defined: open a named instance and add rules to it.
/// </summary>
public sealed class XuicTransliterator
{
    private readonly string _id;
    private readonly List<(uint From, uint[] To)> _rules = new();

    public XuicTransliterator(string id) =>
        _id = id ?? throw new ArgumentNullException(nameof(id));

    public string Id => _id;

    /// <summary>Number of rules (excluding identity behaviour).</summary>
    public int RuleCount => _rules.Count;

    /// <summary>Add (or replace) a rule: one source scalar becomes a sequence.</summary>
    public XuicStatus AddRule(uint from, ReadOnlySpan<uint> to)
    {
        for (int i = 0; i < _rules.Count; ++i)
        {
            if (_rules[i].From == from)
            {
                _rules[i] = (from, to.ToArray());
                return XuicStatus.Ok;
            }
        }
        _rules.Add((from, to.ToArray()));
        return XuicStatus.Ok;
    }

    /// <summary>Transliterate into a caller-provided buffer.</summary>
    public XuicStatus Transliterate(
        ReadOnlySpan<uint> input, Span<uint> destination, out int length)
    {
        length = 0;
        foreach (uint cp in input)
        {
            uint[]? replacement = null;
            foreach ((uint From, uint[] To) rule in _rules)
            {
                if (rule.From != cp) continue;
                replacement = rule.To;
                break;
            }

            int needed = replacement?.Length ?? 1;
            if (needed > destination.Length - length)
                return XuicStatus.BufferTooSmall;

            if (replacement is null)
            {
                destination[length++] = cp;
            }
            else
            {
                replacement.CopyTo(destination[length..]);
                length += replacement.Length;
            }
        }
        return XuicStatus.Ok;
    }

    /// <summary>Transliterate into a newly allocated array.</summary>
    public uint[] Transliterate(ReadOnlySpan<uint> input)
    {
        var output = new List<uint>(input.Length);
        foreach (uint cp in input)
        {
            bool replaced = false;
            foreach ((uint From, uint[] To) rule in _rules)
            {
                if (rule.From != cp) continue;
                output.AddRange(rule.To);
                replaced = true;
                break;
            }
            if (!replaced) output.Add(cp);
        }
        return output.ToArray();
    }
}
