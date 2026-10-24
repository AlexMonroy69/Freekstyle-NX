// gs_quien_pinta: reproduce un vsync grabado (R + L3 + R3, grabaciones/gsNNNN.bin) con el rasterizador por CPU y
// dice qué primitivas cambian unos píxeles dados del búfer de color, con todo su estado del GS (textura, prueba
// alfa, mezcla, Z...). Sirve para saber cómo dibuja el juego algo que en la consola sale mal (la rueda de la moto).
//
// Compilar (desde work/PS2Recomp, tras build.sh):
//   g++ -std=c++20 -O2 -Ips2xRuntime/include ../../tools/gs_quien_pinta.cpp \
//       build-game/ps2xRuntime/libps2_runtime.a build-game/ps2xIOP/libps2_iop.a \
//       build-game/_deps/raylib-build/raylib/libraylib.a -lpthread -ldl -lGL -lX11 \
//       -Wl,--unresolved-symbols=ignore-all -o gs_quien_pinta
// Uso: gs_quien_pinta grabacion.bin fbp x0 y0 x1 y1   (rectángulo en píxeles del búfer de FBP fbp, ancho 512)
#include "runtime/gs/gs_backend.h"
#include "runtime/gs/gs_cpu_backend.h"
#include "runtime/gs/gs_threaded_backend.h"
#include "runtime/gs/ps2_gs_memory.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

namespace
{
    class Espia : public GSRasterBackend
    {
    public:
        GSCpuBackend cpu;
        const uint8_t *vram = nullptr;
        uint32_t fbp = 0, x0 = 0, y0 = 0, x1 = 0, y1 = 0;
        size_t n = 0;
        std::vector<uint32_t> antes;

        void leer(std::vector<uint32_t> &out) const
        {
            out.clear();
            for (uint32_t y = y0; y < y1; ++y)
                for (uint32_t x = x0; x < x1; ++x)
                    out.push_back(GSMem::ReadCT32(const_cast<uint8_t *>(vram), fbp << 5, 8, x, y));
        }

        void Initialize(uint8_t *vram, uint32_t size) override
        {
            cpu.Initialize(vram, size);
            this->vram = vram;
            leer(antes);
        }
        void Reset() override { cpu.Reset(); }
        std::vector<std::pair<uint64_t, size_t>> destinos; // (fbp, fbw, psm) -> primitivas
        void Submit(const GSPrimitiveBatch &b) override
        {
            cpu.Submit(b);
            ++n;
            const GSFrameReg &fr = b.state.context.frame;
            const uint64_t k = (uint64_t(fr.fbp) << 16) | (uint64_t(fr.fbw) << 8) | fr.psm;
            bool hay = false;
            for (auto &d : destinos)
                if (d.first == k)
                {
                    ++d.second;
                    hay = true;
                }
            if (!hay)
                destinos.push_back({k, 1});
            std::vector<uint32_t> ahora;
            leer(ahora);
            size_t cambios = 0;
            for (size_t i = 0; i < ahora.size(); ++i)
                cambios += ahora[i] != antes[i];
            if (cambios)
                describir(b, cambios);
            antes.swap(ahora);
        }
        void describir(const GSPrimitiveBatch &b, size_t cambios)
        {
            const GSDrawState &s = b.state;
            const GSContext &c = s.context;
            const GSTex0Reg &t = c.tex0;
            std::printf("prim %zu: %zu px | tipo %u tme %u abe %u fst %u fge %u iip %u ctxt %u | frame fbp %u psm %u msk %08x | "
                        "zbuf zbp %u psm %u msk %u | test %llx alpha %llx pabe %u fba %llx | tex0 tbp %u tbw %u psm %u tw %u th %u "
                        "tcc %u tfx %u cbp %u cpsm %u csm %u csa %u | tex1 %llx clamp %llx texa %u/%u/%u | colclamp %llx dthe %llx\n",
                        n, cambios, s.prim.type, s.prim.tme, s.prim.abe, s.prim.fst, s.prim.fge, s.prim.iip, s.prim.ctxt,
                        c.frame.fbp, c.frame.psm, c.frame.fbmsk, c.zbuf.zbp, c.zbuf.psm, c.zbuf.zmask,
                        (unsigned long long)c.test, (unsigned long long)c.alpha, s.pabe, (unsigned long long)c.fba, t.tbp0, t.tbw,
                        t.psm, t.tw, t.th, t.tcc, t.tfx, t.cbp, t.cpsm, t.csm, t.csa, (unsigned long long)c.tex1,
                        (unsigned long long)c.clamp, s.texa.ta0, s.texa.aem, s.texa.ta1, (unsigned long long)s.colclamp,
                        (unsigned long long)s.dthe);
            for (int k = 0; k < b.vertexCount; ++k)
            {
                const GSVertex &v = b.vertices[k];
                std::printf("    v%d xy %.1f %.1f z %.0f rgba %u %u %u %u q %g st %g %g uv %u %u\n", k, v.x, v.y, v.z, v.r, v.g, v.b,
                            v.a, v.q, v.s, v.t, v.u, v.v);
            }
        }
        void LoadClut(const GSTex0Reg &a, const GSTexClutReg &b) override { cpu.LoadClut(a, b); }
        void BeginTransfer(const GSTransferCommand &c) override { cpu.BeginTransfer(c); }
        void UploadImage(const uint8_t *d, uint32_t s) override { cpu.UploadImage(d, s); }
        void Flush() override { cpu.Flush(); }
        void TextureFlush() override { cpu.TextureFlush(); }
        void Sync(GSSyncReason r) override { cpu.Sync(r); }
        PresentationFrame Present(const GSPresentationRequest &r) override { return cpu.Present(r); }
        bool ClearFramebuffer(const GSContext &c, uint32_t rgba) override { return cpu.ClearFramebuffer(c, rgba); }
        uint32_t ConsumeLocalToHostBytes(uint8_t *d, uint32_t m) override { return cpu.ConsumeLocalToHostBytes(d, m); }
        uint32_t ReadVram(uint32_t psm, uint32_t base, uint32_t bw, uint32_t x, uint32_t y) const override
        {
            return cpu.ReadVram(psm, base, bw, x, y);
        }
        void WriteVram(uint32_t psm, uint32_t base, uint32_t bw, uint32_t x, uint32_t y, uint32_t v) override
        {
            cpu.WriteVram(psm, base, bw, x, y, v);
        }
        void SnapshotVram(std::vector<uint8_t> &o) const override { cpu.SnapshotVram(o); }
        GSTransferSnapshot GetTransferSnapshot() const override { return cpu.GetTransferSnapshot(); }
    };
}

