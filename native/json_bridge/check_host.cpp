// Read-only preflight for registered and automatically matched game builds.
#include <algorithm>
#include <iostream>
#include <Windows.h>
#include <bcrypt.h>
#include "host_build.hpp"
#pragma comment(lib,"bcrypt.lib")
int wmain(int argc,wchar_t** argv) {
    std::uint32_t cl{};
    try {
        if(argc!=2) throw std::runtime_error("expected PBZ.exe path");
        PBZMC::Locator::FileMap file(argv[1]);
        const auto bytes=file.bytes();
        cl=PBZMC::HostVersion::changelist(argv[1]);
        auto sha=[](std::string_view src) {
            std::array<unsigned char,32> result{};
            if(BCryptHash(BCRYPT_SHA256_ALG_HANDLE,nullptr,0,reinterpret_cast<PUCHAR>(const_cast<char*>(src.data())),
                static_cast<ULONG>(src.size()),result.data(),static_cast<ULONG>(result.size()))<0) throw std::runtime_error("cannot verify code SHA-256");
            static constexpr char hex[]="0123456789abcdef";std::string out;
            for(auto c:result) {out+=hex[c>>4];out+=hex[c&15];}return out;
        };
        const auto digest=sha({reinterpret_cast<const char*>(bytes.data()),bytes.size()});
        const auto build=PBZMC::Host::resolve(bytes,nullptr,sha,digest,cl);
        std::cout<<"PBZMC-HOST: CL-"<<build.cl<<" matched both loader globals and all 6 native locations. ";
        if(build.steam_build) std::cout<<"Steam "<<build.steam_build<<"\n";
        else std::cout<<"Auto-detected\n";
        return 0;
    } catch(const std::exception& e) {
        std::cout<<"PBZMC-HOST: CL-"<<cl<<": "<<e.what()<<"\n";return 1;
    }
}
