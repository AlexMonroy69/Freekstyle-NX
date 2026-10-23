// gs_gpu_compare: reproduce un vsync grabado con FK_GS_RECORD con el rasterizador por CPU y con el
// dibujador por GPU (OpenGL) y compara los búferes resultantes (color de FBP 0 y 64, y la Z).
// Saca una imagen con los dos resultados y la diferencia, y cuánto tarda cada uno.
//
// Compilar (desde work/PS2Recomp, tras build.sh):
//   g++ -std=c++20 -O2 -Ips2xRuntime/include ../../tools/gs_gpu_compare.cpp \
//       build-game/ps2xRuntime/libps2_runtime.a build-game/ps2xIOP/libps2_iop.a \
//       build-game/_deps/raylib-build/raylib/libraylib.a -lpthread -ldl -lGL -lX11 \
//       -Wl,--unresolved-symbols=ignore-all -o gs_gpu_compare
// Uso: gs_gpu_compare grabacion.bin salida.ppm   (necesita una pantalla: DISPLAY o Xvfb)
//   FK_CMP_VRAM=archivo guarda además la VRAM final de la GPU (para comparar dos versiones del dibujador).
#include "runtime/gs/gs_cpu_backend.h"
#include "runtime/gs/gs_gpu_backend.h"
#include "runtime/gs/gs_threaded_backend.h"
#include "runtime/gs/ps2_gs_memory.h"
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

extern "C"
{
    typedef struct GLFWwindow GLFWwindow;
    int glfwInit(void);
    void glfwWindowHint(int hint, int value);
    GLFWwindow *glfwCreateWindow(int width, int height, const char *title, void *monitor, GLFWwindow *share);
    void glfwMakeContextCurrent(GLFWwindow *window);
}

