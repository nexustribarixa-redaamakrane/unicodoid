#ifndef XUIC_CPP_HPP
#define XUIC_CPP_HPP

/**
 * @file xuic.hpp
 * @brief C++ port of the XUIC services.
 *
 * RAII wrappers over the C XUIC API (xuic_core.h and the service headers).
 * Exceptions replace status out-parameters; handles are released by
 * destructors and are move-only.
 */

#include "xuic/xuic_core.h"
#include "xuic/xuic_uchar.h"
#include "xuic/xuic_unorm2.h"
#include "xuic/xuic_uset.h"
#include "xuic/xuic_ucnv.h"
#include "xuic/xuic_ucol.h"
#include "xuic/xuic_ubrk.h"
#include "xuic/xuic_ures.h"
#include "xuic/xuic_unum.h"
#include "xuic/xuic_udat.h"
#include "xuic/xuic_umsg.h"
#include "xuic/xuic_ucal.h"
#include "xuic/xuic_uregex.h"
#include "xuic/xuic_uidna.h"
#include "xuic/xuic_uspoof.h"
#include "xuic/xuic_utrans.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace xuic {

/** Exception carrying an XUIC status code. */
class Error : public std::runtime_error {
public:
    explicit Error(xuic_status_t status)
        : std::runtime_error(xuic_status_name(status)), status_(status) {}
    xuic_status_t status() const noexcept { return status_; }

private:
    xuic_status_t status_;
};

inline void check(xuic_status_t status) {
    if (status != XUIC_OK) throw Error(status);
}

namespace detail {

/** Move-only owner of one C service handle. */
template <typename T, void (*Close)(T*)>
class Handle {
public:
    Handle() = default;
    explicit Handle(T* handle) : handle_(handle) {}

    ~Handle() { reset(); }

    Handle(const Handle&) = delete;
    Handle& operator=(const Handle&) = delete;

    Handle(Handle&& other) noexcept : handle_(other.handle_) {
        other.handle_ = nullptr;
    }

    Handle& operator=(Handle&& other) noexcept {
        if (this != &other) {
            reset();
            handle_ = other.handle_;
            other.handle_ = nullptr;
        }
        return *this;
    }

    T* get() const noexcept { return handle_; }
    explicit operator bool() const noexcept { return handle_ != nullptr; }

    void reset(T* handle = nullptr) noexcept {
        if (handle_) Close(handle_);
        handle_ = handle;
    }

protected:
    T* handle_ = nullptr;
};

} // namespace detail

/** RAII owner of a service handle opened through the registry. */
class Service {
public:
    Service() = default;
    Service(xuic_service_kind_t kind, void* handle) : kind_(kind), handle_(handle) {}

    ~Service() { reset(); }

    Service(const Service&) = delete;
    Service& operator=(const Service&) = delete;

    Service(Service&& other) noexcept : kind_(other.kind_), handle_(other.handle_) {
        other.handle_ = nullptr;
    }

    Service& operator=(Service&& other) noexcept {
        if (this != &other) {
            reset();
            kind_ = other.kind_;
            handle_ = other.handle_;
            other.handle_ = nullptr;
        }
        return *this;
    }

    void* get() const noexcept { return handle_; }
    explicit operator bool() const noexcept { return handle_ != nullptr; }

    void reset(void* handle = nullptr) noexcept {
        if (handle_) xuic_close_service(kind_, handle_);
        handle_ = handle;
    }

private:
    xuic_service_kind_t kind_ = XUIC_SERVICE_PROPERTY;
    void* handle_ = nullptr;
};

/**
 * Extensible service registry (the "eXtensible" part of XUIC).
 *
 * Wraps the process-wide C registry: factories are C function pointers, a
 * later registration for the same (kind, id) replaces the earlier one, and
 * opening without a match falls back to the family's built-in default.
 */
class Registry {
public:
    /** Register a factory; returns XUIC_ERR_INVALID_ARG for null arguments. */
    static xuic_status_t add(xuic_service_kind_t kind, const char* id,
                             xuic_service_factory_t factory) {
        return xuic_register_service(kind, id, factory);
    }

    /** Open a service by id, or the family default; throws Error on failure. */
    static Service open(xuic_service_kind_t kind, const char* id,
                        const unicodoid_system_t* system,
                        const void* options = nullptr) {
        xuic_status_t status = XUIC_OK;
        void* handle = xuic_open_service(kind, id, system, options, &status);
        check(status);
        return Service(kind, handle);
    }

    /** Remove every user registration (built-in defaults remain). */
    static void reset() { xuic_registry_reset(); }

