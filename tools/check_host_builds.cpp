// x64 MSVC: cl /std:c++latest /EHsc /O2 /DNOMINMAX tools/check_host_builds.cpp
// Optional arguments are registered PBZ.exe files. Map their images read-only
// to exercise the bridge's loaded-byte checks without starting the game.
#include "../native/json_bridge/host_build.hpp"
#include <bcrypt.h>
#include <iostream>
#include <memory>
#pragma comment(lib,"bcrypt.lib")

using namespace PBZMC;
using Locator::need;

static std::string sha256(std::string_view data) {
    unsigned char hash[32]{};
    auto* input = reinterpret_cast<PUCHAR>(const_cast<char*>(data.data()));
    need(BCryptHash(BCRYPT_SHA256_ALG_HANDLE, nullptr, 0, input, static_cast<ULONG>(data.size()),
                    hash, sizeof hash) >= 0, "SHA-256 failed");
    constexpr char digit[] = "0123456789abcdef";
    std::string out;
    for (auto b : hash) { out += digit[b >> 4]; out += digit[b & 15]; }
    return out;
}

static void check_image(const wchar_t* path) {
    Locator::FileMap disk(path);
    const auto data = disk.bytes();
    const auto digest = sha256({reinterpret_cast<const char*>(data.data()), data.size()});
    const auto cl = HostVersion::changelist(path);
    const auto known = Host::resolve(data, nullptr, sha256, digest, cl);
    need(known.steam_build && known.cl == cl, "expected a registered executable with matching CL");

    using Handle = std::unique_ptr<void, decltype(&CloseHandle)>;
    auto raw = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    need(raw != INVALID_HANDLE_VALUE, "cannot open image");
    Handle file(raw, CloseHandle);
    Handle map(CreateFileMappingW(file.get(), nullptr, PAGE_READONLY | SEC_IMAGE, 0, 0, nullptr), CloseHandle);
    need(map != nullptr, "cannot create image mapping");
    std::unique_ptr<void, decltype(&UnmapViewOfFile)> view(
        MapViewOfFile(map.get(), FILE_MAP_READ, 0, 0, 0), UnmapViewOfFile);
    need(view != nullptr, "cannot map image");
    const auto loaded = Host::resolve(data, static_cast<HMODULE>(view.get()), sha256, digest, cl);
    need(loaded.steam_build == known.steam_build, "mapped build mismatch");
    std::cout << "PASS: Steam " << known.steam_build << " CL-" << cl << " file and mapped image\n";
}

int wmain(int argc, wchar_t** argv) try {
    const std::string unknown(64, '0');
    auto reject = [&](std::uint32_t cl) {
        try { Host::identify(unknown, cl); }
        catch (const std::runtime_error&) { return; }
        throw std::runtime_error("accepted unrecognized hash at CL-" + std::to_string(cl));
    };
    reject(0);
    reject(Host::auto_after_cl - 1);
    std::uint32_t latest{};
    for (const auto& b : Host::builds) {
        need(Host::identify(b.sha256, b.cl) == &b, "wrong registered profile");
        reject(b.cl);
        latest = std::max(latest, b.cl);
    }
    // A Steam release between 302256 and 304629 must remain eligible.
    need(!Host::identify(unknown, 303000), "lost intermediate build matching");
    need(!Host::identify(unknown, latest + 1), "lost newer build matching");
    std::cout << "PASS: registered, changed, intermediate and newer build policy\n";
    for (int i = 1; i < argc; ++i) check_image(argv[i]);
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
