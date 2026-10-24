// Prueba: unpackMasked nuevo frente al original (copiado aquí), 13 formatos con datos aleatorios.
//   g++ -std=c++20 -O2 tools/pruebas/vif_unpack_mask.cpp -o /tmp/vif && /tmp/vif
#include <cstdint>
#include <cstring>
#include <cstdio>
#include <random>
#include <vector>
namespace {
    template <uint32_t VL, uint32_t VN>
    void unpackMasked(uint8_t *vuData, const uint8_t *src, uint32_t count, uint32_t vuAddr, uint32_t cl, uint32_t wl, bool zeroExtend,
                      uint32_t mask, const uint32_t *row, const uint32_t *col)
    {
        // Vectores de 4 palabras (NEON en ARM): cada elemento es un "y"/"o" de 16 bytes
        typedef uint32_t v4u __attribute__((vector_size(16)));
        constexpr uint32_t comps = VN + 1u;
        constexpr uint32_t bytes = (VL == 3u) ? 2u : comps * (VL == 0u ? 4u : VL == 1u ? 2u : 1u);
        // Campos que vienen del dato: con menos de 4 componentes (y sin repetir una sola), los que no
        // traen dato se quedan como estaban
        constexpr bool hasLane[4] = {true, VL == 3u || comps == 1u || comps > 1u, VL == 3u || comps == 1u || comps > 2u,
                                     VL == 3u || comps == 1u || comps > 3u};
        v4u selData[4], selOld[4], fixed[4];
        for (uint32_t p = 0; p < 4u; ++p)
        {
            const uint32_t m = mask >> (p * 8u);
            for (uint32_t f = 0; f < 4u; ++f)
            {
                const uint32_t spec = (m >> (f * 2u)) & 3u;
                const bool data = spec == 0u && hasLane[f];
                const bool keep = spec == 3u || (spec == 0u && !hasLane[f]);
                selData[p][f] = data ? ~0u : 0u;
                selOld[p][f] = keep ? ~0u : 0u;
                fixed[p][f] = spec == 1u ? row[f] : spec == 2u ? col[p] : 0u;
            }
        }
        // Posición dentro del ciclo CL/WL llevada a mano (antes: una división y un módulo por elemento)
        uint32_t cyclePos = 0, cycleBase = 0;
        for (uint32_t i = 0; i < count; ++i)
        {
            const uint32_t destVec = (cl == wl) ? ((vuAddr + i) & 0x3FFu) : ((vuAddr + cycleBase + cyclePos) & 0x3FFu);
            uint8_t *dst = vuData + destVec * 16u;
            const uint8_t *sv = src + i * bytes;
            v4u old, v = {0u, 0u, 0u, 0u};
            std::memcpy(&old, dst, 16);
            if constexpr (VL == 3u)
            {
                uint16_t packed;
                std::memcpy(&packed, sv, 2);
                v[0] = (packed & 0x1Fu) << 3;
                v[1] = ((packed >> 5) & 0x1Fu) << 3;
                v[2] = ((packed >> 10) & 0x1Fu) << 3;
                v[3] = ((packed >> 15) & 0x01u) << 7;
            }
            else if constexpr (VL == 0u && comps == 1u)
            {
                uint32_t x;
                std::memcpy(&x, sv, 4);
                v = v4u{x, x, x, x};
            }
            else if constexpr (VL == 0u)
                std::memcpy(&v, sv, comps * 4u); // los campos sin dato quedan a 0 (la máscara no los usa)
            else
            {
                uint32_t in[comps];
                for (uint32_t c = 0; c < comps; ++c)
                {
                    if constexpr (VL == 1u)
                    {
                        uint16_t raw;
                        std::memcpy(&raw, sv + c * 2u, 2);
                        in[c] = zeroExtend ? static_cast<uint32_t>(raw) : static_cast<uint32_t>(static_cast<int32_t>(static_cast<int16_t>(raw)));
                    }
                    else
                        in[c] = zeroExtend ? static_cast<uint32_t>(sv[c]) : static_cast<uint32_t>(static_cast<int32_t>(static_cast<int8_t>(sv[c])));
                }
                if constexpr (comps == 1u)
                    v = v4u{in[0], in[0], in[0], in[0]};
                else
                    for (uint32_t c = 0; c < comps; ++c)
                        v[c] = in[c];
            }
            const uint32_t p = cyclePos > 3u ? 3u : cyclePos;
            const v4u out = (v & selData[p]) | (old & selOld[p]) | fixed[p];
            std::memcpy(dst, &out, 16);
            if (++cyclePos == wl)
            {
                cyclePos = 0;
                cycleBase += cl;
            }
        }
    }

