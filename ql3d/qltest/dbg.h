/* dbg.h - volcado de valores por marcas (qprof.h): D16(v) emite 4 nibbles; DSEP(n) emite un separador 240+n. Decodificar con dbg.py */
#define D16(v) do { unsigned v_ = (unsigned)(v); PROF_MARK((v_ >> 12) & 15); PROF_MARK((v_ >> 8) & 15); PROF_MARK((v_ >> 4) & 15); PROF_MARK(v_ & 15); } while (0)
#define DSEP(n) PROF_MARK(240 + (n))
