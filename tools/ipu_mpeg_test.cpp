// Prueba aislada del IPU con un stream MPEG-2 real: decodifica la primera imagen I usando sólo
// comandos del IPU (FDEC/VDEC/BDEC), igual que la libmpeg de la PS2, y la compara con una referencia.
//   g++ -O2 -std=c++20 -Iwork/PS2Recomp/ps2xRuntime/include tools/ipu_mpeg_test.cpp \
//       work/PS2Recomp/ps2xRuntime/src/lib/ps2_ipu.cpp -o ipu_mpeg_test
//   ./ipu_mpeg_test video.m2v ref.yuv salida.yuv
#include "runtime/ps2_ipu.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <vector>

static Ps2Ipu ipu;

static uint32_t cmd(uint32_t c)
{
    ipu.writeCmd(c);
    if (ipu.busy())
    {
        std::fprintf(stderr, "IPU ocupado tras cmd %08x\n", c);
        std::exit(1);
    }
    return ipu.readCmd();
}
static uint32_t peek(uint32_t n) { return cmd(0x40000000u) >> (32 - n); }
static void skip(uint32_t n)
{
    while (n > 32)
    {
        cmd(0x40000000u | 32u);
        n -= 32;
    }
    cmd(0x40000000u | n);
}
static uint32_t getbits(uint32_t n)
{
    const uint32_t v = peek(n);
    skip(n);
    return v;
}
static void nextStartCode()
{
    const uint32_t bp = ipu.readBp() & 7u;
    if (bp)
        skip(8 - bp);
    while (peek(24) != 1)
        skip(8);
}