static double nowMs()
{
    return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

int main(int argc, char **argv)
{
    if (argc < 2)
    {
        std::fprintf(stderr, "uso: gs_gpu_compare grabacion.bin [salida.ppm]\n");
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
    const uint8_t *vram0 = file.data() + 8;
    const uint32_t vramSize = magic[1];
    const uint8_t *cmds = vram0 + vramSize;
    const size_t cmdBytes = file.size() - 8 - vramSize;

    // CPU
    std::vector<uint8_t> vramCpu(vram0, vram0 + vramSize);
    double tCpu = 0;
    {
        GSCpuBackend cpu;
        cpu.Initialize(vramCpu.data(), vramSize);
        const double t0 = nowMs();
        GSThreadedBackend::replay(cpu, cmds, cmdBytes);
        std::vector<uint8_t> snap;
        cpu.SnapshotVram(snap);
        tCpu = nowMs() - t0;
    }

    // GPU
    if (!glfwInit())
    {
        std::fprintf(stderr, "glfwInit falló (¿DISPLAY?)\n");
        return 1;
    }
    glfwWindowHint(0x00020004, 0); // invisible
    glfwWindowHint(0x00022002, 3);
    glfwWindowHint(0x00022003, 3);
    glfwWindowHint(0x00022008, 0x00032001);
    glfwWindowHint(0x00022006, 1);
    GLFWwindow *win = glfwCreateWindow(64, 64, "gs", nullptr, nullptr);
    if (!win)
    {
        std::fprintf(stderr, "no se pudo crear el contexto\n");
        return 1;
    }
    glfwMakeContextCurrent(win);
    fkGpuGsUseCurrentContext();
    std::vector<uint8_t> vramGpu(vram0, vram0 + vramSize);
    double tGpu = 0, tGpu2 = 0;
    {
        auto gpu = makeGpuGsBackend();
        gpu->Initialize(vramGpu.data(), vramSize);
        // Primera vez: arranque de GL (compilar shaders) aparte
        gpu->Flush();
        const double t0 = nowMs();
        GSThreadedBackend::replay(*gpu, cmds, cmdBytes);
        std::vector<uint8_t> snap;
        gpu->SnapshotVram(snap);
        tGpu = nowMs() - t0;
        // Segunda pasada sobre la misma VRAM inicial (ya con todo compilado y en caché)
        std::memcpy(vramGpu.data(), vram0, vramSize);
        gpu->Reset();
        const double t1 = nowMs();
        GSThreadedBackend::replay(*gpu, cmds, cmdBytes);
        gpu->SnapshotVram(snap);
        tGpu2 = nowMs() - t1;
    }
    std::printf("tiempo: cpu %.1f ms | gpu %.1f ms (2a vez %.1f ms)\n", tCpu, tGpu, tGpu2);
    // FK_CMP_VRAM=archivo: guarda la VRAM que dejó la GPU (para comparar dos versiones del dibujador)
    if (const char *dump = std::getenv("FK_CMP_VRAM"))
        if (FILE *o = std::fopen(dump, "wb"))
        {
            std::fwrite(vramGpu.data(), 1, vramGpu.size(), o);
            std::fclose(o);
        }

    // Comparar los búferes de color (FBP 0 y 64, 512x256) y la Z (FBP 128)
    const int W = 512, H = 256;
    struct Buf
    {
        const char *name;
        uint32_t fbp, psm;
    } bufs[] = {{"fb0", 0, GS_PSM_CT32}, {"fb64", 64, GS_PSM_CT32}, {"z128", 128, GS_PSM_Z24}};
    std::vector<uint8_t> img(static_cast<size_t>(W) * 3 * H * 3 * 3, 0);
    int row = 0;
    for (const Buf &b : bufs)
    {
        uint64_t diffPx = 0, bigPx = 0, alphaDiff = 0;
        double sumAbs = 0;
        int maxD = 0;
        for (int y = 0; y < H; ++y)
            for (int x = 0; x < W; ++x)
            {
                uint32_t a, g;
                if (b.psm == GS_PSM_Z24)
                {
                    a = GSMem::ReadZ24(vramCpu.data(), b.fbp << 5, 8, x, y);
                    g = GSMem::ReadZ24(vramGpu.data(), b.fbp << 5, 8, x, y);
                }
                else
                {
                    a = GSMem::ReadCT32(vramCpu.data(), b.fbp << 5, 8, x, y);
                    g = GSMem::ReadCT32(vramGpu.data(), b.fbp << 5, 8, x, y);
                }
                int d = 0;
                if (b.psm == GS_PSM_Z24)
                {
                    const int64_t dz = static_cast<int64_t>(a & 0xFFFFFFu) - static_cast<int64_t>(g & 0xFFFFFFu);
                    d = static_cast<int>(std::min<int64_t>(255, std::llabs(dz)));
                }
                else
                {
                    for (int c = 0; c < 3; ++c)
                        d = std::max(d, std::abs(static_cast<int>((a >> (8 * c)) & 0xFF) - static_cast<int>((g >> (8 * c)) & 0xFF)));
                    if ((a >> 24) != (g >> 24))
                        ++alphaDiff;
                }
                if (d)
                    ++diffPx;
                if (d > 8)
                    ++bigPx;
                sumAbs += d;
                maxD = std::max(maxD, d);
                auto put = [&](int col, uint32_t v, bool zmode) {
                    uint8_t *p = &img[((static_cast<size_t>(row) * H + y) * (W * 3) + col * W + x) * 3];
                    if (zmode)
                    {
                        const uint8_t l = static_cast<uint8_t>((v & 0xFFFFFFu) >> 16);
                        p[0] = p[1] = p[2] = l;
                    }
                    else
                    {
                        p[0] = static_cast<uint8_t>(v);
                        p[1] = static_cast<uint8_t>(v >> 8);
                        p[2] = static_cast<uint8_t>(v >> 16);
                    }
                };
                put(0, a, b.psm == GS_PSM_Z24);
                put(1, g, b.psm == GS_PSM_Z24);
                const uint8_t dv = static_cast<uint8_t>(std::min(255, d * 8));
                uint8_t *p = &img[((static_cast<size_t>(row) * H + y) * (W * 3) + 2 * W + x) * 3];
                p[0] = dv;
                p[1] = dv;
                p[2] = dv;
            }
        std::printf("%-5s: RGB distinto %6llu (%.2f%%), >8: %6llu (%.2f%%), dif. media %.3f, máx %d | alfa distinto %llu\n", b.name,
                    static_cast<unsigned long long>(diffPx), 100.0 * diffPx / (W * H), static_cast<unsigned long long>(bigPx),
                    100.0 * bigPx / (W * H), sumAbs / (W * H), maxD, static_cast<unsigned long long>(alphaDiff));
        ++row;
    }
    // Alfa de FBP 0 (máscara de sombras): como imagen aparte en la consola
    {
        uint64_t diff = 0;
        for (int y = 0; y < H; ++y)
            for (int x = 0; x < W; ++x)
            {
                const uint32_t a = GSMem::ReadCT32(vramCpu.data(), 0, 8, x, y) >> 24;
                const uint32_t g = GSMem::ReadCT32(vramGpu.data(), 0, 8, x, y) >> 24;
                diff += a != g;
            }
        std::printf("alfa fb0 distinto en %llu píxeles\n", static_cast<unsigned long long>(diff));
    }
    // FK_CMP_ALPHA=fbp: imagen del alfa de ese búfer (cpu | gpu) en alpha.pgm
    if (const char *e = std::getenv("FK_CMP_ALPHA"))
    {
        const uint32_t fbp = static_cast<uint32_t>(std::atoi(e));
        FILE *o = std::fopen("alpha.pgm", "wb");
        std::fprintf(o, "P5 %d %d 255\n", W * 2, H);
        for (int y = 0; y < H; ++y)
            for (int k = 0; k < 2; ++k)
                for (int x = 0; x < W; ++x)
                {
                    const uint8_t v = static_cast<uint8_t>(GSMem::ReadCT32((k ? vramGpu : vramCpu).data(), fbp << 5, 8, x, y) >> 24);
                    std::fputc(v, o);
                }
        std::fclose(o);
    }
    if (argc > 2)
    {
        FILE *o = std::fopen(argv[2], "wb");
        std::fprintf(o, "P6 %d %d 255\n", W * 3, H * 3);
        std::fwrite(img.data(), 1, img.size(), o);
        std::fclose(o);
    }
    return 0;
}