int main(int argc, char **argv)
{
    if (argc < 7)
    {
        std::fprintf(stderr, "uso: gs_quien_pinta grabacion.bin fbp x0 y0 x1 y1\n");
        return 1;
    }
    FILE *f = std::fopen(argv[1], "rb");
    if (!f)
        return 1;
    std::vector<uint8_t> file;
    std::fseek(f, 0, SEEK_END);
    file.resize(static_cast<size_t>(std::ftell(f)));
    std::fseek(f, 0, SEEK_SET);
    if (std::fread(file.data(), 1, file.size(), f) != file.size())
        return 1;
    std::fclose(f);
    uint32_t magic[2];
    std::memcpy(magic, file.data(), 8);
    const uint32_t vramSize = magic[1];
    std::vector<uint8_t> vram(file.data() + 8, file.data() + 8 + vramSize);
    const uint8_t *cmds = file.data() + 8 + vramSize;
    const size_t cmdBytes = file.size() - 8 - vramSize;

    Espia e;
    e.fbp = static_cast<uint32_t>(std::atoi(argv[2]));
    e.x0 = static_cast<uint32_t>(std::atoi(argv[3]));
    e.y0 = static_cast<uint32_t>(std::atoi(argv[4]));
    e.x1 = static_cast<uint32_t>(std::atoi(argv[5]));
    e.y1 = static_cast<uint32_t>(std::atoi(argv[6]));
    e.Initialize(vram.data(), vramSize);
    GSThreadedBackend::replay(e, cmds, cmdBytes);
    // FK_QP_PPM=archivo: el rectángulo vigilado tal como queda al final
    if (const char *ppm = std::getenv("FK_QP_PPM"))
        if (FILE *o = std::fopen(ppm, "wb"))
        {
            std::vector<uint32_t> fin;
            e.leer(fin);
            std::fprintf(o, "P6\n%u %u\n255\n", e.x1 - e.x0, e.y1 - e.y0);
            for (uint32_t p : fin)
            {
                const uint8_t c[3] = {uint8_t(p), uint8_t(p >> 8), uint8_t(p >> 16)};
                std::fwrite(c, 1, 3, o);
            }
            std::fclose(o);
        }
    std::printf("%zu primitivas en total; por búfer de destino (fbp, ancho en píxeles, psm):\n", e.n);
    for (const auto &d : e.destinos)
        std::printf("  fbp %llu ancho %llu psm %llu: %zu\n", (unsigned long long)(d.first >> 16), (unsigned long long)((d.first >> 8) & 0xFF) * 64,
                    (unsigned long long)(d.first & 0xFF), d.second);
    return 0;
}
