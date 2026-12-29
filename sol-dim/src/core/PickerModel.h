#pragma once

#include "core/Types.h"

namespace sdim {

constexpr int kMaxCandidates = 80;

// Builds the "currently open windows" list for the one-click rule picker.
// Keeps z-order (top-most first), deduplicates nothing, and marks windows
// that already match an existing rule.
QList<WindowCandidate> buildCandidates(const Snapshot& snapshot,
                                       const DimConfig& cfg);

// Adds a rule for a picked window: process name when known, else title.
Rule candidateRule(const WindowCandidate& candidate);

// True when |rule| targets the window described by |candidate|.
bool candidateMatchesRule(const WindowCandidate& candidate, const Rule& rule);

}  // namespace sdim
