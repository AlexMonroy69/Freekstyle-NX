// Prueba de la tabla de clases de dirección del código traducido (g_ps2AddrClass, ps2_memory.cpp): para las
// 2^32 direcciones y los 5 tamaños de acceso, cada uno debe ir al mismo sitio que con Ps2IsSpecialAddress.
//   cd work/PS2Recomp/ps2xRuntime && g++ -std=gnu++20 -O2 -Iinclude -I../ps2xIOP/include ../../../tools/pruebas/ee_clases.cpp -o /tmp/clases && /tmp/clases
#include "runtime/ps2_address.h"
#include <cstdio>
uint8_t g_ps2AddrClass[4096];
std::atomic<bool> g_ps2DmacCausePending{false};
int main()
{
    for (uint32_t mb = 0; mb < 4096u; ++mb)
    {
        const uint32_t base = mb << 20;
        if ((base & 0x7FF00000u) == PS2_SCRATCHPAD_BASE) { g_ps2AddrClass[mb] = kPs2AddrScratch; continue; }
        bool special = false, direct = false;
        for (uint32_t off = 0; off < (1u << 20); off += 0x1000u)
            (Ps2IsSpecialAddress(base + off) ? special : direct) = true;
        g_ps2AddrClass[mb] = special ? (direct ? kPs2AddrMixed : kPs2AddrSpecial) : kPs2AddrRam;
    }
    unsigned long long n[4] = {}, bad = 0;
    for (uint32_t bytes = 1; bytes <= 16; bytes <<= 1)
    {
        uint32_t a = 0;
        do
        {
            const bool oldSpecial = Ps2IsSpecialAddress(a);
            const uint8_t c = Ps2AddrClass(a);
            int nuevo; // 0 directo RAM, 1 runtime, 2 scratchpad directo
            if (c == kPs2AddrRam) nuevo = 0;
            else if (c == kPs2AddrScratch && (a & 0x7FFFC000u) == PS2_SCRATCHPAD_BASE && (a & (bytes - 1u)) == 0u) nuevo = 2;
            else nuevo = oldSpecial ? 1 : 0;
            bool ok;
            if (nuevo == 0) ok = !oldSpecial;
            else if (nuevo == 1) ok = oldSpecial;
            else ok = oldSpecial && ps2IsScratchpadAddress(a) && ps2ScratchpadOffset(a) == (a & 0x3FFFu) &&
                      ps2ScratchpadOffset(a) + bytes <= PS2_SCRATCHPAD_SIZE;
            ++n[nuevo];
            if (!ok && bad++ < 10) std::printf("MAL: %08x tamaño %u nuevo=%d antiguo=%d\n", a, bytes, nuevo, oldSpecial);
        } while (++a != 0);
    }
    std::printf("directo=%llu runtime=%llu scratchpad=%llu, diferencias=%llu\n", n[0], n[1], n[2], bad);
    return bad != 0;
}
