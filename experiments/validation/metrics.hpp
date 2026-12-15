// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Mrunmoy <mrunmoy@gmail.com>
#pragma once
#include <cstdint>
namespace experiment
{
enum Phase : unsigned { header, reservations, structure, siblings, properties, phandles, semantics, phase_count };
struct Metrics { std::uint64_t ticks[phase_count]{}, reads[phase_count]{}, work[phase_count]{}, scans[phase_count]{}; };
extern Metrics metrics;
extern bool enabled;
extern unsigned phase;
extern std::uint64_t previous;
std::uint64_t clock() noexcept;
inline void account() noexcept { auto now=clock(); if(enabled) metrics.ticks[phase]+=now-previous; previous=now; }
struct Scope
{
 unsigned old;
 explicit Scope(unsigned p) noexcept : old(phase) { account(); phase=p; }
 ~Scope() { account(); phase=old; }
};
inline void reset() noexcept { enabled=false; metrics={}; phase=header; previous=clock(); enabled=true; }
inline void finish() noexcept { account(); enabled=false; }
}
