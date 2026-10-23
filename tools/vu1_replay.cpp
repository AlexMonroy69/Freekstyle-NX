// vu1_replay: reproduce fuera del juego las llamadas a VU1 volcadas con FK_DUMP_VU1=<vsync> y
// muestra, por llamada, el pc final, un hash del estado (registros + memoria de datos) y el tiempo.
// Con FK_TRACE_XGKICK=0 imprime además un resumen y un hash de cada paquete XGKICK.
// Sirve para validar cambios en el intérprete o en el AOT: el resultado debe ser idéntico.
//
// Compilar (desde work/PS2Recomp, tras build.sh; AOT = objeto del código generado, opcional):
//   g++ -std=c++20 -O2 -msse4.1 -Ips2xRuntime/include ../../tools/vu1_replay.cpp \
//       build-game/ps2xRuntime/CMakeFiles/ps2EntryRunner.dir/fk_vu1aot.cpp.o \
//       build-game/ps2xRuntime/libps2_runtime.a build-game/ps2xIOP/libps2_iop.a \
//       build-game/_deps/raylib-build/raylib/libraylib.a -lpthread -ldl -lGL \
//       -Wl,--unresolved-symbols=ignore-all -o vu1_replay
// Uso (en la carpeta del volcado): FK_XGKICK_DROP=1 vu1_replay vu1_code.bin $(ls vu1_0*.bin vu1_1*.bin | sort)
//   FK_VU_AOT=0 para forzar el intérprete. REPEAT=n repite todo n veces (para medir/perfilar);
//   BENCH=1 no calcula hashes ni imprime nada por llamada.
//   El hash de estado no incluye MAC/STATUS (el AOT solo las calcula donde algún programa las lee);
//   van aparte en la línea "banderas".
#include "runtime/ps2_vu1.h"
#include "runtime/gs/gs_frontend.h"
#include "runtime/ps2_memory.h"
#include <cstdio>
#include <cstring>
#include <vector>
#include <cstdint>
#include <cstddef>
#include <chrono>
#include <cstdlib>
static std::vector<uint8_t> rd(const char *p){FILE*f=fopen(p,"rb");std::vector<uint8_t> v;if(!f)return v;fseek(f,0,SEEK_END);v.resize(ftell(f));fseek(f,0,SEEK_SET);fread(v.data(),1,v.size(),f);fclose(f);return v;}
int main(int argc,char**argv){
  auto t0=std::chrono::steady_clock::now();
  if(argc<3){fprintf(stderr,"uso: vu1replay code.bin dump1 [dump2...]\n");return 1;}
  auto code=rd(argv[1]);
  static GS gs; std::vector<uint8_t> vram(4u<<20); gs.init(vram.data(),vram.size(),nullptr);
  static PS2Memory mem; mem.initialize();
  memcpy(mem.getVU1Code(), code.data(), 16384);
  VU1Interpreter vu(VU1Interpreter::Unit::VU1);
  vu.reset();
  std::vector<uint8_t> data(16384);
  double vuMs=0;
  int reps = getenv("REPEAT") ? atoi(getenv("REPEAT")) : 1;
  // BENCH=1: sin hash ni salida por llamada (solo el tiempo); todos los volcados se cargan antes
  const bool bench = getenv("BENCH") != nullptr;
  std::vector<std::vector<uint8_t>> dumps;
  for(int i=2;i<argc;i++) dumps.push_back(rd(argv[i]));
  for(int rep=0; rep<reps; rep++)
  for(size_t di=0; di<dumps.size(); di++){
    const auto &d=dumps[di]; uint32_t h[16]; memcpy(h,d.data(),64);
    VU1State st; memcpy(&st,d.data()+64,sizeof(st));
    memcpy(data.data(),d.data()+64+h[5],16384);
    vu.state()=st;
    if(!bench) fprintf(stderr,"=== %s pc=%x top=%u\n",argv[di+2],h[0],h[1]);
    auto tv=std::chrono::steady_clock::now();
    if(h[0]!=0xffff) vu.execute(mem.getVU1Code(),16384,data.data(),16384,gs,&mem,h[0],h[1],h[2],1u<<22);
    else vu.resume(mem.getVU1Code(),16384,data.data(),16384,gs,&mem,h[1],h[2],1u<<22);
    vuMs+=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-tv).count();
    if(bench) continue;
    fprintf(stderr,"   fin pc=%x us=%.1f cyc=%llu\n",vu.state().pc,std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-tv).count(),(unsigned long long)vu.state().cycles);
    { VU1State f=vu.state(); fprintf(stderr,"   banderas=%08x %08x\n",f.mac,f.status); f.mac=0; f.status=0; uint64_t h=1469598103934665603ull; const uint8_t*p=(const uint8_t*)&f; for(size_t k=0;k<offsetof(VU1State,cycles);k++) h=(h^p[k])*1099511628211ull;
      for(size_t k=0;k<data.size();k++) h=(h^data[k])*1099511628211ull; fprintf(stderr,"   estado=%016llx\n",(unsigned long long)h); }
  }
  fprintf(stderr,"tiempo vu %.1f ms\n",vuMs);
  fprintf(stderr,"tiempo total %.1f ms\n", std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t0).count());
  return 0;
}
