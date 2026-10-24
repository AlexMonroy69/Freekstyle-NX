// Prueba (ARM): conversión de color (CSC) con NEON del IPU frente a la escalar, con y sin umbrales.
//   aarch64-linux-gnu-g++ -std=gnu++20 -O2 -static tools/pruebas/ipu_csc_neon.cpp -o /tmp/csc && qemu-aarch64 /tmp/csc
#include <arm_neon.h>
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <random>
#include <vector>
namespace { inline int clampInt(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); } }
struct Csc {
    uint16_t m_th0 = 0, m_th1 = 0;
    void nuevo(const uint8_t *y, const uint8_t *cb, const uint8_t *cr, bool rgb16, bool dither, std::vector<uint8_t> &out);
    void viejo(const uint8_t *y, const uint8_t *cb, const uint8_t *cr, bool rgb16, bool dither, std::vector<uint8_t> &out);
};
void Csc::nuevo(const uint8_t *y, const uint8_t *cb, const uint8_t *cr, bool rgb16, bool dither,
                           std::vector<uint8_t> &out)
{
    static const int kDither[4][4] = {{-4, 0, -3, 1}, {2, -2, 3, -1}, {-3, 1, -4, 0}, {3, -1, 2, -2}};
    // Mismas cuentas que antes, escribiendo directamente en el búfer (antes byte a byte con push_back)
    const size_t at = out.size();
    out.resize(at + (rgb16 ? 512u : 1024u));
    uint8_t *dst = out.data() + at;
    const bool th = m_th0 != 0 || m_th1 != 0;
#if defined(__aarch64__)
    // RGB32 en ARM: las mismas cuentas enteras con NEON, 4 píxeles por registro (desplazamientos aritméticos
    // como los de C++ con signo). Probado igual que el bucle de abajo con todas las entradas.
    if (!rgb16)
    {
        const int32x4_t k16 = vdupq_n_s32(16), k128 = vdupq_n_s32(128), zero = vdupq_n_s32(0), k255 = vdupq_n_s32(255);
        const int32x4_t th0 = vdupq_n_s32(m_th0), th1 = vdupq_n_s32(m_th1);
        for (int py = 0; py < 16; ++py)
        {
            // Croma de la fila, cada muestra repetida para sus dos píxeles
            const uint8x8_t cb8 = vld1_u8(cb + (py >> 1) * 8), cr8 = vld1_u8(cr + (py >> 1) * 8);
            const uint8x8x2_t cbz = vzip_u8(cb8, cb8), crz = vzip_u8(cr8, cr8);
            const uint8x16_t cb16 = vcombine_u8(cbz.val[0], cbz.val[1]), cr16 = vcombine_u8(crz.val[0], crz.val[1]);
            const uint8x16_t y16 = vld1q_u8(y + py * 16);
            int32x4_t R[4], G[4], B[4], A[4];
            for (int q = 0; q < 4; ++q)
            {
                auto widen = [q](uint8x16_t v) {
                    const uint16x8_t h = q < 2 ? vmovl_u8(vget_low_u8(v)) : vmovl_u8(vget_high_u8(v));
                    return vreinterpretq_s32_u32((q & 1) ? vmovl_u16(vget_high_u16(h)) : vmovl_u16(vget_low_u16(h)));
                };
                const int32x4_t Y = widen(y16), Cb = vsubq_s32(widen(cb16), k128), Cr = vsubq_s32(widen(cr16), k128);
                const int32x4_t lum = vshrq_n_s32(vmulq_n_s32(vmaxq_s32(zero, vsubq_s32(Y, k16)), 0x95), 6);
                const int32x4_t rcr = vshrq_n_s32(vmulq_n_s32(Cr, 0xCC), 6);
                const int32x4_t gcr = vshrq_n_s32(vmulq_n_s32(Cr, -0x68), 6);
                const int32x4_t gcb = vshrq_n_s32(vmulq_n_s32(Cb, -0x32), 6);
                const int32x4_t bcb = vshrq_n_s32(vmulq_n_s32(Cb, 0x102), 6);
                const int32x4_t one = vdupq_n_s32(1);
                int32x4_t r = vminq_s32(vmaxq_s32(vshrq_n_s32(vaddq_s32(vaddq_s32(lum, rcr), one), 1), zero), k255);
                int32x4_t g = vminq_s32(vmaxq_s32(vshrq_n_s32(vaddq_s32(vaddq_s32(vaddq_s32(lum, gcr), gcb), one), 1), zero), k255);
                int32x4_t b = vminq_s32(vmaxq_s32(vshrq_n_s32(vaddq_s32(vaddq_s32(lum, bcb), one), 1), zero), k255);
                int32x4_t a = vdupq_n_s32(0x80);
                if (th)
                {
                    const uint32x4_t below0 = vandq_u32(vandq_u32(vcltq_s32(r, th0), vcltq_s32(g, th0)), vcltq_s32(b, th0));
                    const uint32x4_t below1 = vandq_u32(vandq_u32(vcltq_s32(r, th1), vcltq_s32(g, th1)), vcltq_s32(b, th1));
                    a = vbslq_s32(below1, vdupq_n_s32(0x40), a);
                    a = vbslq_s32(below0, zero, a);
                    r = vbslq_s32(below0, zero, r);
                    g = vbslq_s32(below0, zero, g);
                    b = vbslq_s32(below0, zero, b);
                }
                R[q] = r;
                G[q] = g;
                B[q] = b;
                A[q] = a;
            }
            // 0..255 en cada carril: estrechar a bytes no pierde nada
            auto narrow = [](const int32x4_t *v) {
                const uint16x8_t lo = vcombine_u16(vmovn_u32(vreinterpretq_u32_s32(v[0])), vmovn_u32(vreinterpretq_u32_s32(v[1])));
                const uint16x8_t hi = vcombine_u16(vmovn_u32(vreinterpretq_u32_s32(v[2])), vmovn_u32(vreinterpretq_u32_s32(v[3])));
                return vcombine_u8(vmovn_u16(lo), vmovn_u16(hi));
            };
            uint8x16x4_t px;
            px.val[0] = narrow(R);
            px.val[1] = narrow(G);
            px.val[2] = narrow(B);
            px.val[3] = narrow(A);
            vst4q_u8(dst, px);
            dst += 64;
        }
        return;
    }
#endif
    for (int py = 0; py < 16; ++py)
    {
        for (int px = 0; px < 16; ++px)
        {
            const int Y = y[py * 16 + px];
            const int Cb = cb[(py >> 1) * 8 + (px >> 1)] - 128;
            const int Cr = cr[(py >> 1) * 8 + (px >> 1)] - 128;
            const int lum = (0x95 * std::max(0, Y - 16)) >> 6;
            const int rcr = (0xCC * Cr) >> 6;
            const int gcr = (-0x68 * Cr) >> 6;
            const int gcb = (-0x32 * Cb) >> 6;
            const int bcb = (0x102 * Cb) >> 6;
            int r = clampInt((lum + rcr + 1) >> 1, 0, 255);
            int g = clampInt((lum + gcr + gcb + 1) >> 1, 0, 255);
            int b = clampInt((lum + bcb + 1) >> 1, 0, 255);
            int a = 0x80;
            if (th)
            {
                if (r < m_th0 && g < m_th0 && b < m_th0)
                {
                    r = g = b = 0;
                    a = 0;
                }
                else if (r < m_th1 && g < m_th1 && b < m_th1)
                {
                    a = 0x40;
                }
            }
            if (!rgb16)
            {
                dst[0] = static_cast<uint8_t>(r);
                dst[1] = static_cast<uint8_t>(g);
                dst[2] = static_cast<uint8_t>(b);
                dst[3] = static_cast<uint8_t>(a);
                dst += 4;
            }
            else
            {
                if (dither)
                {
                    const int d = kDither[py & 3][px & 3];
                    r = clampInt(r + d, 0, 255);
                    g = clampInt(g + d, 0, 255);
                    b = clampInt(b + d, 0, 255);
                }
                const uint16_t c = static_cast<uint16_t>((r >> 3) | ((g >> 3) << 5) | ((b >> 3) << 10) | ((a == 0x40) ? 0x8000 : 0));
                dst[0] = static_cast<uint8_t>(c & 0xFF);
                dst[1] = static_cast<uint8_t>(c >> 8);
                dst += 2;
            }
        }
    }
}