    /** Number of registered factories (excluding built-in defaults). */
    static std::size_t size() { return xuic_registered_count(); }
};

/** Character property service bound to a Unicodoid system (uchar analog). */
class CharacterProperties {
public:
    explicit CharacterProperties(const unicodoid_system_t* system)
        : system_(system) {}

    const unicodoid_system_t* system() const noexcept { return system_; }

    std::int32_t general_category(unicodoid_char64_t ch) const {
        xuic_status_t status = XUIC_OK;
        std::int32_t value = xuic_uchar_general_category(system_, ch, &status);
        check(status);
        return value;
    }

    bool is_alphabetic(unicodoid_char64_t ch) const {
        xuic_status_t status = XUIC_OK;
        bool value = xuic_uchar_is_alphabetic(system_, ch, &status);
        check(status);
        return value;
    }

    bool is_whitespace(unicodoid_char64_t ch) const {
        xuic_status_t status = XUIC_OK;
        bool value = xuic_uchar_is_whitespace(system_, ch, &status);
        check(status);
        return value;
    }

    unicodoid_char64_t to_upper(unicodoid_char64_t ch) const {
        xuic_status_t status = XUIC_OK;
        unicodoid_char64_t value = xuic_uchar_toupper(system_, ch, &status);
        check(status);
        return value;
    }

    unicodoid_char64_t to_lower(unicodoid_char64_t ch) const {
        xuic_status_t status = XUIC_OK;
        unicodoid_char64_t value = xuic_uchar_tolower(system_, ch, &status);
        check(status);
        return value;
    }

    std::int32_t combining_class(unicodoid_char64_t ch) const {
        xuic_status_t status = XUIC_OK;
        std::int32_t value = xuic_uchar_combining_class(system_, ch, &status);
        check(status);
        return value;
    }

private:
    const unicodoid_system_t* system_;
};

/** Normalization service bound to a Unicodoid system (ICU unorm2 analog). */
class Normalizer : public detail::Handle<xuic_unorm2_t, xuic_unorm2_close> {
public:
    Normalizer(const unicodoid_system_t* system, unicodoid_norm_form_t form) {
        xuic_status_t status = XUIC_OK;
        reset(xuic_unorm2_open(system, form, &status));
        check(status);
    }

    unicodoid_norm_form_t form() const { return xuic_unorm2_form(get()); }

    const unicodoid_system_t* system() const { return xuic_unorm2_system(get()); }

    std::vector<std::uint8_t> normalize(const void* data, std::size_t length) const {
        std::size_t required = 0;
        xuic_status_t status = xuic_unorm2_normalize(get(), data, length, nullptr, 0,
                                                     &required);
        if (status != XUIC_OK && status != XUIC_ERR_BUFFER_TOO_SMALL) check(status);
        std::vector<std::uint8_t> out(required);
        if (required > 0) {
            check(xuic_unorm2_normalize(get(), data, length, out.data(), out.size(),
                                        &required));
            out.resize(required);
        }
        return out;
    }

    bool is_normalized(const void* data, std::size_t length) const {
        return xuic_unorm2_is_normalized(get(), data, length);
    }
};

/** One-directional converter between two Unicodoid systems (ucnv analog). */
class Converter : public detail::Handle<xuic_ucnv_t, xuic_ucnv_close> {
public:
    Converter(const unicodoid_system_t* from, const unicodoid_system_t* to,
              const xuic_ucnv_options_t* options = nullptr) {
        xuic_status_t status = XUIC_OK;
        reset(xuic_ucnv_open(from, to, options, &status));
        check(status);
    }

    std::vector<std::uint8_t> convert(const void* data, std::size_t length) {
        std::size_t required = 0;
        xuic_status_t status = xuic_ucnv_convert(get(), data, length, nullptr, 0,
                                                 &required);
        if (status != XUIC_OK && status != XUIC_ERR_BUFFER_TOO_SMALL) check(status);
        std::vector<std::uint8_t> out(required);
        if (required > 0) {
            check(xuic_ucnv_convert(get(), data, length, out.data(), out.size(),
                                    &required));
            out.resize(required);
        }
        return out;
    }

    const unicodoid_system_t* from() const { return xuic_ucnv_from(get()); }
    const unicodoid_system_t* to() const { return xuic_ucnv_to(get()); }
};

/** 64-bit range set algebra (ICU uset analog). */
class Set : public detail::Handle<xuic_uset_t, xuic_uset_close> {
public:
    Set() {
        xuic_status_t status = XUIC_OK;
        reset(xuic_uset_open(&status));
        check(status);
    }

    Set& add(std::uint64_t value) {
        check(xuic_uset_add(get(), value));
        return *this;
    }

