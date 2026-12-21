#ifndef XUIC_CPP_HPP
#define XUIC_CPP_HPP

/**
 * @file xuic.hpp
 * @brief C++ port of the XUIC services.
 *
 * RAII wrappers over the C XUIC API (xuic_core.h, xuic_unorm2.h,
 * xuic_ucnv.h).  Exceptions replace status out-parameters; handles are
 * released by destructors and are move-only.
 */

#include "xuic/xuic_core.h"
#include "xuic/xuic_unorm2.h"
#include "xuic/xuic_ucnv.h"

#include <cstddef>
#include <cstdint>
#include <stdexcept>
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

/** Normalization service bound to a Unicodoid system (ICU unorm2 analog). */
class Normalizer {
public:
    Normalizer(const unicodoid_system_t* system, unicodoid_norm_form_t form) {
        xuic_status_t status = XUIC_OK;
        handle_ = xuic_unorm2_open(system, form, &status);
        check(status);
    }

    ~Normalizer() {
        if (handle_) xuic_unorm2_close(handle_);
    }

    Normalizer(const Normalizer&) = delete;
    Normalizer& operator=(const Normalizer&) = delete;

    Normalizer(Normalizer&& other) noexcept : handle_(other.handle_) {
        other.handle_ = nullptr;
    }

    Normalizer& operator=(Normalizer&& other) noexcept {
        if (this != &other) {
            if (handle_) xuic_unorm2_close(handle_);
            handle_ = other.handle_;
            other.handle_ = nullptr;
        }
        return *this;
    }

    unicodoid_norm_form_t form() const { return xuic_unorm2_form(handle_); }

    std::vector<std::uint8_t> normalize(const void* data, std::size_t length) const {
        std::size_t required = 0;
        xuic_status_t status = xuic_unorm2_normalize(handle_, data, length, nullptr, 0,
                                                     &required);
        if (status != XUIC_OK && status != XUIC_ERR_BUFFER_TOO_SMALL) check(status);
        std::vector<std::uint8_t> out(required);
        if (required > 0) {
            check(xuic_unorm2_normalize(handle_, data, length, out.data(), out.size(),
                                        &required));
            out.resize(required);
        }
        return out;
    }

    bool is_normalized(const void* data, std::size_t length) const {
        return xuic_unorm2_is_normalized(handle_, data, length);
    }

private:
    xuic_unorm2_t* handle_ = nullptr;
};

/** One-directional converter between two Unicodoid systems (ucnv analog). */
class Converter {
public:
    Converter(const unicodoid_system_t* from, const unicodoid_system_t* to,
              const xuic_ucnv_options_t* options = nullptr) {
        xuic_status_t status = XUIC_OK;
        handle_ = xuic_ucnv_open(from, to, options, &status);
        check(status);
    }

    ~Converter() {
        if (handle_) xuic_ucnv_close(handle_);
    }

    Converter(const Converter&) = delete;
    Converter& operator=(const Converter&) = delete;

    Converter(Converter&& other) noexcept : handle_(other.handle_) {
        other.handle_ = nullptr;
    }

    Converter& operator=(Converter&& other) noexcept {
        if (this != &other) {
            if (handle_) xuic_ucnv_close(handle_);
            handle_ = other.handle_;
            other.handle_ = nullptr;
        }
        return *this;
    }

    std::vector<std::uint8_t> convert(const void* data, std::size_t length) {
        std::size_t required = 0;
        xuic_status_t status = xuic_ucnv_convert(handle_, data, length, nullptr, 0,
                                                 &required);
        if (status != XUIC_OK && status != XUIC_ERR_BUFFER_TOO_SMALL) check(status);
        std::vector<std::uint8_t> out(required);
        if (required > 0) {
            check(xuic_ucnv_convert(handle_, data, length, out.data(), out.size(),
                                    &required));
            out.resize(required);
        }
        return out;
    }

    const unicodoid_system_t* from() const { return xuic_ucnv_from(handle_); }
    const unicodoid_system_t* to() const { return xuic_ucnv_to(handle_); }

private:
    xuic_ucnv_t* handle_ = nullptr;
};

/** XUIC version string. */
inline const char* version() { return xuic_version(); }

} // namespace xuic

#endif // XUIC_CPP_HPP
