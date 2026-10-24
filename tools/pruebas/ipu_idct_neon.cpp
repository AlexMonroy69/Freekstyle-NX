// Prueba (ARM): IDCT con NEON del IPU frente a la versión escalar, 2 millones de bloques aleatorios.
//   aarch64-linux-gnu-g++ -std=gnu++20 -O2 -ffp-contract=off -static tools/pruebas/ipu_idct_neon.cpp -o /tmp/idct && qemu-aarch64 /tmp/idct
#include <arm_neon.h>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <random>
namespace {
    struct IdctTable
    {
        double c[8][8];
        IdctTable()
        {
            for (int k = 0; k < 8; ++k)
                for (int n = 0; n < 8; ++n)
                {
                    const double ck = (k == 0) ? std::sqrt(0.125) : 0.5;
                    c[k][n] = ck * std::cos((2.0 * n + 1.0) * k * 3.14159265358979323846 / 16.0);
                }
        }
    };
    const IdctTable kIdct;
    inline int clampInt(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }
}
void idctNuevo(int16_t *block)
{
    // Mismas cuentas en doble precisión y en el mismo orden que la versión directa, pero saltando los
    // coeficientes nulos (sumar 0·c no cambia la suma: el resultado es idéntico bit a bit) y con las 8
    // columnas a la vez para que el compilador use SIMD. La mayoría de los bloques tienen pocos coeficientes.
    // (Se compila con -ffp-contract=off: multiplicación y suma van por separado, como en el PC.)
    double tmp[8][8];
    bool rowUsed[8];
    double out[8][8];
#if defined(__aarch64__)
    // En ARM, los 8 acumuladores en 4 registros NEON (antes iban y venían de la pila en cada coeficiente)
    for (int y = 0; y < 8; ++y)
    {
        float64x2_t a0 = vdupq_n_f64(0.0), a1 = a0, a2 = a0, a3 = a0;
        bool any = false;
        for (int u = 0; u < 8; ++u)
        {
            const int16_t b = block[y * 8 + u];
            if (b == 0)
                continue;
            any = true;
            const float64x2_t bd = vdupq_n_f64(static_cast<double>(b));
            const double *c = kIdct.c[u];
            a0 = vaddq_f64(a0, vmulq_f64(vld1q_f64(c + 0), bd));
            a1 = vaddq_f64(a1, vmulq_f64(vld1q_f64(c + 2), bd));
            a2 = vaddq_f64(a2, vmulq_f64(vld1q_f64(c + 4), bd));
            a3 = vaddq_f64(a3, vmulq_f64(vld1q_f64(c + 6), bd));
        }
        rowUsed[y] = any;
        vst1q_f64(tmp[y] + 0, a0);
        vst1q_f64(tmp[y] + 2, a1);
        vst1q_f64(tmp[y] + 4, a2);
        vst1q_f64(tmp[y] + 6, a3);
    }
    for (int y = 0; y < 8; ++y)
    {
        float64x2_t a0 = vdupq_n_f64(0.0), a1 = a0, a2 = a0, a3 = a0;
        for (int v = 0; v < 8; ++v)
        {
            if (!rowUsed[v])
                continue;
            const float64x2_t c = vdupq_n_f64(kIdct.c[v][y]);
            a0 = vaddq_f64(a0, vmulq_f64(c, vld1q_f64(tmp[v] + 0)));
            a1 = vaddq_f64(a1, vmulq_f64(c, vld1q_f64(tmp[v] + 2)));
            a2 = vaddq_f64(a2, vmulq_f64(c, vld1q_f64(tmp[v] + 4)));
            a3 = vaddq_f64(a3, vmulq_f64(c, vld1q_f64(tmp[v] + 6)));
        }
        vst1q_f64(out[y] + 0, a0);
        vst1q_f64(out[y] + 2, a1);
        vst1q_f64(out[y] + 4, a2);
        vst1q_f64(out[y] + 6, a3);
    }
#else
    for (int y = 0; y < 8; ++y)
    {
        double acc[8] = {0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0};
        bool any = false;
        for (int u = 0; u < 8; ++u)
        {
            const int16_t b = block[y * 8 + u];
            if (b == 0)
                continue;
            any = true;
            const double bd = static_cast<double>(b);
            for (int x = 0; x < 8; ++x)
                acc[x] += kIdct.c[u][x] * bd;
        }
        rowUsed[y] = any;
        for (int x = 0; x < 8; ++x)
            tmp[y][x] = acc[x];
    }
    for (int y = 0; y < 8; ++y)
    {
        double acc[8] = {0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0};
        for (int v = 0; v < 8; ++v)
        {
            if (!rowUsed[v])
                continue;
            const double c = kIdct.c[v][y];
            for (int x = 0; x < 8; ++x)
                acc[x] += c * tmp[v][x];
        }
        for (int x = 0; x < 8; ++x)
            out[y][x] = acc[x];
    }
#endif
    for (int y = 0; y < 8; ++y)
        for (int x = 0; x < 8; ++x)
            block[y * 8 + x] = static_cast<int16_t>(clampInt(static_cast<int>(std::floor(out[y][x] + 0.5)), -256, 255));
}

