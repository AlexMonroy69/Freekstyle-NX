#!/usr/bin/env python3
# Genera fk_gl.h / fk_gl.cpp (cargador mínimo de OpenGL) con las funciones gl* y constantes GL_*
# que usan los fuentes dados, sacando prototipos y valores de /usr/include/GL/glcorearb.h
# (paquete mesa-common-dev). Uso, desde ps2xRuntime/src/lib/gs:
#   python3 ../../../../../../tools/gen_fkgl.py gs_gpu_backend.cpp gs_gpu_shaders.inc .
import re, sys
srcs = sys.argv[1:-1]; outdir = sys.argv[-1]
arb = open('/usr/include/GL/glcorearb.h').read()
code = ''.join(open(s).read() for s in srcs)
funcs = sorted(set(re.findall(r'\b(gl[A-Z]\w*)\b', code)))
funcs = [f for f in funcs if not f.startswith('glfw')]
consts = sorted(set(re.findall(r'\b(GL_[A-Z0-9_]+)\b', code)))
optional = {'glBufferStorage', 'glClipControl', 'glCopyImageSubData', 'glTextureBarrier', 'glTextureBarrierNV'}
protos = {}
for m in re.finditer(r'GLAPI\s+(.+?)\s*APIENTRY\s+(gl\w+)\s*\((.*?)\);', arb, re.S):
    protos[m.group(2)] = (m.group(1).strip(), ' '.join(m.group(3).split()))
defs = {}
for m in re.finditer(r'#define\s+(GL_[A-Z0-9_]+)\s+(0x[0-9A-Fa-f]+|\d+)', arb):
    defs.setdefault(m.group(1), m.group(2))
funcs = [f for f in funcs if f in protos]
missing = [c for c in consts if c not in defs]
if missing:
    sys.exit('faltan: ' + ' '.join(missing))
h = []
h.append('#pragma once\n// Cargador mínimo de OpenGL (3.3 core + lo opcional que se usa). Generado por gen_fkgl.py.\n')
h.append('#include <cstddef>\n#include <cstdint>\n')
h.append('''typedef unsigned int GLenum;
typedef unsigned char GLboolean;
typedef unsigned int GLbitfield;
typedef void GLvoid;
typedef int8_t GLbyte;
typedef uint8_t GLubyte;
typedef int16_t GLshort;
typedef uint16_t GLushort;
typedef int GLint;
typedef unsigned int GLuint;
typedef int GLsizei;
typedef float GLfloat;
typedef double GLdouble;
typedef char GLchar;
typedef ptrdiff_t GLintptr;
typedef ptrdiff_t GLsizeiptr;
typedef int64_t GLint64;
typedef uint64_t GLuint64;
typedef struct __GLsync *GLsync;
#if defined(_WIN32)
#define FKGL_APIENTRY __stdcall
#else
#define FKGL_APIENTRY
#endif
''')
for c in consts:
    h.append('#ifndef %s\n#define %s %s\n#endif' % (c, c, defs[c]))
h.append('\nextern "C++" {')
for f in funcs:
    ret, args = protos[f]
    h.append('typedef %s(FKGL_APIENTRY *PFN_fk_%s)(%s);' % (ret + ' ', f, args))
    h.append('extern PFN_fk_%s fk_%s;' % (f, f))
    h.append('#define %s fk_%s' % (f, f))
h.append('// Carga todo; devuelve false si falta algo obligatorio (%s son opcionales: quedan a nullptr).' % ', '.join(sorted(optional)))
h.append('bool fkGlLoad(void *(*getProc)(const char *name));')
h.append('}')
open(outdir + '/fk_gl.h', 'w').write('\n'.join(h) + '\n')
c = ['// Generado por gen_fkgl.py.\n#include "fk_gl.h"\n#include <cstdio>\n']
for f in funcs:
    c.append('PFN_fk_%s fk_%s = nullptr;' % (f, f))
c.append('\nbool fkGlLoad(void *(*getProc)(const char *name))\n{\n    bool ok = true;')
for f in funcs:
    c.append('    fk_%s = reinterpret_cast<PFN_fk_%s>(getProc("%s"));' % (f, f, f))
    if f not in optional:
        c.append('    if (!fk_%s) { std::fprintf(stderr, "[fk-gpu] falta %s\\n"); ok = false; }' % (f, f))
c.append('    return ok;\n}')
open(outdir + '/fk_gl.cpp', 'w').write('\n'.join(c) + '\n')
print(len(funcs), 'funciones', len(consts), 'constantes')