    Set& add_range(std::uint64_t start, std::uint64_t end) {
        check(xuic_uset_add_range(get(), start, end));
        return *this;
    }

    Set& remove(std::uint64_t value) {
        check(xuic_uset_remove(get(), value));
        return *this;
    }

    Set& remove_range(std::uint64_t start, std::uint64_t end) {
        check(xuic_uset_remove_range(get(), start, end));
        return *this;
    }

    bool contains(std::uint64_t value) const {
        return xuic_uset_contains(get(), value);
    }

    std::uint64_t size() const { return xuic_uset_size(get()); }

    std::size_t range_count() const { return xuic_uset_range_count(get()); }

    std::optional<std::pair<std::uint64_t, std::uint64_t>> range_at(
        std::size_t index) const {
        std::uint64_t start = 0;
        std::uint64_t end = 0;
        if (!xuic_uset_range_at(get(), index, &start, &end)) return std::nullopt;
        return std::make_pair(start, end);
    }

    Set& complement(std::uint64_t start, std::uint64_t end) {
        check(xuic_uset_complement(get(), start, end));
        return *this;
    }

    Set& intersect(const Set& other) {
        check(xuic_uset_intersect(get(), other.get()));
        return *this;
    }
};

/** Collation service bound to a Unicodoid system (ICU ucol analog). */
class Collator : public detail::Handle<xuic_ucol_t, xuic_ucol_close> {
public:
    Collator(const unicodoid_system_t* system,
             const unicodoid_collation_options_t* options = nullptr) {
        xuic_status_t status = XUIC_OK;
        reset(xuic_ucol_open(system, options, &status));
        check(status);
    }

    std::int32_t compare(const void* a, std::size_t a_len,
                         const void* b, std::size_t b_len) const {
        xuic_status_t status = XUIC_OK;
        std::int32_t result = xuic_ucol_compare(get(), a, a_len, b, b_len, &status);
        check(status);
        return result;
    }

    std::vector<std::uint8_t> sort_key(const void* data, std::size_t length) const {
        std::size_t required = 0;
        xuic_status_t status =
            xuic_ucol_sort_key(get(), data, length, nullptr, 0, &required);
        if (status != XUIC_OK && status != XUIC_ERR_BUFFER_TOO_SMALL) check(status);
        std::vector<std::uint8_t> out(required);
        if (required > 0) {
            check(xuic_ucol_sort_key(get(), data, length, out.data(), out.size(),
                                     &required));
            out.resize(required);
        }
        return out;
    }
};

/** Segment iterator over immutable text (ICU ubrk analog). */
class BreakIterator : public detail::Handle<xuic_ubrk_t, xuic_ubrk_close> {
public:
    BreakIterator(const unicodoid_system_t* system, unicodoid_boundary_type_t type,
                  const void* text, std::size_t length) {
        xuic_status_t status = XUIC_OK;
        reset(xuic_ubrk_open(system, type, text, length, &status));
        check(status);
    }

    std::optional<unicodoid_segment_t> next() {
        unicodoid_segment_t segment{};
        if (!xuic_ubrk_next(get(), &segment)) return std::nullopt;
        return segment;
    }

    unicodoid_boundary_type_t type() const { return xuic_ubrk_type(get()); }
};

/** Resource value kinds (ICU ures analog). */
enum class ResourceType {
    None = XUIC_URES_NONE,
    String = XUIC_URES_STRING,
    Int = XUIC_URES_INT,
};

/** Typed key/value resource bundle (ICU ures analog). */
class ResourceBundle : public detail::Handle<xuic_ures_t, xuic_ures_close> {
public:
    ResourceBundle() {
        xuic_status_t status = XUIC_OK;
        reset(xuic_ures_open(&status));
        check(status);
    }

    ResourceBundle& put_string(const char* key, const char* value) {
        check(xuic_ures_put_string(get(), key, value));
        return *this;
    }

    ResourceBundle& put_int(const char* key, std::int64_t value) {
        check(xuic_ures_put_int(get(), key, value));
        return *this;
    }

    ResourceType type(const char* key) const {
        return static_cast<ResourceType>(xuic_ures_type(get(), key));
    }

    std::string get_string(const char* key, const char* fallback = "") const {
        return xuic_ures_get_string(get(), key, fallback);
    }

    std::optional<std::int64_t> get_int(const char* key) const {
        std::int64_t value = 0;
        if (!xuic_ures_get_int(get(), key, &value)) return std::nullopt;
        return value;
    }

    std::size_t count() const { return xuic_ures_count(get()); }
};