void idctViejo(int16_t *block)
{
    // Mismas cuentas en doble precisión y en el mismo orden que la versión directa, pero saltando los
    // coeficientes nulos (sumar 0·c no cambia la suma: el resultado es idéntico bit a bit) y con las 8
    // columnas a la vez para que el compilador use SIMD. La mayoría de los bloques tienen pocos coeficientes.
    // (Se compila con -ffp-contract=off: multiplicación y suma van por separado, como en el PC.)
    double tmp[8][8];
    bool rowUsed[8];
    double out[8][8];
#if 0
    // En ARM, los 8 acumuladores en 4 registros NEON (antes iban y venían de la pila en cada coeficiente)
    for (int y = 0; y < 8; ++y)
    {
        float64x2_t a0 = vdupq_n_f64(0.0), a1 = a0, a2 = a0, a3 = a0;
        bool any = false;
        for (int u = 0; u < 8; ++u)
        {
            const int16_t b = block[y * 8 + u];
            if (b == 0)
                continue;
            any = true;
            const float64x2_t bd = vdupq_n_f64(static_cast<double>(b));
            const double *c = kIdct.c[u];
            a0 = vaddq_f64(a0, vmulq_f64(vld1q_f64(c + 0), bd));
            a1 = vaddq_f64(a1, vmulq_f64(vld1q_f64(c + 2), bd));
            a2 = vaddq_f64(a2, vmulq_f64(vld1q_f64(c + 4), bd));
            a3 = vaddq_f64(a3, vmulq_f64(vld1q_f64(c + 6), bd));
        }
        rowUsed[y] = any;
        vst1q_f64(tmp[y] + 0, a0);
        vst1q_f64(tmp[y] + 2, a1);
        vst1q_f64(tmp[y] + 4, a2);
        vst1q_f64(tmp[y] + 6, a3);
    }
    for (int y = 0; y < 8; ++y)
    {
        float64x2_t a0 = vdupq_n_f64(0.0), a1 = a0, a2 = a0, a3 = a0;
        for (int v = 0; v < 8; ++v)
        {
            if (!rowUsed[v])
                continue;
            const float64x2_t c = vdupq_n_f64(kIdct.c[v][y]);
            a0 = vaddq_f64(a0, vmulq_f64(c, vld1q_f64(tmp[v] + 0)));
            a1 = vaddq_f64(a1, vmulq_f64(c, vld1q_f64(tmp[v] + 2)));
            a2 = vaddq_f64(a2, vmulq_f64(c, vld1q_f64(tmp[v] + 4)));
            a3 = vaddq_f64(a3, vmulq_f64(c, vld1q_f64(tmp[v] + 6)));
        }
        vst1q_f64(out[y] + 0, a0);
        vst1q_f64(out[y] + 2, a1);
        vst1q_f64(out[y] + 4, a2);
        vst1q_f64(out[y] + 6, a3);
    }
#else
    for (int y = 0; y < 8; ++y)
    {
        double acc[8] = {0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0};
        bool any = false;
        for (int u = 0; u < 8; ++u)
        {
            const int16_t b = block[y * 8 + u];
            if (b == 0)
                continue;
            any = true;
            const double bd = static_cast<double>(b);
            for (int x = 0; x < 8; ++x)
                acc[x] += kIdct.c[u][x] * bd;
        }
        rowUsed[y] = any;
        for (int x = 0; x < 8; ++x)
            tmp[y][x] = acc[x];
    }
    for (int y = 0; y < 8; ++y)
    {
        double acc[8] = {0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0};
        for (int v = 0; v < 8; ++v)
        {
            if (!rowUsed[v])
                continue;
            const double c = kIdct.c[v][y];
            for (int x = 0; x < 8; ++x)
                acc[x] += c * tmp[v][x];
        }
        for (int x = 0; x < 8; ++x)
            out[y][x] = acc[x];
    }
#endif
    for (int y = 0; y < 8; ++y)
        for (int x = 0; x < 8; ++x)
            block[y * 8 + x] = static_cast<int16_t>(clampInt(static_cast<int>(std::floor(out[y][x] + 0.5)), -256, 255));
}


int main()
{
    std::mt19937 rng(3);
    long malos = 0;
    for (int k = 0; k < 2000000; ++k)
    {
        int16_t a[64], b[64];
        const int dens = rng() % 64, amp = (rng() % 3 == 0) ? 2047 : (rng() % 2 ? 255 : 40);
        for (int i = 0; i < 64; ++i)
            a[i] = (int)(rng() % 64) < dens ? (int16_t)((int)(rng() % (2 * amp + 1)) - amp) : 0;
        std::memcpy(b, a, sizeof(a));
        idctNuevo(a);
        idctViejo(b);
        if (std::memcmp(a, b, sizeof(a)) != 0 && malos++ < 5) std::printf("distinto en el bloque %d\n", k);
    }
    std::printf("%ld bloques distintos de 2000000\n", malos);
    return malos != 0;
}
