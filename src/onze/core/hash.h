// SPDX-License-Identifier: 0BSD
// Copyright (C) 2026 Jinyu Yang
//
// src/onze/core/hash.h -- xxHash64, streaming. The state hash feeds it the
// canonical byte stream of the field visitor, so padding bytes never enter a hash.
//
// Use this for little-endian only (x86-64, arm64).
// Requires C++20.
#pragma once

#include <bit>
#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace onze {

static_assert(
    std::endian::native == std::endian::little,
    "XxHash64 requires a little-endian host"
);

// Streaming xxHash64.
//
// Usage:
//   XxHash64 h(seed);
//   h.update(ptr, len);
//   h.field(some_int);
//   std::uint64_t result = h.digest();
//
// Add the input with update() or field(), then call digest().
// The digest depends only on the bytes and their sequence.
// digest() is non-destructive and may be called multiple times
// between update() calls to inspect intermediate hash values.
class XxHash64 {
    public:
        // Initializes the four internal lane accumulators with `seed`.
        explicit XxHash64(std::uint64_t seed = 0);

        // Feeds `len` bytes starting at `data` into the running hash state.
        // `data` must be non-null if `len` is not 0.
        void update(const void* data, std::size_t len);

        // Finalizes and returns the 64-bit hash digest without mutating state.
        std::uint64_t digest() const;

        // Appends the raw little-endian bytes of a single scalar or enum field.
        // Assumes a little-endian host; callers must ensure T has no padding
        // bytes and canonicalize floats if needed.
        template <class T> void field(T v) {
            static_assert(
                (std::is_arithmetic_v<T> || std::is_enum_v<T>) &&
                !std::is_same_v<std::remove_cv_t<T>, long double>
            );
            update(&v, sizeof(T));
        }

    private:
        std::uint64_t v_[4];       // Four 64-bit stripe accumulators
        unsigned char buf_[32];    // Pending tail bytes not yet forming a full 32-byte stripe
        std::size_t buf_len_ = 0;  // Number of valid bytes currently stored in buf_
        std::uint64_t total_ = 0;  // Total number of bytes ingested across all update() calls
        std::uint64_t seed_;       // Original seed
};

// One-shot wrapper that computes the xxHash64 digest of a single buffer.
std::uint64_t xxhash64(
    const void* data,
    std::size_t len,
    std::uint64_t seed = 0
);

}  // namespace onze