/** Locale-aware number formatting (ICU unum analog). */
class NumberFormatter : public detail::Handle<xuic_unum_t, xuic_unum_close> {
public:
    explicit NumberFormatter(const char* region = nullptr) {
        xuic_status_t status = XUIC_OK;
        reset(xuic_unum_open(region, &status));
        check(status);
    }

    const char* group_separator() const { return xuic_unum_group_separator(get()); }
    const char* decimal_separator() const { return xuic_unum_decimal_separator(get()); }
    const char* minus_sign() const { return xuic_unum_minus_sign(get()); }

    std::string format(std::int64_t value) const {
        std::size_t required = 0;
        xuic_status_t status =
            xuic_unum_format_int64(get(), value, nullptr, 0, &required);
        if (status != XUIC_OK && status != XUIC_ERR_BUFFER_TOO_SMALL) check(status);
        std::string out(required, '\0');
        check(xuic_unum_format_int64(get(), value, out.data(), out.size(), &required));
        out.resize(required > 0 ? required - 1 : 0); // drop the terminator
        return out;
    }
};

/** Date/time pattern formatting (ICU udat analog). */
class DateFormatter : public detail::Handle<xuic_udat_t, xuic_udat_close> {
public:
    struct DateTime {
        std::int32_t year = 0;
        std::int32_t month = 0;
        std::int32_t day = 0;
        std::int32_t hour = 0;
        std::int32_t minute = 0;
        std::int32_t second = 0;
    };

    DateFormatter(const char* locale = nullptr, const char* pattern = nullptr) {
        xuic_status_t status = XUIC_OK;
        reset(xuic_udat_open(locale, pattern, &status));
        check(status);
    }

    const char* pattern() const { return xuic_udat_pattern(get()); }
    const char* calendar() const { return xuic_udat_calendar(get()); }

    std::string format(const DateTime& datetime) const {
        xuic_udat_datetime_t value{};
        value.year = datetime.year;
        value.month = datetime.month;
        value.day = datetime.day;
        value.hour = datetime.hour;
        value.minute = datetime.minute;
        value.second = datetime.second;

        std::size_t required = 0;
        xuic_status_t status =
            xuic_udat_format(get(), &value, nullptr, 0, &required);
        if (status != XUIC_OK && status != XUIC_ERR_BUFFER_TOO_SMALL) check(status);
        std::string out(required, '\0');
        check(xuic_udat_format(get(), &value, out.data(), out.size(), &required));
        out.resize(required > 0 ? required - 1 : 0);
        return out;
    }
};

/** Message pattern formatting with integer arguments (ICU umsg analog). */
class MessageFormatter : public detail::Handle<xuic_umsg_t, xuic_umsg_close> {
public:
    MessageFormatter(const char* locale, const char* pattern) {
        xuic_status_t status = XUIC_OK;
        reset(xuic_umsg_open(locale, pattern, &status));
        check(status);
    }

    const char* pattern() const { return xuic_umsg_pattern(get()); }
    const char* locale() const { return xuic_umsg_locale(get()); }

    std::string format(const std::vector<std::int64_t>& args) const {
        const std::int64_t* data = args.empty() ? nullptr : args.data();
        std::size_t required = 0;
        xuic_status_t status =
            xuic_umsg_format(get(), data, args.size(), nullptr, 0, &required);
        if (status != XUIC_OK && status != XUIC_ERR_BUFFER_TOO_SMALL) check(status);
        std::string out(required, '\0');
        check(xuic_umsg_format(get(), data, args.size(), out.data(), out.size(),
                               &required));
        out.resize(required > 0 ? required - 1 : 0);
        return out;
    }
};

/** Calendar data for a locale (ICU ucal analog). */
class Calendar : public detail::Handle<xuic_ucal_t, xuic_ucal_close> {
public:
    explicit Calendar(const char* locale = nullptr) {
        xuic_status_t status = XUIC_OK;
        reset(xuic_ucal_open(locale, &status));
        check(status);
    }

    const char* calendar() const { return xuic_ucal_calendar(get()); }
    int first_day_of_week() const { return xuic_ucal_first_day_of_week(get()); }
    std::size_t month_count() const { return xuic_ucal_month_count(get()); }
    std::size_t days_in_month(int month, bool leap) const {
        return xuic_ucal_days_in_month(get(), month, leap);
    }
};

/** UTS #18 property-escape matcher (ICU uregex analog). */
class Regex : public detail::Handle<xuic_uregex_t, xuic_uregex_close> {
public:
    explicit Regex(const char* pattern) {
        xuic_status_t status = XUIC_OK;
        reset(xuic_uregex_open(pattern, &status));
        check(status);
    }

