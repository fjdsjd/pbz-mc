#pragma once
#include "host_locator.hpp"
#include "host_version.hpp"

namespace PBZMC::Host {
struct Build {
    std::string_view sha256;
    std::uint32_t steam_build, cl, take_damage, apply_health, modify_attribute, activate_state, retry_a, retry_b;
};
inline constexpr Build builds[] = {
#include "host_builds.inc"
};

// Pinning another Steam update must not disable auto-detection for intervening
// releases. A different executable claiming a pinned CL still needs review.
inline constexpr std::uint32_t auto_after_cl = 302256;
inline const Build* identify(std::string_view digest, std::uint32_t cl) {
    for (const auto& b : builds) if (b.sha256 == digest) return &b;
    Locator::need(cl != 0, "unrecognized PBZ product or engine family");
    for (const auto& b : builds)
        Locator::need(cl != b.cl, "executable SHA-256 differs from registered PBZ build");
    Locator::need(cl > auto_after_cl, "PBZ build predates automatic compatibility checks");
    return nullptr;
}

// Both the preflight and the live bridge verify the entire fingerprint set.
// For registered binaries the independent result must also match the table.
template<class Digest> Build resolve(Locator::Bytes bytes, HMODULE loaded, Digest sha,
                                     std::string_view digest, std::uint32_t cl) {
    const auto* known = identify(digest, cl);
    if (!loaded) Locator::check_loader(bytes);
    const auto a = Locator::locate(bytes, loaded, sha);
    if (known) {
        const Locator::Addresses pinned{known->take_damage, known->apply_health, known->modify_attribute,
            known->activate_state, known->retry_a, known->retry_b};
        Locator::need(a == pinned, "native locations differ from registered build");
        return *known;
    }
    return {{}, 0, cl, a[0], a[1], a[2], a[3], a[4], a[5]};
}
}
