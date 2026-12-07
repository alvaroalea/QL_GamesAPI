#include "qprof.h"
extern long ql3d_hw_sysvars(void);
extern long ql_trap1(long d0, long d1, long d2, long d3);
int main(void)
{
    long sv;
    PROF_MARK(10); PROF_MARK(*(volatile unsigned char *)(ql3d_hw_sysvars() + 0x34));      /* modo 4 */
    ql_trap1(0x10L, 8L, -1L, 0L);                                                       /* MT.DMODE: modo 8 */
    sv = ql3d_hw_sysvars();
    PROF_MARK(11); PROF_MARK(*(volatile unsigned char *)(sv + 0x34));                       /* debe valer 8 */
    PROF_MARK(255);
    for (;;) { }
    return 0;
}
