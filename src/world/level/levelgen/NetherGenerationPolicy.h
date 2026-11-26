#pragma once
// Persist these numeric values. Missing/unknown values MUST select LegacyCandidate.
// ReferenceFiniteV1 is the pinned 16-chunk/128-height, no-large-world profile.
// Its terrain core matches 529a366; see generation-INTEGRATION.md for limits.
enum class NetherGenerationPolicy {
    LegacyCandidate = 0,
    ReferenceFiniteV1 = 1
};
inline NetherGenerationPolicy netherGenerationPolicyFromSaved(int value) {
    return value == 1 ? NetherGenerationPolicy::ReferenceFiniteV1 : NetherGenerationPolicy::LegacyCandidate;
}