    const char* pattern() const { return xuic_uregex_pattern(get()); }

    bool matches(const unicodoid_system_t* system, unicodoid_char64_t ch) const {
        xuic_status_t status = XUIC_OK;
        bool result = xuic_uregex_matches(get(), system, ch, &status);
        check(status);
        return result;
    }
};

/** Result of analysing one IDNA label. */
struct IdnaInfo {
    std::size_t mapped_length = 0;
    bool valid = false;
    bool all_ascii = false;
};

/** UTS #46 IDNA processing (ICU uidna analog). */
class Idna : public detail::Handle<xuic_uidna_t, xuic_uidna_close> {
public:
    Idna() {
        xuic_status_t status = XUIC_OK;
        reset(xuic_uidna_open(&status));
        check(status);
    }

    int disposition(std::uint32_t cp) const { return xuic_uidna_disposition(get(), cp); }

    std::vector<std::uint32_t> map_label(const std::uint32_t* data,
                                        std::size_t length) const {
        std::size_t required = 0;
        xuic_status_t status =
            xuic_uidna_map_label(get(), data, length, nullptr, 0, &required);
        if (status != XUIC_OK && status != XUIC_ERR_BUFFER_TOO_SMALL) check(status);
        if (required == 0) return {};
        std::vector<std::uint32_t> out(required);
        check(xuic_uidna_map_label(get(), data, length, out.data(), out.size(),
                                   &required));
        out.resize(required);
        return out;
    }

    IdnaInfo label_info(const std::uint32_t* label, std::size_t length) const {
        xuic_uidna_info_t info{};
        check(xuic_uidna_label_info(get(), label, length, &info));
        IdnaInfo result;
        result.mapped_length = info.mapped_length;
        result.valid = info.valid;
        result.all_ascii = info.all_ascii;
        return result;
    }
};

/** UTS #39 spoof/confusable detection (ICU uspoof analog). */
class Spoof : public detail::Handle<xuic_uspoof_t, xuic_uspoof_close> {
public:
    Spoof() {
        xuic_status_t status = XUIC_OK;
        reset(xuic_uspoof_open(&status));
        check(status);
    }

    std::size_t skeleton(const std::uint32_t* cps, std::size_t length,
                         std::uint32_t* out, std::size_t cap) const {
        return xuic_uspoof_skeleton(get(), cps, length, out, cap);
    }

    std::vector<std::uint32_t> skeleton(
        const std::vector<std::uint32_t>& cps) const {
        std::size_t required =
            xuic_uspoof_skeleton(get(), cps.data(), cps.size(), nullptr, 0);
        std::vector<std::uint32_t> out(required);
        if (required > 0) {
            xuic_uspoof_skeleton(get(), cps.data(), cps.size(), out.data(), out.size());
        }
        return out;
    }

    bool are_confusable(const std::uint32_t* a, std::size_t a_len,
                        const std::uint32_t* b, std::size_t b_len) const {
        return xuic_uspoof_are_confusable(get(), a, a_len, b, b_len);
    }
};

/** Rule-based transliteration (ICU utrans analog). */
class Transliterator : public detail::Handle<xuic_utrans_t, xuic_utrans_close> {
public:
    explicit Transliterator(const char* id) {
        xuic_status_t status = XUIC_OK;
        reset(xuic_utrans_open(id, &status));
        check(status);
    }

    const char* id() const { return xuic_utrans_id(get()); }

    Transliterator& add_rule(std::uint32_t from, const std::uint32_t* to,
                             std::size_t to_len) {
        check(xuic_utrans_add_rule(get(), from, to, to_len));
        return *this;
    }

    std::size_t rule_count() const { return xuic_utrans_rule_count(get()); }

    std::vector<std::uint32_t> transliterate(const std::uint32_t* in,
                                            std::size_t in_len) {
        std::size_t required = 0;
        check(xuic_utrans_transliterate(get(), in, in_len, nullptr, 0, &required));
        std::vector<std::uint32_t> out(required);
        if (required > 0) {
            check(xuic_utrans_transliterate(get(), in, in_len, out.data(), out.size(),
                                            &required));
            out.resize(required);
        }
        return out;
    }
};

/** XUIC version string. */
inline const char* version() { return xuic_version(); }

/** Stable name for a status code. */
inline const char* status_name(xuic_status_t status) { return xuic_status_name(status); }

/** Stable name for a service family. */
inline const char* service_kind_name(xuic_service_kind_t kind) {
    return xuic_service_kind_name(kind);
}

} // namespace xuic

#endif // XUIC_CPP_HPP