void Csc::viejo(const uint8_t *y, const uint8_t *cb, const uint8_t *cr, bool rgb16, bool dither,
                           std::vector<uint8_t> &out)
{
    static const int kDither[4][4] = {{-4, 0, -3, 1}, {2, -2, 3, -1}, {-3, 1, -4, 0}, {3, -1, 2, -2}};
    // Mismas cuentas que antes, escribiendo directamente en el búfer (antes byte a byte con push_back)
    const size_t at = out.size();
    out.resize(at + (rgb16 ? 512u : 1024u));
    uint8_t *dst = out.data() + at;
    const bool th = m_th0 != 0 || m_th1 != 0;
#if 0
    // RGB32 en ARM: las mismas cuentas enteras con NEON, 4 píxeles por registro (desplazamientos aritméticos
    // como los de C++ con signo). Probado igual que el bucle de abajo con todas las entradas.
    if (!rgb16)
    {
        const int32x4_t k16 = vdupq_n_s32(16), k128 = vdupq_n_s32(128), zero = vdupq_n_s32(0), k255 = vdupq_n_s32(255);
        const int32x4_t th0 = vdupq_n_s32(m_th0), th1 = vdupq_n_s32(m_th1);
        for (int py = 0; py < 16; ++py)
        {
            // Croma de la fila, cada muestra repetida para sus dos píxeles
            const uint8x8_t cb8 = vld1_u8(cb + (py >> 1) * 8), cr8 = vld1_u8(cr + (py >> 1) * 8);
            const uint8x8x2_t cbz = vzip_u8(cb8, cb8), crz = vzip_u8(cr8, cr8);
            const uint8x16_t cb16 = vcombine_u8(cbz.val[0], cbz.val[1]), cr16 = vcombine_u8(crz.val[0], crz.val[1]);
            const uint8x16_t y16 = vld1q_u8(y + py * 16);
            int32x4_t R[4], G[4], B[4], A[4];
            for (int q = 0; q < 4; ++q)
            {
                auto widen = [q](uint8x16_t v) {
                    const uint16x8_t h = q < 2 ? vmovl_u8(vget_low_u8(v)) : vmovl_u8(vget_high_u8(v));
                    return vreinterpretq_s32_u32((q & 1) ? vmovl_u16(vget_high_u16(h)) : vmovl_u16(vget_low_u16(h)));
                };
                const int32x4_t Y = widen(y16), Cb = vsubq_s32(widen(cb16), k128), Cr = vsubq_s32(widen(cr16), k128);
                const int32x4_t lum = vshrq_n_s32(vmulq_n_s32(vmaxq_s32(zero, vsubq_s32(Y, k16)), 0x95), 6);
                const int32x4_t rcr = vshrq_n_s32(vmulq_n_s32(Cr, 0xCC), 6);
                const int32x4_t gcr = vshrq_n_s32(vmulq_n_s32(Cr, -0x68), 6);
                const int32x4_t gcb = vshrq_n_s32(vmulq_n_s32(Cb, -0x32), 6);
                const int32x4_t bcb = vshrq_n_s32(vmulq_n_s32(Cb, 0x102), 6);
                const int32x4_t one = vdupq_n_s32(1);
                int32x4_t r = vminq_s32(vmaxq_s32(vshrq_n_s32(vaddq_s32(vaddq_s32(lum, rcr), one), 1), zero), k255);
                int32x4_t g = vminq_s32(vmaxq_s32(vshrq_n_s32(vaddq_s32(vaddq_s32(vaddq_s32(lum, gcr), gcb), one), 1), zero), k255);
                int32x4_t b = vminq_s32(vmaxq_s32(vshrq_n_s32(vaddq_s32(vaddq_s32(lum, bcb), one), 1), zero), k255);
                int32x4_t a = vdupq_n_s32(0x80);
                if (th)
                {
                    const uint32x4_t below0 = vandq_u32(vandq_u32(vcltq_s32(r, th0), vcltq_s32(g, th0)), vcltq_s32(b, th0));
                    const uint32x4_t below1 = vandq_u32(vandq_u32(vcltq_s32(r, th1), vcltq_s32(g, th1)), vcltq_s32(b, th1));
                    a = vbslq_s32(below1, vdupq_n_s32(0x40), a);
                    a = vbslq_s32(below0, zero, a);
                    r = vbslq_s32(below0, zero, r);
                    g = vbslq_s32(below0, zero, g);
                    b = vbslq_s32(below0, zero, b);
                }
                R[q] = r;
                G[q] = g;
                B[q] = b;
                A[q] = a;
            }
            // 0..255 en cada carril: estrechar a bytes no pierde nada
            auto narrow = [](const int32x4_t *v) {
                const uint16x8_t lo = vcombine_u16(vmovn_u32(vreinterpretq_u32_s32(v[0])), vmovn_u32(vreinterpretq_u32_s32(v[1])));
                const uint16x8_t hi = vcombine_u16(vmovn_u32(vreinterpretq_u32_s32(v[2])), vmovn_u32(vreinterpretq_u32_s32(v[3])));
                return vcombine_u8(vmovn_u16(lo), vmovn_u16(hi));
            };
            uint8x16x4_t px;
            px.val[0] = narrow(R);
            px.val[1] = narrow(G);
            px.val[2] = narrow(B);
            px.val[3] = narrow(A);
            vst4q_u8(dst, px);
            dst += 64;
        }
        return;
    }
#endif
    for (int py = 0; py < 16; ++py)
    {
        for (int px = 0; px < 16; ++px)
        {
            const int Y = y[py * 16 + px];
            const int Cb = cb[(py >> 1) * 8 + (px >> 1)] - 128;
            const int Cr = cr[(py >> 1) * 8 + (px >> 1)] - 128;
            const int lum = (0x95 * std::max(0, Y - 16)) >> 6;
            const int rcr = (0xCC * Cr) >> 6;
            const int gcr = (-0x68 * Cr) >> 6;
            const int gcb = (-0x32 * Cb) >> 6;
            const int bcb = (0x102 * Cb) >> 6;
            int r = clampInt((lum + rcr + 1) >> 1, 0, 255);
            int g = clampInt((lum + gcr + gcb + 1) >> 1, 0, 255);
            int b = clampInt((lum + bcb + 1) >> 1, 0, 255);
            int a = 0x80;
            if (th)
            {
                if (r < m_th0 && g < m_th0 && b < m_th0)
                {
                    r = g = b = 0;
                    a = 0;
                }
                else if (r < m_th1 && g < m_th1 && b < m_th1)
                {
                    a = 0x40;
                }
            }
            if (!rgb16)
            {
                dst[0] = static_cast<uint8_t>(r);
                dst[1] = static_cast<uint8_t>(g);
                dst[2] = static_cast<uint8_t>(b);
                dst[3] = static_cast<uint8_t>(a);
                dst += 4;
            }
            else
            {
                if (dither)
                {
                    const int d = kDither[py & 3][px & 3];
                    r = clampInt(r + d, 0, 255);
                    g = clampInt(g + d, 0, 255);
                    b = clampInt(b + d, 0, 255);
                }
                const uint16_t c = static_cast<uint16_t>((r >> 3) | ((g >> 3) << 5) | ((b >> 3) << 10) | ((a == 0x40) ? 0x8000 : 0));
                dst[0] = static_cast<uint8_t>(c & 0xFF);
                dst[1] = static_cast<uint8_t>(c >> 8);
                dst += 2;
            }
        }
    }
}

int main()
{
    std::mt19937 rng(5);
    long malos = 0;
    for (int k = 0; k < 300000; ++k)
    {
        uint8_t y[256], cb[64], cr[64];
        for (auto &v : y) v = rng(); for (auto &v : cb) v = rng(); for (auto &v : cr) v = rng();
        Csc c;
        const int m = rng() % 4;
        if (m == 1) { c.m_th0 = rng() % 300; c.m_th1 = rng() % 300; }
        if (m == 2) { c.m_th0 = 0; c.m_th1 = rng() % 300; }
        if (m == 3) { c.m_th0 = rng() % 300; c.m_th1 = 0; }
        std::vector<uint8_t> a(7, 1), b(7, 1);
        c.nuevo(y, cb, cr, false, rng() & 1, a);
        c.viejo(y, cb, cr, false, rng() & 1, b);
        if (a != b && malos++ < 5) std::printf("distinto en el caso %d\n", k);
    }
    std::printf("%ld casos distintos de 300000\n", malos);
    return malos != 0;
}
