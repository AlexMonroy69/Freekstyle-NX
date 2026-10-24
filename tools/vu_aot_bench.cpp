// vu_aot_bench: banco de pruebas del microcódigo traducido (AOT) de VU0/VU1 sin los datos del juego.
//
// Reconstruye las imágenes de código a partir de los bloques del AOT enlazado y ejecuta muchos casos
// aleatorios (siempre los mismos para una semilla): estado de registros, memoria de datos, marcas de
// disponibilidad pendientes al entrar (para recorrer los bloqueos) y presupuesto de ciclos. Por cada
// caso imprime un hash de TODO lo que el AOT puede tocar: registros, memoria de datos, ciclo, marcas
// de disponibilidad, tuberías de Q/P y banderas, XGKICK (metadatos y bytes copiados), copia de VI para
// saltos... Al final, el tiempo total.
//
// Para validar un cambio del generador: compilar dos veces (AOT antiguo y nuevo) y comparar la salida:
// tiene que ser idéntica caso a caso. Con FK_VU_AOT=0 se obtiene la del intérprete (difiere del AOT
// solo en MAC/STATUS donde ningún programa las lee).
//
// Compilar (desde work/PS2Recomp, tras build.sh; AOT = objeto de fk_vu1aot.cpp):
//   g++ -std=c++20 -O2 -msse4.1 -Ips2xRuntime/include ../../tools/vu_aot_bench.cpp AOT.o \
//       build-game/ps2xRuntime/libps2_runtime.a build-game/ps2xIOP/libps2_iop.a \
//       build-game/_deps/raylib-build/raylib/libraylib.a -lpthread -ldl -lGL \
//       -Wl,--unresolved-symbols=ignore-all -o vu_aot_bench
// Uso: vu_aot_bench [casos] [semilla]      CASOS por defecto 20000; HASHES=0 solo el tiempo.
#define private public
#include "runtime/ps2_vu1_aot.h"
#include "runtime/ps2_memory.h"
#undef private
#include "runtime/gs/gs_frontend.h"

#include <cfenv>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <vector>

namespace
{
    struct Rng
    {
        uint64_t s;
        uint32_t next()
        {
            s ^= s << 13;
            s ^= s >> 7;
            s ^= s << 17;
            return static_cast<uint32_t>(s >> 11);
        }
        uint32_t below(uint32_t n) { return n ? next() % n : 0u; }
    };

    // Valores de coma flotante variados: sobre todo normales, a veces ceros, desnormales, ±max, inf, NaN.
    uint32_t floatBits(Rng &r)
    {
        static const bool onlyNormal = std::getenv("NORMALES") != nullptr;
        const uint32_t k = onlyNormal ? 0u : r.below(100);
        const uint32_t sign = (r.next() & 1u) << 31;
        if (k < 80)
            return sign | ((100u + r.below(55)) << 23) | (r.next() & 0x7FFFFFu);
        if (k < 86)
            return sign;
        if (k < 89)
            return sign | (r.next() & 0x7FFFFFu);
        if (k < 92)
            return sign | 0x7F7FFFFFu;
        if (k < 95)
            return sign | 0x7F800000u;
        if (k < 97)
            return sign | 0x7FC00000u | (r.next() & 0x3FFFFFu);
        return 0x3F800000u;
    }

    uint32_t dataWord(Rng &r)
    {
        const uint32_t k = r.below(10);
        if (k < 5)
            return floatBits(r);
        if (k < 8)
            return r.below(64);
        return r.next();
    }

    struct Hash
    {
        uint64_t h = 1469598103934665603ull;
        void add(const void *p, size_t n)
        {
            const uint8_t *b = static_cast<const uint8_t *>(p);
            for (size_t i = 0; i < n; ++i)
                h = (h ^ b[i]) * 1099511628211ull;
        }
        template <typename T> void v(const T &x) { add(&x, sizeof(x)); }
    };

