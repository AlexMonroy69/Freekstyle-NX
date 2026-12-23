// Prueba aislada del IPU: decodifica una imagen .LSC ("ipum") con IDEC y la guarda como PPM.
// g++ -O2 -std=c++20 -Iwork/PS2Recomp/ps2xRuntime/include tools/ipu_lsc_test.cpp work/PS2Recomp/ps2xRuntime/src/lib/ps2_ipu.cpp -o ipu_test
// ./ipu_test SXDATA/FEND/TITLE.LSC title.ppm
#include "runtime/ps2_ipu.h"
#include <cstdio>
#include <cstring>
#include <vector>
#include <fstream>
// Lo que el IPU pide al resto del runtime: aquí, ni el atajo del decodificador ni el perfil
bool fkProfEnabled(){return false;}
bool fkIpuOrden(Ps2Ipu &, uint32_t){return false;}
int main(int argc,char**argv){
  std::ifstream f(argv[1],std::ios::binary); std::vector<uint8_t> d((std::istreambuf_iterator<char>(f)),{});
  int w=d[8]|d[9]<<8, h=d[10]|d[11]<<8; printf("w=%d h=%d\n",w,h);
  // tabla IQ del juego
  const uint8_t iq[64]={8,16,16,19,16,19,22,22,22,22,22,22,26,24,26,27,27,27,26,26,26,26,27,27,27,29,29,29,34,34,34,29,29,29,27,27,29,29,32,32,34,34,37,38,37,35,35,34,35,38,38,40,40,40,48,48,46,46,56,56,58,69,69,83};
  Ps2Ipu ipu; ipu.writeCtrl(0x40000000); ipu.writeCmd(0);
  for(int i=0;i<4;i++) ipu.pushInputQword(iq+16*i);
  uint8_t q16[16]; memset(q16,16,16); for(int i=0;i<4;i++) ipu.pushInputQword(q16);
  ipu.writeCmd(0x50000000); ipu.writeCmd(0x58000000);
  ipu.writeCtrl(0x40000000); ipu.writeCmd(0);
  std::vector<uint8_t> s(d.begin()+16,d.end()); while(s.size()%16) s.push_back(0);
  size_t cur=0;
  ipu.setToIpuSource([&](uint8_t*q){ if(cur>=s.size()) return false; memcpy(q,&s[cur],16); cur+=16; return true; });
  ipu.onToIpuStarted();
  ipu.writeCmd(0x40000000); unsigned v=ipu.readCmd()>>24; ipu.writeCmd(0x40000008);
  printf("flags=%02x\n",v);
  ipu.writeCtrl((v&~4u)<<16);
  ipu.writeCmd(0x10010000u | (((v>>2)&1)<<24));
  printf("busy=%d mbs=%llu out=%zu ctrl=%08x\n",ipu.busy(),(unsigned long long)ipu.macroblocksDecoded(),ipu.outputBytes(),ipu.readCtrl());
  std::vector<uint8_t> o(ipu.outputBytes()); ipu.takeOutput(o.data(),o.size());
  int mbw=w/16, mbh=h/16; std::vector<uint8_t> img(w*h*3);
  size_t nmb=o.size()/1024;
  for(size_t m=0;m<nmb && m<(size_t)(mbw*mbh);m++){int mx=m%mbw,my=m/mbw;for(int y=0;y<16;y++)for(int x=0;x<16;x++){const uint8_t*p=&o[m*1024+(y*16+x)*4];uint8_t*q=&img[((my*16+y)*w+mx*16+x)*3];q[0]=p[0];q[1]=p[1];q[2]=p[2];}}
  FILE*fo=fopen(argv[2],"wb"); fprintf(fo,"P6 %d %d 255\n",w,h); fwrite(img.data(),1,img.size(),fo); fclose(fo);
}