int main(int argc, char **argv)
{
    std::ifstream f(argv[1], std::ios::binary);
    std::vector<uint8_t> data((std::istreambuf_iterator<char>(f)), {});
    while (data.size() % 16)
        data.push_back(0);

    // Matriz intra por defecto (orden zigzag) y no intra plana.
    static const uint8_t iq[64] = {8, 16, 16, 19, 16, 19, 22, 22, 22, 22, 22, 22, 26, 24, 26, 27, 27, 27, 26, 26, 26, 26, 27, 27, 27, 29, 29, 29, 34, 34, 34, 29,
                                   29, 29, 27, 27, 29, 29, 32, 32, 34, 34, 37, 38, 37, 35, 35, 34, 35, 38, 38, 40, 40, 40, 48, 48, 46, 46, 56, 56, 58, 69, 69, 83};
    ipu.writeCtrl(0x40000000u);
    cmd(0);
    for (int i = 0; i < 4; ++i)
        ipu.pushInputQword(iq + 16 * i);
    uint8_t q16[16];
    std::memset(q16, 16, 16);
    for (int i = 0; i < 4; ++i)
        ipu.pushInputQword(q16);
    cmd(0x50000000u);
    cmd(0x58000000u);
    ipu.writeCtrl(0x40000000u);
    cmd(0);

    size_t cur = 0;
    ipu.setToIpuSource([&](uint8_t *q)
                       {
        if (cur >= data.size()) return false;
        std::memcpy(q, &data[cur], 16); cur += 16; return true; });
    ipu.onToIpuStarted();

    int width = 0, height = 0;
    std::vector<uint8_t> Y, U, V;
    int pictures = 0;
    while (pictures < 1)
    {
        nextStartCode();
        const uint32_t code = getbits(32);
        if (code == 0x1B3)
        {
            width = getbits(12);
            height = getbits(12);
            skip(4 + 4 + 18 + 1 + 10 + 1);
            if (getbits(1))
            {
                std::fprintf(stderr, "matriz intra en el stream (no soportado en la prueba)\n");
                return 1;
            }
            if (getbits(1))
                skip(64 * 8);
            Y.assign(width * height, 0);
            U.assign(width * height / 4, 0);
            V.assign(width * height / 4, 0);
            std::printf("secuencia %dx%d\n", width, height);
        }
        else if (code == 0x100)
        {
            skip(10);
            const uint32_t pct = getbits(3);
            std::printf("imagen tipo %u\n", pct);
            if (pct != 1)
                continue;
            // Extensión de codificación: se asume IDP=0, sin QST/IVF/AS (como este stream).
            ipu.writeCtrl((pct << 24));
            ++pictures;
            // slices
            nextStartCode();
            while (true)
            {
                const uint32_t sc = peek(32);
                if (sc == 0x1B5 || sc == 0x1B2)
                {
                    skip(32);
                    nextStartCode();
                    continue;
                }
                if (sc < 0x101 || sc > 0x1AF)
                    break;
                skip(32);
                const int row = static_cast<int>(sc & 0xFF) - 1;
                const uint32_t qsc = getbits(5);
                while (getbits(1)) // extra_bit_slice
                    skip(8);
                int mbx = -1;
                bool first = true;
                uint32_t q = qsc;
                while (true)
                {
                    const uint32_t inc = cmd(0x30000000u) & 0xFFFF; // VDEC MBA
                    mbx += static_cast<int>(inc);
                    const uint32_t mbt = cmd(0x34000000u) & 0xFFFF; // VDEC MB type
                    if (mbt & 0x10)
                        q = getbits(5);
                    const uint32_t bdec = 0x20000000u | (1u << 27) | ((first ? 1u : 0u) << 26) | (q << 16);
                    cmd(bdec);
                    static int dbg = 0;
                    if (dbg++ < 6)
                        std::printf("row %d mb %d inc %u mbt %x q %u ctrl %08x out %zu\n", row, mbx, inc, mbt, q, ipu.readCtrl(), ipu.outputBytes());
                    first = false;
                    std::vector<uint8_t> out(768);
                    if (ipu.takeOutput(out.data(), out.size()) != 768)
                    {
                        std::fprintf(stderr, "salida BDEC incompleta\n");
                        return 1;
                    }
                    const int16_t *s = reinterpret_cast<const int16_t *>(out.data());
                    for (int y = 0; y < 16; ++y)
                        for (int x = 0; x < 16; ++x)
                            Y[(row * 16 + y) * width + mbx * 16 + x] = static_cast<uint8_t>(s[y * 16 + x]);
                    for (int y = 0; y < 8; ++y)
                        for (int x = 0; x < 8; ++x)
                        {
                            U[(row * 8 + y) * (width / 2) + mbx * 8 + x] = static_cast<uint8_t>(s[256 + y * 8 + x]);
                            V[(row * 8 + y) * (width / 2) + mbx * 8 + x] = static_cast<uint8_t>(s[320 + y * 8 + x]);
                        }
                    if (peek(23) == 0)
                        break;
                }
                nextStartCode();
            }
        }
    }

    std::ifstream r(argv[2], std::ios::binary);
    std::vector<uint8_t> ref(width * height * 3 / 2);
    r.read(reinterpret_cast<char *>(ref.data()), ref.size());
    double err = 0;
    int maxd = 0;
    for (int i = 0; i < width * height; ++i)
    {
        const int d = std::abs(int(Y[i]) - int(ref[i]));
        err += d;
        maxd = std::max(maxd, d);
    }
    for (int i = 0; i < width * height / 4; ++i)
    {
        maxd = std::max(maxd, std::abs(int(U[i]) - int(ref[width * height + i])));
        maxd = std::max(maxd, std::abs(int(V[i]) - int(ref[width * height * 5 / 4 + i])));
    }
    std::printf("error medio Y=%.3f  max=%d\n", err / (width * height), maxd);
    std::ofstream o(argv[3], std::ios::binary);
    o.write(reinterpret_cast<const char *>(Y.data()), Y.size());
    o.write(reinterpret_cast<const char *>(U.data()), U.size());
    o.write(reinterpret_cast<const char *>(V.data()), V.size());
    return 0;
}
