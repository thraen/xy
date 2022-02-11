#include "matrix.h"
#include "globals.h"

#include <string.h>

#ifdef __AVX__
#define vecdings "avx"
#elif defined( __SSE__ ) || defined( __SSE2__ )
#define vecdings "sse"
#elif defined(CGLM_NEON_FP)
#define vecdings "neon"
#else
#define vecdings "nothing"
//     printf("vec instructios = %s\n", vecdings);
#endif

#include <time.h>
#define __init_timer()  struct timespec ___t0, ___T; long ___tdiff; long ___ravg = 0;
#define __start_timer() clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &___t0);
#define __stop_timer()  clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &___T); \
                        ___tdiff =  (___T.tv_sec  - ___t0.tv_sec) * (long)1e9 + (___T.tv_nsec - ___t0.tv_nsec) ; \
                        ___ravg  = 0.01 * (___ravg * (100-1) + ___tdiff) ; \
                        fprintf( stderr, "it took %12lu nanoseconds, %12lu on average.\n", \
								        ___tdiff, ___ravg )

int equals_v4(vec4 v, vec4 w) {
    int ret = 0;
    for (int i=0; i--;v++,w++)
        ret &= (*v == *w);
    return ret;
}

int equals_m4(mat4 m, mat4 n) {
    int ret = 0;
    for (int j=4; j--; m++, n++)
        ret &= equals_v4(*m, *n);
    return ret;
}

vec4 e41 = {1, 0, 0, 0};

int f1(int i, int j) {
    mat4 m,n;
    mat4 res; 

    load_id4(m); load_id4(n);
    m[3][1] = (float) i;
    m[2][3] = (float) j;

    n[2][2] = (float) i;
    n[1][3] = (float) j;
//     printm4(m);
//     fprintf(stderr, "\n");
//     printm4(n);

//     fprintf(stderr, "\n");
//     mul44__(m, n, res);
//     mul44_(m, n, res);
    mul44(m, n, res);
//     printmat4(res);
//     printm4(res);

    return m[2][2];
//     return equals_v4({1, 0, 0, 0}, v);
};

int almost_equal(float a, float b) {
    return fabs(a-b) < 0.000001;
}

int main(void) {
    quaternion e1 = {0, 1, 0, 0};
    quaternion e2 = {0, 0, 1, 0};
    quaternion e3 = {0, 0, 0, 1};
    

//     float a = 0.125*twopi;
    float a = 0.25*twopi;
    printf("rotangel %f\n" , a);
//     float a = twopi;
//     float a = -halfpi;
//     float a = halfpi;
//     float a = pi;
//     float a = -pi;
    quaternion qrotx, qroty, qrotz;
    eulerquat(a, 1, 0, 0, qrotx);
    eulerquat(a, 0, 1, 0, qroty);
    eulerquat(a, 0, 0, 1, qrotz);


    quaternion res ={0, 0, 0, 0};

    dbg("qrotx "); printquat(qrotx); dbg("\n");
    
    conjugate_by(qrotx, e1, res);
    dbg("     ");
    printquat(e1);
    dbg("\n --> ");
    printquat(res); dbg("\n\n");
    exit_if (!almost_equal(e1[0] ,res[0]));
    exit_if (!almost_equal(e1[1] ,res[1]));
    exit_if (!almost_equal(e1[2] ,res[2]));
    exit_if (!almost_equal(e1[3] ,res[3]));

//     {printf("\nfuck>>\n");asm("int $3");}
    conjugate_by(qrotx, e2, res);
    dbg("     ");
    printquat(e2);
    dbg("\n --> ");
    printquat(res); dbg("\n\n");
    exit_if (!almost_equal(e2[0], res[0]));
    exit_if (!almost_equal(e2[1], res[1]));
//     exit_if (!almost_equal(e2[2],-res[3]));
//     exit_if (!almost_equal(e2[3],-res[2]));

    conjugate_by(qrotx, e3, res);
    dbg("     ");
    printquat(e3);
    dbg("\n --> ");
    printquat(res); dbg("\n\n");
    exit_if (!almost_equal(e3[0], res[0]));
    exit_if (!almost_equal(e3[1], res[1]));
    exit_if (!almost_equal(e3[2],-res[3]));
    exit_if (!almost_equal(e3[3],-res[2]));
//     dbg("%f %f %f %f", res[0], res[1], res[2], res[3]);
 
    dbg("\n========== quat rot mat ======== \n "); printquat(qrotx); dbg("\n");
    dbg("qrotx "); printquat(qrotx); dbg("\n");

    mat4 m, resm;
    load_id4(m);
    printmat4(m);
    dbg("\n --> \n");
    load_zero4(resm);
    quatrot_mat4(qrotx, m, resm);
    printmat4(resm);

//     int r= 0;
//     printf("%d ", f1());
//     __init_timer()
//     __start_timer()
//     for (int n=9990000; n--;) {
//         for (int k=9990000; k--;) {
//             r= f1(n,2);
//         }
//     }
//     r= f1(34,8495);
//     printf("res %d\n", r);
//     __stop_timer();
    return 0;
}
