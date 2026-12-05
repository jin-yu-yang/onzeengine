// SPDX-License-Identifier: 0BSD
// Copyright (C) 2026 Jinyu Yang
//
// onze/core/types.h -- core ids, simulation constants, vectors, and helpers.
//
// Floating-point helpers in this header are ONZE_FP_INLINE free functions
// (core/fp.h): every translation unit keeps its own copy compiled with its own
// flags, so a host cannot share different arithmetic with the core at link time.
#pragma once

#include <cstdint>

#include "onze/core/fp.h"

namespace onze {

    using Tick = std::uint32_t;     // 60 per second
    using PlayerId = std::uint8_t;  // 0..21; 0-10 players home, 11-21 players away
    using TeamId = std::uint8_t;    // 0 home, 1 away

    inline constexpr std::uint8_t kNone = 0xFF;
    inline constexpr int kPlayers = 22;
    inline constexpr int kTeamSize = 11;
    inline constexpr int kTicksPerSecond = 60;
    inline constexpr int kSubSteps = 4;             // ball sub-steps per tick; 240 Hz
    inline constexpr int kDecisionPeriod = 6;       // brain runs every 6 ticks; 10 Hz
    inline constexpr double kTickDt = 1.0 / 60.0;
    inline constexpr double kSubDt = 1.0 / 240.0;

    constexpr TeamId team_of(PlayerId p) { return static_cast<TeamId>(p / kTeamSize); }
    constexpr int slot_of(PlayerId p) { return p % kTeamSize; }
    constexpr PlayerId player_id(TeamId t, int slot) { return static_cast<PlayerId>(t * kTeamSize + slot); }

    // State vectors (float, stored in WorldState).
    struct Vec2 {
        float x, y;
    };
    struct Vec3 {
        float x, y, z;
    };

    // Computation vectors: search, prediction and physics steps work in double and
    // round to float when they write state. Their operators are ONZE_FP_INLINE free
    // functions (core/fp.h).
    struct Vec2d {
        double x = 0.0, y = 0.0;
        };
    struct Vec3d {
        double x = 0.0, y = 0.0, z = 0.0;
    };

    ONZE_FP_INLINE constexpr Vec2d operator+(Vec2d a, Vec2d b) { return {a.x + b.x, a.y + b.y}; }
    ONZE_FP_INLINE constexpr Vec2d operator-(Vec2d a, Vec2d b) { return {a.x - b.x, a.y - b.y}; }
    ONZE_FP_INLINE constexpr Vec2d operator*(Vec2d a, double s) { return {a.x * s, a.y * s}; }
    ONZE_FP_INLINE constexpr Vec2d operator*(double s, Vec2d a) { return a * s; }
    ONZE_FP_INLINE constexpr double dot(Vec2d a, Vec2d b) { return a.x * b.x + a.y * b.y; }
    ONZE_FP_INLINE constexpr double cross(Vec2d a, Vec2d b) { return a.x * b.y - a.y * b.x; }

    ONZE_FP_INLINE constexpr Vec3d operator+(Vec3d a, Vec3d b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
    ONZE_FP_INLINE constexpr Vec3d operator-(Vec3d a, Vec3d b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
    ONZE_FP_INLINE constexpr Vec3d operator*(Vec3d a, double s) { return {a.x * s, a.y * s, a.z * s}; }
    ONZE_FP_INLINE constexpr Vec3d operator*(double s, Vec3d a) { return a * s; }
    ONZE_FP_INLINE constexpr double dot(Vec3d a, Vec3d b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
    ONZE_FP_INLINE constexpr Vec3d cross(Vec3d a, Vec3d b) { 
        return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; 
    }

    // Conversions and projections between state (float) and computation (double) vectors.
    ONZE_FP_INLINE constexpr Vec2d to_d(Vec2 v) { return {v.x, v.y}; }
    ONZE_FP_INLINE constexpr Vec3d to_d(Vec3 v) { return {v.x, v.y, v.z}; }
    ONZE_FP_INLINE constexpr Vec2 to_f(Vec2d v) { return {static_cast<float>(v.x), static_cast<float>(v.y)}; }
    ONZE_FP_INLINE constexpr Vec3 to_f(Vec3d v) { 
        return {static_cast<float>(v.x), static_cast<float>(v.y), static_cast<float>(v.z)};
    }
    ONZE_FP_INLINE constexpr Vec2d xy(Vec3d v) { return {v.x, v.y}; }

    // Clamps x to [lo, hi] (precondition: lo <= hi). Propagates NaN; uses
    // ONZE_FP_INLINE instead of std::clamp to avoid external-linkage COMDAT sharing.
    ONZE_FP_INLINE constexpr double clampd(double x, double lo, double hi) {
        return x < lo ? lo : x > hi ? hi : x; 
    }
    
}  // namespace onze