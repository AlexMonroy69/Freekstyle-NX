// vu_aotdiff: reproduce una diferencia AOT/intérprete guardada por FK_VU_AOT_CHECK=/carpeta
// (archivos aotdiff_N_vuU_PC.bin: estado, memoria de datos y de código antes de la llamada).
// Se ejecuta dos veces, con y sin AOT, y se comparan las salidas:
//   vu_aotdiff aotdiff_1_vu0_00c8.bin ; FK_VU_AOT=0 vu_aotdiff aotdiff_1_vu0_00c8.bin
// Se compila igual que vu1_replay.cpp.
#include "runtime/ps2_vu1.h"
#include "runtime/gs/gs_frontend.h"
#include "runtime/ps2_memory.h"
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <vector>
static std::vector<uint8_t> rd(const char *p){FILE*f=fopen(p,"rb");std::vector<uint8_t> v;if(!f)return v;fseek(f,0,SEEK_END);v.resize(ftell(f));fseek(f,0,SEEK_SET);if(fread(v.data(),1,v.size(),f)){}fclose(f);return v;}
int main(int argc,char**argv){
  auto d=rd(argv[1]); uint32_t h[8]; memcpy(h,d.data(),32);
  VU1State st; memcpy(&st,d.data()+32,sizeof(st));
  size_t o=32+sizeof(st);
  static GS gs; std::vector<uint8_t> vram(4u<<20); gs.init(vram.data(),vram.size(),nullptr);
  static PS2Memory mem; mem.initialize();
  uint8_t *code = h[0]? mem.getVU1Code(): mem.getVU0Code();
  uint8_t *data = h[0]? mem.getVU1Data(): mem.getVU0Data();
  memcpy(code, d.data()+o+h[5], h[4]);
  { int pass = getenv("FK_VU_AOT") ? 1 : 0;
    memcpy(data, d.data()+o, h[5]);
    VU1Interpreter vu(h[0]?VU1Interpreter::Unit::VU1:VU1Interpreter::Unit::VU0);
    vu.reset(); vu.state()=st;
    vu.execute(code,h[4],data,h[5],gs,&mem,h[1],h[2],h[3],h[6]);
    const VU1State &f=vu.state();
    printf("%s: pc=%x mac=%x clip=%x status=%x cyc=%llu q=%g\n", pass?"interp":"aot   ", f.pc, f.mac, f.clip, f.status, (unsigned long long)f.cycles, f.q);
  }
}
