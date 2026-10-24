// Prueba: árbitro GIF nuevo (ps2_gif_arbiter.cpp) frente al original (copiado aquí), mismo orden de paquetes.
//   cd work/PS2Recomp/ps2xRuntime && g++ -std=c++20 -O2 -Iinclude ../../../tools/pruebas/gif_arbiter.cpp src/lib/gs/ps2_gif_arbiter.cpp -o /tmp/arb && /tmp/arb
// Árbitro GIF nuevo (ps2_gif_arbiter.cpp) contra el original: mismo orden de paquetes procesados
#include "runtime/gs/ps2_gif_arbiter.h"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <random>
#include <vector>
extern int g_fkGifPath;
namespace viejo
{
    struct Pkt { GifPathId pathId; bool path2DirectHl = false; bool path3Image = false; std::vector<uint8_t> data; };
    struct Arb
    {
        GifArbiter::ProcessPacketFn fn;
        std::vector<Pkt> q;
        static bool img(const uint8_t *d, uint32_t n) { if (!d || n < 16u) return false; uint64_t t; std::memcpy(&t, d, 8); return ((t >> 58) & 3u) == 2u; }
        void submit(GifPathId id, const uint8_t *d, uint32_t n, bool hl)
        {
            if (!d || n < 16 || !fn) return;
            Pkt p; p.pathId = id; p.path2DirectHl = id == GifPathId::Path2 && hl; p.path3Image = id == GifPathId::Path3 && img(d, n);
            p.data.assign(d, d + n); q.push_back(std::move(p));
        }
        void drain()
        {
            if (!fn) return;
            std::stable_sort(q.begin(), q.end(), [](const Pkt &a, const Pkt &b) {
                if (a.path2DirectHl != b.path2DirectHl || a.path3Image != b.path3Image)
                {
                    if (a.path3Image && b.path2DirectHl) return true;
                    if (a.path2DirectHl && b.path3Image) return false;
                }
                return static_cast<uint8_t>(a.pathId) < static_cast<uint8_t>(b.pathId);
            });
            for (size_t i = 0; i < q.size(); ++i)
            {
                // copia: push_back de una reentrada podría mover el vector
                std::vector<uint8_t> d = q[i].data;
                if (!d.empty()) { g_fkGifPath = int(q[i].pathId); fn(d.data(), uint32_t(d.size())); g_fkGifPath = -1; }
            }
            q.clear();
        }
    };
}
int main()
{
    std::mt19937 rng(7);
    int malos = 0;
    for (int caso = 0; caso < 200000; ++caso)
    {
        std::vector<uint32_t> logA, logB;
        GifArbiter nuevo;
        viejo::Arb antiguo;
        // Paquete: 16..64 bytes; el primer byte es su número; bit 0x80 del byte 1 = al procesarse manda otro
        auto hacer = [&](uint32_t num, int kind, std::vector<uint8_t> &p) {
            p.assign(16 + 16 * (rng() % 4), 0);
            p[0] = uint8_t(num); p[1] = uint8_t(num >> 8); p[2] = uint8_t(rng() % 4 == 0 ? 0x80 : 0);
            if (kind == 1) { uint64_t t = 2ull << 58; std::memcpy(p.data(), &t, 8); p[0] = uint8_t(num); p[1] = uint8_t(num >> 8); }
        };
        int reentradas = 0;
        GifArbiter *pn = &nuevo;
        viejo::Arb *pa = &antiguo;
        nuevo.setProcessPacketFn([&](const uint8_t *d, uint32_t n) {
            logA.push_back(d[0] | (d[1] << 8) | (n << 16) | (uint32_t(g_fkGifPath) << 28));
            if ((d[2] & 0x80) && reentradas < 3) { ++reentradas; std::vector<uint8_t> p(32, 0); p[0] = 0xEE; pn->submit(GifPathId::Path3, p.data(), 32); }
        });
        int reentradasB = 0;
        antiguo.fn = [&](const uint8_t *d, uint32_t n) {
            logB.push_back(d[0] | (d[1] << 8) | (n << 16) | (uint32_t(g_fkGifPath) << 28));
            if ((d[2] & 0x80) && reentradasB < 3) { ++reentradasB; std::vector<uint8_t> p(32, 0); p[0] = 0xEE; pa->submit(GifPathId::Path3, p.data(), 32, false); }
        };
        const int ops = 1 + rng() % 12;
        for (int k = 0; k < ops; ++k)
        {
            const GifPathId id = GifPathId(1 + rng() % 3);
            const bool hl = rng() & 1;
            std::vector<uint8_t> p;
            hacer(uint32_t(caso * 16 + k), (id == GifPathId::Path3 && (rng() & 1)) ? 1 : 0, p);
            const int op = rng() % 3;
            if (op == 0) { nuevo.submit(id, p.data(), uint32_t(p.size()), hl); antiguo.submit(id, p.data(), uint32_t(p.size()), hl); }
            else if (op == 1) { nuevo.drain(); antiguo.drain(); }
            else { nuevo.submitAndDrain(id, p.data(), uint32_t(p.size()), hl); antiguo.submit(id, p.data(), uint32_t(p.size()), hl); antiguo.drain(); }
        }
        nuevo.drain(); antiguo.drain();
        if (logA != logB && malos++ < 5) std::printf("distinto en el caso %d (%zu frente a %zu paquetes)\n", caso, logA.size(), logB.size());
    }
    std::printf("%d casos distintos de 200000\n", malos);
    return malos != 0;
}
