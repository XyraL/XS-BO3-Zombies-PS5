// Command line for the Black Ops 3 part of Loadstone's compiler (GPL-3.0, see LICENSE and SOURCE.txt).
// t7c <in.gsc> <out.gscc> [version byte, default 1b]
#include "stdinc.hpp"
#include "t6/t6.hpp"
#include "t7/t7_compiler.hpp"
#include <fstream>
#include <iterator>
#include <iostream>

int main(int argc, char** argv)
{
    if (argc < 3) { std::cerr << "t7c <in.gsc> <out.gscc> [version]\n"; return 2; }
    try
    {
        std::ifstream in(argv[1], std::ios::binary);
        if (!in) { std::cerr << "can't read " << argv[1] << "\n"; return 2; }
        std::vector<std::uint8_t> src((std::istreambuf_iterator<char>(in)), {});
        xsk::arc::t6::context ctx(xsk::arc::t6::platform::ps4);
        ctx.init(xsk::arc::build::prod, [](std::string const& f) -> std::vector<std::uint8_t> { throw std::runtime_error("cannot read " + f); });
        std::string const name = "scripts/shared/duplicaterender_mgr.gsc";
        auto out = xsk::arc::t7::compile(name, src.data(), src.size());
        if (out.size() < 0x48) throw std::runtime_error("no output");
        out[7] = static_cast<std::uint8_t>(std::stoi(argc > 3 ? argv[3] : "1b", nullptr, 16));
        std::ofstream(argv[2], std::ios::binary).write(reinterpret_cast<char const*>(out.data()), static_cast<std::streamsize>(out.size()));
        std::cout << out.size() << " bytes\n";
        return 0;
    }
    catch (std::exception const& e) { std::cerr << e.what() << "\n"; return 1; }
}