    template <uint32_t VL, uint32_t VN>
    void unpackMaskedOld(uint8_t *vuData, const uint8_t *src, uint32_t count, uint32_t vuAddr, uint32_t cl, uint32_t wl, bool zeroExtend,
                      uint32_t mask, const uint32_t *row, const uint32_t *col)
    {
        constexpr uint32_t comps = VN + 1u;
        constexpr uint32_t bytes = (VL == 3u) ? 2u : comps * (VL == 0u ? 4u : VL == 1u ? 2u : 1u);
        uint32_t cyclePos = 0, cycleBase = 0;
        for (uint32_t i = 0; i < count; ++i)
        {
            const uint32_t destVec = (cl == wl) ? ((vuAddr + i) & 0x3FFu) : ((vuAddr + cycleBase + cyclePos) & 0x3FFu);
            uint8_t *dst = vuData + destVec * 16u;
            const uint8_t *sv = src + i * bytes;
            uint32_t old[4], v[4];
            std::memcpy(old, dst, 16);
            if constexpr (VL == 3u)
            {
                uint16_t packed;
                std::memcpy(&packed, sv, 2);
                v[0] = (packed & 0x1Fu) << 3;
                v[1] = ((packed >> 5) & 0x1Fu) << 3;
                v[2] = ((packed >> 10) & 0x1Fu) << 3;
                v[3] = ((packed >> 15) & 0x01u) << 7;
            }
            else
            {
                uint32_t in[comps];
                for (uint32_t c = 0; c < comps; ++c)
                {
                    if constexpr (VL == 0u)
                        std::memcpy(&in[c], sv + c * 4u, 4);
                    else if constexpr (VL == 1u)
                    {
                        uint16_t raw;
                        std::memcpy(&raw, sv + c * 2u, 2);
                        in[c] = zeroExtend ? static_cast<uint32_t>(raw) : static_cast<uint32_t>(static_cast<int32_t>(static_cast<int16_t>(raw)));
                    }
                    else
                        in[c] = zeroExtend ? static_cast<uint32_t>(sv[c]) : static_cast<uint32_t>(static_cast<int32_t>(static_cast<int8_t>(sv[c])));
                }
                if constexpr (comps == 1u)
                    v[0] = v[1] = v[2] = v[3] = in[0];
                else
                    for (uint32_t c = 0; c < 4u; ++c)
                        v[c] = c < comps ? in[c] : old[c];
            }
            const uint32_t m = mask >> ((cyclePos > 3u ? 3u : cyclePos) * 8u);
            const uint32_t colValue = col[cyclePos > 3u ? 3u : cyclePos];
            for (uint32_t f = 0; f < 4u; ++f)
            {
                const uint32_t spec = (m >> (f * 2u)) & 3u;
                old[f] = spec == 0u ? v[f] : spec == 1u ? row[f] : spec == 2u ? colValue : old[f];
            }
            std::memcpy(dst, old, 16);
            if (++cyclePos == wl)
            {
                cyclePos = 0;
                cycleBase += cl;
            }
        }
    }

}
template <uint32_t VL, uint32_t VN>
int prueba(std::mt19937 &rng, int casos)
{
    int malos = 0;
    for (int k = 0; k < casos; ++k)
    {
        std::vector<uint8_t> a(0x4000), b, src(4096);
        for (auto &x : a) x = rng();
        for (auto &x : src) x = rng();
        b = a;
        uint32_t row[4], col[4];
        for (auto &x : row) x = rng();
        for (auto &x : col) x = rng();
        const uint32_t mask = rng();
        const uint32_t cl = 1 + rng() % 8, wl = (rng() % 3 == 0) ? cl : 1 + rng() % 8;
        const uint32_t count = rng() % 200, vuAddr = rng() % 0x400;
        const bool ze = rng() & 1;
        unpackMasked<VL, VN>(a.data(), src.data(), count, vuAddr, cl, wl, ze, mask, row, col);
        unpackMaskedOld<VL, VN>(b.data(), src.data(), count, vuAddr, cl, wl, ze, mask, row, col);
        if (a != b && malos++ < 3) std::printf("DIFERENTE VL=%u VN=%u caso %d\n", VL, VN, k);
    }
    return malos;
}
int main()
{
    std::mt19937 rng(12345);
    int m = 0;
    const int n = 20000;
    m += prueba<0,0>(rng,n); m += prueba<0,1>(rng,n); m += prueba<0,2>(rng,n); m += prueba<0,3>(rng,n);
    m += prueba<1,0>(rng,n); m += prueba<1,1>(rng,n); m += prueba<1,2>(rng,n); m += prueba<1,3>(rng,n);
    m += prueba<2,0>(rng,n); m += prueba<2,1>(rng,n); m += prueba<2,2>(rng,n); m += prueba<2,3>(rng,n);
    m += prueba<3,3>(rng,n);
    std::printf("%d casos distintos de %d\n", m, 13 * n);
    return m != 0;
}