    uint32_t Aot_bits(float f) { uint32_t b; std::memcpy(&b, &f, 4); return b; }

    uint64_t hashVu(const VU1Interpreter &I, const uint8_t *data, uint32_t dataSize)
    {
        Hash h;
        const VU1State &s = I.m_state;
        // HASH=estado: solo lo que también hace el intérprete (sin la cola de banderas, que el AOT no llena
        // en las FMAC cuyas banderas no lee nadie, ni lo que depende de ella)
        static const bool lite = std::getenv("HASH") && std::strcmp(std::getenv("HASH"), "estado") == 0;
        h.v(s.vf); h.v(s.vi); h.v(s.acc); h.v(s.q); h.v(s.p); h.v(s.i); h.v(s.r); h.v(s.pc);
        h.v(s.clip); h.v(s.cycles); h.v(s.ebit); h.v(s.haltAfterDelaySlot); h.v(s.stoppedByD); h.v(s.stoppedByT);
        h.v(s.top); h.v(s.itop); h.v(s.branchPending); h.v(s.branchTarget); h.v(s.branchDelay);
        if (std::getenv("DETALLE"))
        {
            std::printf(" pc=%x cyc=%llu/%llu q=%08x p=%08x i=%08x r=%08x clip=%x vi=", s.pc, (unsigned long long)s.cycles, (unsigned long long)I.m_cycle,
                        Aot_bits(s.q), Aot_bits(s.p), Aot_bits(s.i), s.r, s.clip);
            for (int k = 0; k < 16; ++k) std::printf("%x,", s.vi[k]);
            for (int k = 0; k < 32; ++k) { Hash t; t.v(s.vf[k]); std::printf(" vf%d=%04llx", k, (unsigned long long)(t.h & 0xFFFF)); }
            { Hash t; t.v(s.acc); std::printf(" acc=%04llx", (unsigned long long)(t.h & 0xFFFF)); }
            std::printf(" e=%d b=%d/%x/%u", s.ebit, s.branchPending, s.branchTarget, s.branchDelay);
        }
        if (const char *regs = std::getenv("VERREG")) // VERREG=9,15: bits de esos VF (y de ACC)
        {
            for (const char *q = regs; *q;)
            {
                const int k = std::atoi(q);
                std::printf(" vf%d=[%08x %08x %08x %08x]", k, Aot_bits(s.vf[k & 31][0]), Aot_bits(s.vf[k & 31][1]), Aot_bits(s.vf[k & 31][2]), Aot_bits(s.vf[k & 31][3]));
                while (*q && *q != ',') ++q;
                if (*q == ',') ++q;
            }
            std::printf(" acc=[%08x %08x %08x %08x]", Aot_bits(s.acc[0]), Aot_bits(s.acc[1]), Aot_bits(s.acc[2]), Aot_bits(s.acc[3]));
        }
        static const bool groups = std::getenv("GRUPOS") != nullptr;
        auto mark = [&](const char *name) { if (groups) std::printf(" %s=%04llx", name, static_cast<unsigned long long>(h.h & 0xFFFF)); };
        mark("estado");
        h.add(data, dataSize);
        mark("datos");
        h.v(I.m_cycle);
        mark("ciclo");
        h.v(I.m_vfReady); h.v(I.m_viReady); h.v(I.m_accReady);
        mark("listos");
        h.v(I.m_lastWriteReady); h.v(I.m_efuResourceReady);
        if (!lite)
            h.v(I.m_nextCommitCycle);
        mark("ultima_escritura");
        for (const auto *e : {&I.m_fdiv, &I.m_efu[0], &I.m_efu[1]})
        {
            h.v(e->readyCycle); h.v(e->value); h.v(e->statusDi); h.v(e->valid);
        }
        if (!lite)
        {
            h.v(I.m_flagCount);
            for (uint32_t k = 0; k < I.m_flagCount; ++k)
            {
                const auto &f = I.m_flagPipeline[(I.m_flagHead + k) % VU1Interpreter::kMaxFlagEntries];
                h.v(f.readyCycle); h.v(f.clip); h.v(f.writesClip); h.v(f.valid);
            }
        }
        mark("qp_banderas");
        const auto &x = I.m_xgkick;
        h.v(x.sourceAddress); h.v(x.totalBytes); h.v(x.copiedBytes); h.v(x.currentTagEnd); h.v(x.cycleCredit);
        h.v(x.issueCycle); h.v(x.active); h.v(x.currentTagEop); h.v(I.m_xgkickCycle); h.v(I.m_xgkickPacketEnd);
        h.add(x.packet.data(), std::min<uint32_t>(x.copiedBytes, VU1Interpreter::XgkickPipeline::kBufferSize));
        mark("xgkick");
        h.v(I.m_workingClip); h.v(I.m_viBranchBackupValid);
        if (I.m_viBranchBackupValid)
        {
            h.v(I.m_viBranchBackupReg); h.v(I.m_viBranchBackupValue);
        }
        h.v(I.m_stopRequested); h.v(I.m_pendingHaltD); h.v(I.m_pendingHaltT);
        return h.h;
    }
}

