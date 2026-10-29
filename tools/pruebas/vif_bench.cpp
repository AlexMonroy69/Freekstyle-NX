#define private public
#include "runtime/ps2_memory.h"
#undef private
#include <chrono>
#include <cstdio>
#include <random>
#include <vector>
#include <cstring>
int main(int argc, char **argv)
{
    std::mt19937 R(5);
    PS2Memory mem; mem.initialize();
    mem.setVu1MscalCallback([](uint32_t, uint32_t, uint32_t) {});
    mem.setGifPacketCallback([](const uint8_t *, uint32_t) {});
    // corriente típica: STCYCL 4/4, STMASK, y UNPACK V4-32 / V3-32 / V2-16 / V4-8 enmascarados o no, MSCAL cada pocos
    std::vector<uint8_t> s; auto w32 = [&](uint32_t v) { s.insert(s.end(), (uint8_t *)&v, (uint8_t *)&v + 4); };
    w32((0x01u << 24) | (4 << 8) | 4);
    w32(0x20u << 24); w32(0x00000000u);
    for (int k = 0; k < 400; ++k)
    {
        const uint32_t fm[4][2] = {{0, 3}, {0, 2}, {1, 1}, {2, 3}};
        static const int sel = getenv("FMT") ? atoi(getenv("FMT")) : -1;
        auto f = fm[sel >= 0 ? sel : (k % 4)];
        uint32_t vl = f[0], vn = f[1], num = 32;
        static const int msel = getenv("MASK") ? atoi(getenv("MASK")) : -1;
        bool m = msel >= 0 ? msel != 0 : (k % 3) == 0;
        w32((uint32_t(0x60 | (m ? 0x10 : 0) | (vn << 2) | vl) << 24) | (num << 16) | ((k * 37) % 0x300) | 0x8000u);
        uint32_t bits = (vn + 1) * (vl == 0 ? 32 : vl == 1 ? 16 : 8);
        uint32_t bytes = ((num * bits / 8) + 3) & ~3u;
        for (uint32_t i = 0; i < bytes; i += 4) w32((uint32_t)R());
        if (k % 8 == 7) w32((0x14u << 24) | 0x10);
    }
    VifOpBuffer ops; ops.reserve(1 << 20);
    const int reps = 300;
    auto t0 = std::chrono::steady_clock::now();
    for (int r = 0; r < reps; ++r) mem.processVIF1Data(s.data(), (uint32_t)s.size());
    auto t1 = std::chrono::steady_clock::now();
    for (int r = 0; r < reps; ++r) { ops.clear(); mem.decodeVIF1(s.data(), (uint32_t)s.size(), ops); }
    auto t2 = std::chrono::steady_clock::now();
    for (int r = 0; r < reps; ++r) mem.applyVIF1Ops(ops.data(), ops.size());
    auto t3 = std::chrono::steady_clock::now();
    auto ms = [](auto a, auto b) { return std::chrono::duration<double, std::milli>(b - a).count() / 300.0; };
    std::printf("bytes=%zu ops=%zu | procesar=%.3f ms  decodificar=%.3f ms  aplicar=%.3f ms\n", s.size(), ops.size(), ms(t0, t1), ms(t1, t2), ms(t2, t3));
}
