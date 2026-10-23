// gs_replay: reproduce fuera del juego un vsync del GS grabado con FK_GS_RECORD=vsync:archivo
// (VRAM inicial + todas las órdenes de dibujo, CLUT, transferencias...) sobre el rasterizador por
// CPU, mide el tiempo y saca un hash de la VRAM final. Sirve para optimizar el rasterizador
// comprobando que el resultado no cambia ni un bit.
//
// Compilar (desde work/PS2Recomp, tras build.sh):
//   g++ -std=c++20 -O2 -msse4.1 -Ips2xRuntime/include ../../tools/gs_replay.cpp \
//       build-game/ps2xRuntime/libps2_runtime.a build-game/ps2xIOP/libps2_iop.a \
//       build-game/_deps/raylib-build/raylib/libraylib.a -lpthread -ldl -lGL \
//       -Wl,--unresolved-symbols=ignore-all -o gs_replay
// Uso: gs_replay grabacion.bin [repeticiones] [salida.ppm]
//   (salida.ppm: el búfer de FBP 0, 640x256 en 32 bits, para mirarlo)
#include "runtime/gs/gs_cpu_backend.h"
#include "runtime/gs/gs_threaded_backend.h"
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

extern std::atomic<uint64_t> g_fkGsBarriers;
int main(int argc, char **argv)
{
    if (argc < 2)
    {
        std::fprintf(stderr, "uso: gs_replay grabacion.bin [repeticiones] [salida.ppm]\n");
        return 1;
    }
    FILE *f = std::fopen(argv[1], "rb");
    if (!f)
        return 1;
    std::fseek(f, 0, SEEK_END);
    std::vector<uint8_t> file(static_cast<size_t>(std::ftell(f)));
    std::fseek(f, 0, SEEK_SET);
    if (std::fread(file.data(), 1, file.size(), f) != file.size())
        return 1;
    std::fclose(f);
    uint32_t magic[2];
    std::memcpy(magic, file.data(), 8);
    if (magic[0] != 0x53474B46u || file.size() < 8u + magic[1])
    {
        std::fprintf(stderr, "no es una grabación FKGS\n");
        return 1;
    }
    const uint8_t *vram0 = file.data() + 8;
    const uint8_t *cmds = vram0 + magic[1];
    const size_t cmdBytes = file.size() - 8u - magic[1];
    const int reps = argc > 2 ? std::atoi(argv[2]) : 3;

    std::vector<uint8_t> vram(magic[1]);
    std::vector<uint8_t> out;
    double best = 1e30;
    for (int r = 0; r < reps; ++r)
    {
        std::memcpy(vram.data(), vram0, vram.size());
        GSCpuBackend backend;
        backend.Initialize(vram.data(), static_cast<uint32_t>(vram.size()));
        const auto t0 = std::chrono::steady_clock::now();
        GSThreadedBackend::replay(backend, cmds, cmdBytes);
        (void)backend.GetTransferSnapshot(); // espera a los hilos de rasterizado
        const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
        if (ms < best)
            best = ms;
        backend.SnapshotVram(out);
    }
    uint64_t h = 1469598103934665603ull;
    for (uint8_t b : out)
        h = (h ^ b) * 1099511628211ull;
    std::printf("barreras: %llu por repetición\n", (unsigned long long)(g_fkGsBarriers.load() / (reps > 0 ? reps : 1)));
    std::printf("órdenes: %zu bytes  tiempo: %.2f ms (mejor de %d)  vram=%016llx\n", cmdBytes, best, reps, (unsigned long long)h);
    if (argc > 3)
    {
        GSCpuBackend backend;
        backend.Initialize(out.data(), static_cast<uint32_t>(out.size()));
        if (FILE *p = std::fopen(argv[3], "wb"))
        {
            std::fprintf(p, "P6\n512 256\n255\n");
            for (uint32_t y = 0; y < 256; ++y)
                for (uint32_t x = 0; x < 640; ++x)
                {
                    const uint32_t c = backend.ReadVram(0 /*CT32*/, 0, 8, x, y);
                    const uint8_t rgb[3] = {uint8_t(c), uint8_t(c >> 8), uint8_t(c >> 16)};
                    std::fwrite(rgb, 1, 3, p);
                }
            std::fclose(p);
        }
    }
    return 0;
}