// Marcas alrededor de la ejecución de la VU (para contar instrucciones solo ahí con un plugin de qemu)
extern "C" __attribute__((noinline)) void banco_vu_inicio() { asm volatile(""); }
extern "C" __attribute__((noinline)) void banco_vu_fin() { asm volatile(""); }

#ifdef BANCO_SOLO_VU
// Compilado solo con los fuentes de la VU (p. ej. para ARM bajo qemu): sin el resto del runtime. El GS
// nunca se usa (FK_XGKICK_DROP) y de PS2Memory solo hacen falta los punteros de código (en línea).
uint64_t g_fkProfAotBlocks = 0, g_fkProfInterpPairs = 0;
#endif

int main(int argc, char **argv)
{
    setenv("FK_XGKICK_DROP", "1", 1); // los paquetes no van a ningún GS (solo se mide el VU)
    const uint32_t cases = argc > 1 ? static_cast<uint32_t>(std::strtoul(argv[1], nullptr, 0)) : 20000u;
    const uint64_t seed = argc > 2 ? std::strtoull(argv[2], nullptr, 0) : 1u;
    const bool hashes = !(std::getenv("HASHES") && std::getenv("HASHES")[0] == '0');

#ifdef BANCO_SOLO_VU
    alignas(64) static unsigned char gsRaw[sizeof(GS)] = {};
    alignas(64) static unsigned char memRaw[sizeof(PS2Memory)] = {};
    GS &gs = *reinterpret_cast<GS *>(gsRaw);
    PS2Memory &mem = *reinterpret_cast<PS2Memory *>(memRaw);
    static uint8_t vu0Code[0x1000], vu1Code[0x4000];
    mem.m_vu0Code = vu0Code;
    mem.m_vu1Code = vu1Code;
#else
    static GS gs;
    std::vector<uint8_t> vram(4u << 20);
    gs.init(vram.data(), static_cast<uint32_t>(vram.size()), nullptr);
    static PS2Memory mem;
    mem.initialize();
#endif

    // Imágenes de código y pcs de entrada (inicio de cada bloque), por módulo
    struct Img
    {
        uint8_t unit;
        std::vector<uint8_t> code;
        std::vector<uint32_t> pcs;
    };
    std::vector<Img> imgs;
    for (uint32_t m = 0; m < VU1Aot::moduleCount(); ++m)
    {
        const VU1Aot::Module *mod = VU1Aot::module(m);
        Img img{mod->unit, std::vector<uint8_t>(mod->unit ? 0x4000u : 0x1000u), {}};
        for (uint32_t b = 0; b < mod->count; ++b)
        {
            const VU1Aot::Block &blk = mod->blocks[b];
            std::memcpy(img.code.data() + blk.pc, blk.code, blk.pairs * 8u);
            img.pcs.push_back(blk.pc);
        }
        std::fprintf(stderr, "módulo %s: VU%u, %u bloques\n", mod->name, mod->unit, mod->count);
        imgs.push_back(std::move(img));
    }
    if (imgs.empty())
    {
        std::fprintf(stderr, "no hay AOT enlazado\n");
        return 1;
    }

    // Un intérprete fijo por unidad: crear uno en cada caso rehace la tabla del AOT (y eso no se quiere medir)
    std::unique_ptr<VU1Interpreter> vus[2] = {std::make_unique<VU1Interpreter>(VU1Interpreter::Unit::VU0),
                                              std::make_unique<VU1Interpreter>(VU1Interpreter::Unit::VU1)};
    std::vector<uint8_t> data(0x4000u);
    double ms = 0.0;
    uint64_t total = 1469598103934665603ull, cycles = 0;
    const long onlyCase = std::getenv("CASO") ? std::strtol(std::getenv("CASO"), nullptr, 0) : -1;
    for (uint32_t c = 0; c < cases; ++c)
    {
        if (onlyCase >= 0 && c != static_cast<uint32_t>(onlyCase))
            continue;
        Rng r{seed * 0x9E3779B97F4A7C15ull + c * 0xBF58476D1CE4E5B9ull + 1u};
        for (int k = 0; k < 4; ++k)
            r.next();
        const Img &img = imgs[r.below(static_cast<uint32_t>(imgs.size()))];
        const uint32_t size = static_cast<uint32_t>(img.code.size());
        uint8_t *code = img.unit ? mem.getVU1Code() : mem.getVU0Code();
        std::memcpy(code, img.code.data(), size);

        VU1Interpreter *vu = vus[img.unit ? 1 : 0].get();
        vu->m_cycle = 0;
        vu->reset();
        VU1State &s = vu->m_state;
        for (int i = 1; i < 32; ++i)
            for (int l = 0; l < 4; ++l)
            {
                const uint32_t b = floatBits(r);
                std::memcpy(&s.vf[i][l], &b, 4);
            }
        for (int i = 1; i < 16; ++i)
            s.vi[i] = r.below(8) == 0 ? static_cast<int32_t>(static_cast<int16_t>(r.next())) : static_cast<int32_t>(r.below(size / 16u));
        for (int l = 0; l < 4; ++l)
        {
            const uint32_t b = floatBits(r);
            std::memcpy(&s.acc[l], &b, 4);
        }
        {
            uint32_t b = floatBits(r);
            std::memcpy(&s.q, &b, 4);
            b = floatBits(r);
            std::memcpy(&s.p, &b, 4);
            b = floatBits(r);
            std::memcpy(&s.i, &b, 4);
        }
        s.clip = r.next() & 0xFFFFFFu;
        s.pc = img.pcs[r.below(static_cast<uint32_t>(img.pcs.size()))];
        for (uint32_t i = 0; i < size; i += 4)
        {
            const uint32_t w = dataWord(r);
            std::memcpy(data.data() + i, &w, 4);
        }
        // Escrituras aún pendientes al entrar: obligan a bloquear en los primeros pares
        const uint64_t base = 1000u + r.below(1000);
        vu->m_cycle = base;
        s.cycles = base;
        uint64_t last = 0;
        static const bool noPending = std::getenv("SINPEND") != nullptr;
        const uint32_t pendingOdds = noPending ? (r.below(4), 0u) : r.below(4); // 0: nada pendiente
        auto pend = [&](uint64_t &x) {
            x = (pendingOdds && r.below(8) < pendingOdds) ? base + r.below(14) : base - r.below(50);
            last = std::max(last, x);
        };
        for (auto &reg : vu->m_vfReady)
            for (auto &x : reg)
                pend(x);
        for (auto &x : vu->m_viReady)
            pend(x);
        for (auto &x : vu->m_accReady)
            pend(x);
        vu->m_lastWriteReady = last;
        vu->m_workingClip = s.clip; // como deja resetScheduler()
        static const uint32_t fixedBudget = std::getenv("PRESUPUESTO") ? static_cast<uint32_t>(std::strtoul(std::getenv("PRESUPUESTO"), nullptr, 0)) : 0u;
        uint32_t budget = 1u + r.below(r.below(4) == 0 ? 20000u : 3000u);
        if (fixedBudget)
            budget = fixedBudget;
        const uint32_t top = r.below(1024), itop = r.below(1024);
        if (std::getenv("DETALLE"))
            std::printf("[u%u pc0=%x pres=%u] ", img.unit, s.pc, budget);

        // BLOQUE=pc (UNIDAD=0/1, por defecto 1): solo ese bloque traducido, llamado directamente una vez por
        // caso, para contar lo que cuesta (con qemu y el plugin de instrucciones) y comparar su resultado.
        static const long onlyBlock = std::getenv("BLOQUE") ? std::strtol(std::getenv("BLOQUE"), nullptr, 0) : -1;
        static const uint8_t blockUnit = std::getenv("UNIDAD") ? static_cast<uint8_t>(std::atoi(std::getenv("UNIDAD"))) : 1u;
        if (onlyBlock >= 0)
        {
            static VU1AotBlockFn fn = [&] {
                const char *e = std::getenv("FK_VU_RAPIDO");
                const uint8_t rapido = e && e[0] == '1' ? 1u : 0u;
                for (uint32_t m = 0; m < VU1Aot::moduleCount(); ++m)
                {
                    const VU1Aot::Module *mod = VU1Aot::module(m);
                    if (mod->unit != blockUnit || mod->rapido != rapido)
                        continue;
                    for (uint32_t b = 0; b < mod->count; ++b)
                        if (mod->blocks[b].pc == static_cast<uint32_t>(onlyBlock))
                            return mod->blocks[b].fn;
                }
                std::fprintf(stderr, "no hay bloque %lx\n", onlyBlock);
                std::exit(1);
                return VU1AotBlockFn{};
            }();
            if (img.unit != blockUnit)
                continue;
            s.pc = static_cast<uint32_t>(onlyBlock);
            vu->m_activeVuData = data.data();
            vu->m_activeVuDataSize = size;
            vu->m_activeGs = &gs;
            vu->m_activeMemory = &mem;
            VU1AotCtx ctx{*vu, data.data(), size, gs, &mem, vu->m_cycle + 100000u};
            const int rounding = std::fegetround();
            std::fesetround(FE_TOWARDZERO);
            const auto t0 = std::chrono::steady_clock::now();
            banco_vu_inicio();
            const uint32_t next = fn(ctx);
            banco_vu_fin();
            ms += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
            std::fesetround(rounding);
            s.pc = next;
        }
        else
        {
        const auto t0 = std::chrono::steady_clock::now();
        banco_vu_inicio();
        vu->resume(code, size, data.data(), size, gs, &mem, top, itop, budget);
        banco_vu_fin();
        ms += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
        }
        cycles += vu->m_cycle - base;
        if (hashes)
        {
            const uint64_t h = hashVu(*vu, data.data(), size);
            total = (total ^ h) * 1099511628211ull;
            std::printf("%u %016llx\n", c, static_cast<unsigned long long>(h));
        }
    }
    std::fprintf(stderr, "%u casos, %llu ciclos de VU, %.1f ms (%.2f ns por ciclo)  total=%016llx\n", cases,
                 static_cast<unsigned long long>(cycles), ms, ms * 1e6 / static_cast<double>(cycles ? cycles : 1),
                 static_cast<unsigned long long>(total));
    return 0;
}
