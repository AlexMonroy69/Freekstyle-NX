// Compilar dos veces (con el ps2_vif1_interpreter.cpp antiguo enlazado delante con -Wl,--allow-multiple-definition, y con el nuevo)
// contra build-game/ps2xRuntime/libps2_runtime.a y comparar la salida: tiene que ser idéntica.
// Diferencial del VIF1: corrientes de VIFcodes aleatorias por processVIF1Data; hash de todo lo que toca
// (memoria de datos y de código de VU1, registros del VIF, MSCAL/MSCNT, paquetes GIF, MSKPATH3).
#define private public
#include "runtime/ps2_memory.h"
#undef private
#include <cstdio>
#include <random>
#include <vector>
#include <cstring>

static uint64_t H = 1469598103934665603ull;
static void mix(const void *p, size_t n) { const uint8_t *b = (const uint8_t *)p; for (size_t i = 0; i < n; ++i) { H ^= b[i]; H *= 1099511628211ull; } }

int main(int argc, char **argv)
{
    const int cases = argc > 1 ? atoi(argv[1]) : 3000;
    const bool excludeMode2 = true;
    std::mt19937 R(argc > 2 ? atoi(argv[2]) : 1);
    PS2Memory mem;
    if (!mem.initialize()) { std::puts("init falló"); return 1; }
    mem.setVu1MscalCallback([](uint32_t pc, uint32_t top, uint32_t itop) { uint32_t v[4] = {1, pc, top, itop}; mix(v, 16); });
    mem.setVu1MscntCallback([](uint32_t top, uint32_t itop) { uint32_t v[3] = {2, top, itop}; mix(v, 12); });
    mem.setGifPacketCallback([](const uint8_t *d, uint32_t n) { uint32_t t = 3; mix(&t, 4); mix(&n, 4); mix(d, n); });
    auto r32 = [&] { return (uint32_t)R(); };
    for (int c = 0; c < cases; ++c)
    {
        // estado inicial aleatorio de la memoria de datos (para los campos que se quedan como estaban)
        for (uint32_t i = 0; i < PS2_VU1_DATA_SIZE; i += 4) { uint32_t v = r32(); std::memcpy(mem.getVU1Data() + i, &v, 4); }
        std::vector<uint8_t> s;
        auto w32 = [&](uint32_t v) { s.insert(s.end(), (uint8_t *)&v, (uint8_t *)&v + 4); };
        uint32_t mode = 0, gcl = 1, gwl = 1;
        { const uint32_t c0 = mem.vif1_regs.cycle; gcl = (c0 & 0xFF) ? (c0 & 0xFF) : 1; gwl = ((c0 >> 8) & 0xFF) ? ((c0 >> 8) & 0xFF) : 1; mode = mem.vif1_regs.mode & 3; }
        const int ncmd = 1 + R() % 40;
        std::vector<size_t> cuts;
        for (int k = 0; k < ncmd; ++k)
        {
            cuts.push_back(s.size());
            const int kind = R() % 20;
            if (kind < 8)
            {
                // UNPACK
                uint32_t vn = R() % 4, vl = R() % 4;
                if (vl == 3) vn = 3;
                const bool m = R() % 2;
                if (excludeMode2 && mode == 2 && vn != 3 && vn != 0) { mode = 0; w32((0x05u << 24) | 0); }
                const uint32_t num = 1 + R() % 40;
                const uint32_t imm = (R() % 0x400) | ((R() % 2) ? 0x4000u : 0) | ((R() % 3 == 0) ? 0x8000u : 0);
                w32((uint32_t(0x60 | (m ? 0x10 : 0) | (vn << 2) | vl) << 24) | (num << 16) | imm);
                uint32_t comps = vn + 1, bpc = vl == 0 ? 32 : vl == 1 ? 16 : vl == 2 ? 8 : 16;
                uint32_t bits = (vl == 3) ? 16 : comps * bpc;
                // generosidad: datos de sobra (el VIF consume lo que necesite según CL/WL)
                uint32_t srcVecs = num;
                if (gcl < gwl) { uint32_t full = num / gwl, rem = num % gwl; if (rem > gcl) rem = gcl; srcVecs = full * gcl + rem; }
                uint32_t bytes = ((srcVecs * ((bits + 7) / 8)) + 3) & ~3u;
                for (uint32_t i = 0; i < bytes; i += 4) w32(r32());
            }
            else if (kind == 8) { gwl = 1 + R() % 6; gcl = 1 + R() % 6; w32((0x01u << 24) | (gwl << 8) | gcl); } // STCYCL wl<<8|cl
            else if (kind == 9) { mode = R() % 4; w32((0x05u << 24) | mode); }               // STMOD

            else if (kind == 10) { w32(0x20u << 24); w32(r32()); }                           // STMASK
            else if (kind == 11) { w32(0x30u << 24); for (int i = 0; i < 4; ++i) w32(r32()); } // STROW
            else if (kind == 12) { w32(0x31u << 24); for (int i = 0; i < 4; ++i) w32(r32()); } // STCOL
            else if (kind == 13) w32((0x02u << 24) | (R() % 0x400));                         // OFFSET
            else if (kind == 14) w32((0x03u << 24) | (R() % 0x400));                         // BASE
            else if (kind == 15) w32((0x04u << 24) | (R() % 0x400));                         // ITOP
            else if (kind == 16) w32(((R() % 2 ? 0x14u : 0x17u) << 24) | (R() % 0x800));    // MSCAL / MSCNT
            else if (kind == 17) { const uint32_t n = 1 + R() % 4; w32((0x4Au << 24) | (n << 16) | (R() % 0x7F0)); for (uint32_t i = 0; i < n * 2; ++i) w32(r32()); } // MPG
            else if (kind == 18) { // DIRECT con una etiqueta GIF PACKED de nloop 1 y nreg 1 y su dato
                while (s.size() % 16 != 12) w32(0);
                w32((0x50u << 24) | 2);
                uint64_t tag = 1 | (1ull << 15) | (0ull << 58) | (1ull << 60);
                s.insert(s.end(), (uint8_t *)&tag, (uint8_t *)&tag + 8); w32(0); w32(0);
                for (int i = 0; i < 4; ++i) w32(r32());
            }
            else w32((0x06u << 24) | ((R() % 2) ? 0x8000u : 0)); // MSKPATH3
        }
        // en trozos (como las transferencias), cortando entre órdenes
        cuts.push_back(s.size());
        size_t at = 0;
        for (size_t k = 1; k < cuts.size(); ++k)
        {
            if (k + 1 < cuts.size() && R() % 3 != 0)
                continue;
            mem.processVIF1Data(s.data() + at, (uint32_t)(cuts[k] - at));
            at = cuts[k];
        }
        mix(mem.getVU1Data(), PS2_VU1_DATA_SIZE);
        mix(mem.getVU1Code(), PS2_VU1_CODE_SIZE);
        mix(&mem.vif1_regs, sizeof(mem.vif1_regs));
        uint8_t pm = mem.m_path3Masked; mix(&pm, 1);
        if ((c % 500) == 499) std::printf("caso %d %016llx\n", c + 1, (unsigned long long)H);
    }
    std::printf("total %016llx\n", (unsigned long long)H);
}
