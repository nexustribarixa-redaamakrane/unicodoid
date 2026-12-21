#include "xuic/xuic.hpp"

#include "unicodoid/unicodoid.h"

#include <cstdio>
#include <cstring>

int main() {
    int failures = 0;
    const unicodoid_system_t* utf8 = unicodoid_system_get_utf8();

    try {
        xuic::Normalizer normalizer(utf8, UNICODOID_NORM_NFC);
        const unsigned char input[] = { 0x41, 0xCC, 0x81 }; // A + combining acute
        std::vector<std::uint8_t> out = normalizer.normalize(input, sizeof input);
        if (out.size() != 2 || out[0] != 0xC3 || out[1] != 0x81) ++failures;
        if (!normalizer.is_normalized(out.data(), out.size())) ++failures;
        if (normalizer.is_normalized(input, sizeof input)) ++failures;
        if (normalizer.form() != UNICODOID_NORM_NFC) ++failures;

        xuic::Converter forward(utf8, unicodoid_system_get_utf16le());
        const unsigned char text[] = { 0x41, 0xE5, 0xAD, 0x97 };
        std::vector<std::uint8_t> utf16 = forward.convert(text, sizeof text);
        if (utf16.size() != 4 || utf16[2] != 0x57 || utf16[3] != 0x5B) ++failures;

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
    } catch (const xuic::Error& error) {
        std::printf("unexpected XUIC error %d (%s)\n", (int)error.status(),
                    xuic_status_name(error.status()));
        return 1;
    }

    if (failures == 0) {
        std::printf("test_xuic_cpp: passed (XUIC %s)\n", xuic::version());
        return 0;
    }
    std::printf("test_xuic_cpp: %d failures\n", failures);
    return 1;
}
