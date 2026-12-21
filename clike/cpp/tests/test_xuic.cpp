#include "xuic/xuic.hpp"

#include "unicodoid/unicodoid.h"
#include "unicodoid/uts/uts46_idna_compat.h"

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace {

int s_custom_opens = 0;

void* custom_factory(const unicodoid_system_t* system, const void* options,
                     xuic_status_t* status) {
    (void)system;
    (void)options;
    ++s_custom_opens;
    if (status) *status = XUIC_OK;
    return &s_custom_opens;
}

} // namespace

int main() {
    int failures = 0;
    const unicodoid_system_t* utf8 = unicodoid_system_get_utf8();

    try {
        // ---- normalization ----
        xuic::Normalizer normalizer(utf8, UNICODOID_NORM_NFC);
        const unsigned char input[] = { 0x41, 0xCC, 0x81 }; // A + combining acute
        std::vector<std::uint8_t> out = normalizer.normalize(input, sizeof input);
        if (out.size() != 2 || out[0] != 0xC3 || out[1] != 0x81) ++failures;
        if (!normalizer.is_normalized(out.data(), out.size())) ++failures;
        if (normalizer.is_normalized(input, sizeof input)) ++failures;
        if (normalizer.form() != UNICODOID_NORM_NFC) ++failures;
        if (normalizer.system() != utf8) ++failures;

        // ---- registry ----
        {
            xuic::Registry::reset();
            if (xuic::Registry::size() != 0) ++failures;
            if (xuic::Registry::add(XUIC_SERVICE_PROPERTY, "custom", custom_factory) != XUIC_OK) {
                ++failures;
            }
            if (xuic::Registry::size() != 1) ++failures;
            {
                xuic::Service service =
                    xuic::Registry::open(XUIC_SERVICE_PROPERTY, "custom", utf8);
                if (!service) ++failures;
                if (service.get() != &s_custom_opens) ++failures;
                if (s_custom_opens != 1) ++failures;
            }
            // Re-registration replaces instead of growing the registry.
            if (xuic::Registry::add(XUIC_SERVICE_PROPERTY, "custom", custom_factory) != XUIC_OK) {
                ++failures;
            }
            if (xuic::Registry::size() != 1) ++failures;
            xuic::Registry::reset();
            if (xuic::Registry::size() != 0) ++failures;

            // The built-in property service is stateless: the handle is the system.
            xuic::Service property =
                xuic::Registry::open(XUIC_SERVICE_PROPERTY, nullptr, utf8);
            if (property.get() != const_cast<void*>(static_cast<const void*>(utf8))) ++failures;

            // The built-in normalizer needs options.
            try {
                xuic::Registry::open(XUIC_SERVICE_NORMALIZER, nullptr, utf8);
                ++failures; // must throw
            } catch (const xuic::Error& error) {
                if (error.status() != XUIC_ERR_INVALID_ARG) ++failures;
            }
            xuic_unorm2_options_t options = { UNICODOID_NORM_NFC };
            xuic::Service registered_normalizer = xuic::Registry::open(
                XUIC_SERVICE_NORMALIZER, nullptr, utf8, &options);
            if (!registered_normalizer) ++failures;

            // Families without a default report unsupported.
            try {
                xuic::Registry::open(XUIC_SERVICE_COLLATOR, nullptr, utf8);
                ++failures; // must throw
            } catch (const xuic::Error& error) {
                if (error.status() != XUIC_ERR_UNSUPPORTED) ++failures;
            }
        }

        // ---- converter ----
        xuic::Converter forward(utf8, unicodoid_system_get_utf16le());
        const unsigned char text[] = { 0x41, 0xE5, 0xAD, 0x97 };
        std::vector<std::uint8_t> utf16 = forward.convert(text, sizeof text);
        if (utf16.size() != 4 || utf16[2] != 0x57 || utf16[3] != 0x5B) ++failures;
        if (forward.from() != utf8) ++failures;
        if (forward.to() != unicodoid_system_get_utf16le()) ++failures;

        xuic::Converter reverse(unicodoid_system_get_utf16le(), utf8);
        std::vector<std::uint8_t> back = reverse.convert(utf16.data(), utf16.size());
        if (back.size() != sizeof text || std::memcmp(back.data(), text, sizeof text) != 0) ++failures;

        try {
            xuic::Normalizer invalid(unicodoid_system_get_custom_conlang(), UNICODOID_NORM_NFC);
            (void)invalid;
            ++failures; // must throw
        } catch (const xuic::Error& error) {
            if (error.status() != XUIC_ERR_UNSUPPORTED) ++failures;
        }

        // ---- character properties ----
        xuic::CharacterProperties properties(utf8);
        if (properties.general_category('A') != UNICODOID_CAT_UPPERCASE_LETTER) ++failures;
        if (!properties.is_alphabetic('A')) ++failures;
        if (properties.is_whitespace('A')) ++failures;
        if (!properties.is_whitespace(' ')) ++failures;
        if (properties.to_upper('a') != 'A') ++failures;
        if (properties.to_lower('A') != 'a') ++failures;
        if (properties.combining_class(0x0301) != 230) ++failures;

        // ---- sets ----
        {
            xuic::Set set;
            set.add(0x41);
            set.add_range(0x110000, 0x11FFFF);
            if (!set.contains(0x41) || !set.contains(0x110005)) ++failures;
            if (set.contains(0x42)) ++failures;
            if (set.range_count() != 2) ++failures;
            if (set.size() != 1 + 0x10000) ++failures;
            set.add(0x42).add_range(0x43, 0x100);
            if (set.range_count() != 2) ++failures;
            set.add_range(0x10FFFF, 0x10FFFF); // adjacent to 0x110000
            if (set.range_count() != 2) ++failures;
            set.remove_range(0x110000, 0x11000F);
            if (set.contains(0x110000) || !set.contains(0x110010)) ++failures;
            set.add_range(UINT64_MAX, UINT64_MAX);
            if (!set.contains(UINT64_MAX)) ++failures;
            auto first = set.range_at(0);
            if (!first || first->first != 0x41) ++failures;
            if (set.range_at(set.range_count())) ++failures;

            xuic::Set other;
            other.add_range(0x41, 0x100);
            set.intersect(other);
            if (!set.contains(0x41) || set.contains(0x110010)) ++failures;
            set.complement(0x40, 0x50);
            if (set.contains(0x41) || !set.contains(0x40) || set.contains(0x50)) ++failures;
        }

        // ---- collation ----
        {
            xuic::Collator collator(utf8);
            const char a[] = "a";
            const char b[] = "b";
            if (collator.compare(a, 1, b, 1) >= 0) ++failures;
            if (collator.compare(a, 1, a, 1) != 0) ++failures;
            std::vector<std::uint8_t> key_a = collator.sort_key(a, 1);
            std::vector<std::uint8_t> key_b = collator.sort_key(b, 1);
            if (key_a.empty() || key_b.empty()) ++failures;
            if (std::memcmp(key_a.data(), key_b.data(),
                            key_a.size() < key_b.size() ? key_a.size() : key_b.size()) >= 0) ++failures;
        }

        // ---- break iteration ----
        {
            const char sentence[] = "ab cd";
            xuic::BreakIterator iterator(utf8, UNICODOID_BOUNDARY_WORD, sentence, 5);
            if (iterator.type() != UNICODOID_BOUNDARY_WORD) ++failures;
            int segments = 0;
            while (iterator.next()) ++segments;
            if (segments == 0) ++failures;
        }

        // ---- resource bundles ----
        {
            xuic::ResourceBundle bundle;
            bundle.put_string("locale", "en-US").put_int("version", 18);
            bundle.put_string("locale", "fr-FR"); // replace
            if (bundle.count() != 2) ++failures;
            if (bundle.get_string("locale") != "fr-FR") ++failures;
            if (bundle.get_string("missing", "?") != "?") ++failures;
            if (bundle.get_int("version") != 18) ++failures;
            if (bundle.get_int("locale")) ++failures;
            if (bundle.type("locale") != xuic::ResourceType::String) ++failures;
            if (bundle.type("missing") != xuic::ResourceType::None) ++failures;
        }

        // ---- number formatting ----
        {
            xuic::NumberFormatter formatter("en");
            if (std::strcmp(formatter.group_separator(), ",") != 0) ++failures;
            if (std::strcmp(formatter.decimal_separator(), ".") != 0) ++failures;
            if (formatter.format(1234567) != "1,234,567") ++failures;
            if (formatter.format(-42) != "-42") ++failures;
            if (formatter.format(0) != "0") ++failures;
            xuic::NumberFormatter root;
            if (root.format(1234567) != "1,234,567") ++failures;
        }

        // ---- date formatting ----
        {
            xuic::DateFormatter formatter("en", "yyyy-MM-dd");
            xuic::DateFormatter::DateTime dt{ 2026, 12, 20, 13, 45, 7 };
            if (std::strcmp(formatter.pattern(), "yyyy-MM-dd") != 0) ++failures;
            if (std::strlen(formatter.calendar()) == 0) ++failures;
            if (formatter.format(dt) != "2026-12-20") ++failures;

            xuic::DateFormatter defaults;
            if (defaults.format(dt) != "2026-12-20 13:45:07") ++failures;
        }

        // ---- message formatting ----
        {
            xuic::MessageFormatter message("en", "Hello {0}, you have {1} items");
            if (std::strcmp(message.locale(), "en") != 0) ++failures;
            if (message.format({ 42, 3 }) != "Hello 42, you have 3 items") ++failures;
            try {
                message.format({ 42 });
                ++failures; // must throw for the missing argument
            } catch (const xuic::Error& error) {
                if (error.status() != XUIC_ERR_INVALID_ARG) ++failures;
            }

            xuic::MessageFormatter quoted("en", "'{0}' and {0}");
            if (quoted.format({ 7 }) != "{0} and 7") ++failures;
        }

        // ---- calendar ----
        {
            xuic::Calendar calendar("en");
            if (std::strlen(calendar.calendar()) == 0) ++failures;
            if (calendar.first_day_of_week() < 0 || calendar.first_day_of_week() > 6) ++failures;
            if (calendar.month_count() != 12) ++failures;
            if (calendar.days_in_month(2, false) != 28) ++failures;
            if (calendar.days_in_month(2, true) != 29) ++failures;
        }

        // ---- regex property escapes ----
        {
            xuic::Regex regex("\\p{Lu}");
            if (std::strcmp(regex.pattern(), "\\p{Lu}") != 0) ++failures;
            if (!regex.matches(utf8, 'A')) ++failures;
            if (regex.matches(utf8, 'a')) ++failures;
            try {
                xuic::Regex invalid("not an escape");
                (void)invalid;
                ++failures;
            } catch (const xuic::Error& error) {
                if (error.status() != XUIC_ERR_INVALID_ARG) ++failures;
            }

            xuic::Regex negated("\\P{Lu}");
            if (!negated.matches(utf8, 'a')) ++failures;
            if (negated.matches(utf8, 'A')) ++failures;
            try {
                negated.matches(utf8, 0x110000);
                ++failures;
            } catch (const xuic::Error& error) {
                if (error.status() != XUIC_ERR_NOT_FOUND) ++failures;
            }
        }

        // ---- IDNA ----
        {
            xuic::Idna idna;
            const std::uint32_t label[] = { 'a', 'b', 'c' };
            if (idna.disposition('A') != UNICODOID_UTS46_MAPPED) ++failures;
            if (idna.disposition(0x110000) != UNICODOID_UTS46_DISALLOWED) ++failures;
            std::vector<std::uint32_t> mapped = idna.map_label(label, 3);
            if (mapped.size() != 3 || mapped[0] != 'a') ++failures;
            xuic::IdnaInfo info = idna.label_info(label, 3);
            if (!info.valid) ++failures;
            if (info.mapped_length != mapped.size()) ++failures;
            if (!info.all_ascii) ++failures;
        }

        // ---- spoof / confusables ----
        {
            xuic::Spoof checker;
            const std::uint32_t one[] = { 'l' };
            const std::uint32_t other[] = { '1' };
            if (!checker.are_confusable(one, 1, one, 1)) ++failures;
            std::size_t need = checker.skeleton(one, 1, nullptr, 0);
            if (need == 0) ++failures;
            std::vector<std::uint32_t> skeleton(need);
            if (checker.skeleton(one, 1, skeleton.data(), skeleton.size()) != need) ++failures;
            std::vector<std::uint32_t> owned = checker.skeleton(std::vector<std::uint32_t>{ 'l' });
            if (owned.size() != need) ++failures;
            (void)other;
        }

        // ---- transliteration ----
        {
            xuic::Transliterator tr("Any-Null");
            const std::uint32_t cafe[] = { 'c', 'a', 'f', 0xE9 };
            if (std::strcmp(tr.id(), "Any-Null") != 0) ++failures;
            std::vector<std::uint32_t> out = tr.transliterate(cafe, 4);
            if (out.size() != 4 || out[3] != 0xE9) ++failures;
            const std::uint32_t e_acute_to_e[] = { 'e' };
            tr.add_rule(0xE9, e_acute_to_e, 1);
            if (tr.rule_count() != 1) ++failures;
            out = tr.transliterate(cafe, 4);
            if (out.size() != 4 || out[3] != 'e') ++failures;
        }
    } catch (const xuic::Error& error) {
        std::printf("unexpected XUIC error %d (%s)\n", (int)error.status(),
                    xuic::status_name(error.status()));
        return 1;
    }

    if (failures == 0) {
        std::printf("test_xuic_cpp: passed (XUIC %s)\n", xuic::version());
        return 0;
    }
    std::printf("test_xuic_cpp: %d failures\n", failures);
    return 1;
}
