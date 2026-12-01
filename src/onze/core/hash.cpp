// SPDX-License-Identifier: 0BSD
// Copyright (C) 2026 Jinyu Yang
//
// src/onze/core/hash.cpp -- xxHash64 by Yann Collet.
//
// The input is divided into 32-byte stripes. Each stripe has four 64-bit
// lanes, and each lane goes into its own accumulator. digest() merges the
// accumulators, mixes the bytes that remain, and then does the final
// avalanche.
//
// All arithmetic is unsigned and wraps at 2^64.

#include "onze/core/hash.h"

#include <bit>
#include <cstring>

namespace onze {
namespace {

// The 5 Official xxHash64 primes.
constexpr std::uint64_t P1 = 11400714785074694791ull,   // 0x9E3779B185EBCA87
                        P2 = 14029467366897019727ull,   // 0xC2B2AE3D27D4EB4F
                        P3 = 1609587929392839161ull,    // 0x165667B19E3779F9
                        P4 = 9650029242287828579ull,    // 0x85EBCA77C2B2AE63
                        P5 = 2870177450012600261ull;    // 0x27D4EB2F165667C5

// Unaligned little-endian load.
inline std::uint64_t read64(const unsigned char* p) {
    std::uint64_t v;
    std::memcpy(&v, p, 8);
    return v;
}
inline std::uint32_t read32(const unsigned char* p) {
    std::uint32_t v;
    std::memcpy(&v, p, 4);
    return v;
}

// Single xxHash64 lane update: Mixes one input lane into one accumulator.
inline std::uint64_t round1(std::uint64_t acc, std::uint64_t input) {
    acc += input * P2;
    acc = std::rotl(acc, 31);
    return acc * P1;
}

// Merges a finished stripe accumulator `val` into the combined hash state `acc`.
inline std::uint64_t merge(std::uint64_t acc, std::uint64_t val) {
    acc ^= round1(0, val);
    return acc * P1 + P4;
}

}  // namespace

XxHash64::XxHash64(std::uint64_t seed) : seed_(seed) {
    // Initial accumulators
    v_[0] = seed + P1 + P2;
    v_[1] = seed + P2;
    v_[2] = seed;
    v_[3] = seed - P1;
}

void XxHash64::update(const void* data, std::size_t len) {
    if (len == 0) return;

    const unsigned char* p = static_cast<const unsigned char*>(data);
    total_ += len;

    // Not enough data to complete a 32-byte stripe: buffer and return.
    if (len < 32 - buf_len_) {
        std::memcpy(buf_ + buf_len_, p, len);
        buf_len_ += len;
        return;
    }

    // If bytes were buffered from earlier calls, top up the buffer to 32 bytes
    // and consume it as one full stripe.
    if (buf_len_ > 0) {
        const std::size_t fill = 32 - buf_len_;
        std::memcpy(buf_ + buf_len_, p, fill);
        for (int i = 0; i < 4; ++i) {
            v_[i] = round1(v_[i], read64(buf_ + 8 * i));
        }
        p += fill;
        len -= fill;
        buf_len_ = 0;
    }

    // Process all full 32-byte stripes directly from the input buffer.
    if (len >= 32) {
        std::uint64_t v0 = v_[0], v1 = v_[1], v2 = v_[2], v3 = v_[3];
        do {
            v0 = round1(v0, read64(p + 0));
            v1 = round1(v1, read64(p + 8));
            v2 = round1(v2, read64(p + 16));
            v3 = round1(v3, read64(p + 24));
            p += 32;
            len -= 32;
        } while (len >= 32);
        v_[0] = v0; v_[1] = v1; v_[2] = v2; v_[3] = v3;
    }

    // Save any remaining trailing bytes for future updates or digest().
    if (len > 0) {
        std::memcpy(buf_, p, len);
        buf_len_ = len;
    }
}

std::uint64_t XxHash64::digest() const {
    std::uint64_t h;

    // Converge the four accumulators if at least one full 32-byte
    // stripe was processed; otherwise initialize directly from the seed.
    if (total_ >= 32) {
        h = std::rotl(v_[0], 1) +
            std::rotl(v_[1], 7) +
            std::rotl(v_[2], 12) +
            std::rotl(v_[3], 18);
        for (int i = 0; i < 4; ++i) {
            h = merge(h, v_[i]);
        }
    } else {
        h = seed_ + P5;
    }

    // Mix in the total message length.
    h += total_;

    // Mix the buffered tail bytes: 8-byte, then 4-byte, then 1-byte chunks.
    const unsigned char* p = buf_;
    std::size_t len = buf_len_;
    while (len >= 8) {
        h ^= round1(0, read64(p));
        h = std::rotl(h, 27) * P1 + P4;
        p += 8;
        len -= 8;
    }
    if (len >= 4) {
        h ^= static_cast<std::uint64_t>(read32(p)) * P1;
        h = std::rotl(h, 23) * P2 + P3;
        p += 4;
        len -= 4;
    }
    while (len > 0) {
        h ^= static_cast<std::uint64_t>(*p) * P5;
        h = std::rotl(h, 11) * P1;
        ++p;
        --len;
    }

    // Final avalanche.
    h ^= h >> 33;
    h *= P2;
    h ^= h >> 29;
    h *= P3;
    h ^= h >> 32;
    return h;
}

std::uint64_t xxhash64(const void* data, std::size_t len, std::uint64_t seed) {
    XxHash64 h(seed);
    h.update(data, len);
    return h.digest();
}

}  // namespace onze
