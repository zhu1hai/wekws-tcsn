/*
Copyright (c) 2003-2004, Mark Borgerding
Copyright (c) 2005-2007, Jean-Marc Valin

All rights reserved.

Redistribution and use in source and binary forms, with or without modification, are permitted provided that the following conditions are met:

    * Redistributions of source code must retain the above copyright notice, this list of conditions and the following disclaimer.
    * Redistributions in binary form must reproduce the above copyright notice, this list of conditions and the following disclaimer in the documentation and/or other materials provided with the distribution.
    * Neither the author nor the names of any contributors may be used to endorse or promote products derived from this software without specific prior written permission.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
*/

#include "vqe/inc/config.h"
#include "vqe/inc/_kiss_fft_guts.h"
#include "vqe/inc/arch.h"
//#include "os_support.h"
#include "vqe/inc/kiss_fft.h"
#include "vqe/inc/speech_memory.h"
#include "stdio.h"

/* The guts header contains all the multiplication and addition macros that are defined for
 fixed or floating point complex numbers.  It also delares the kf_ internal functions.
 */

static void kf_bfly2(
        kiss_fft_cpx * Fout,
        const size_t fstride,
        const kiss_fft_cfg st,
        int m,
        int N,
        int mm
        )
{
    kiss_fft_cpx * Fout2;
    kiss_fft_cpx * tw1;
    kiss_fft_cpx t;
    if (!st->inverse) {
       int i,j;
       kiss_fft_cpx * Fout_beg = Fout;
       for (i=0;i<N;i++)
       {
          Fout = Fout_beg + i*mm;
          Fout2 = Fout + m;
          tw1 = st->twiddles;
          for(j=0;j<m;j++)
          {
             /* Almost the same as the code path below, except that we divide the input by two
              (while keeping the best accuracy possible) */
             spx_word32_t tr, ti;

#if defined(FIXED_POINT) && defined(KISSFFT_FAST_IMPL)
             tr = SHR32(__SMUSD(Fout2->sreg,tw1->sreg), 1);
             ti = SHR32(__SMUADX(Fout2->sreg,tw1->sreg), 1);
#else
             tr = SHR32(SUB32(MULT16_16(Fout2->dshort.r , tw1->dshort.r),MULT16_16(Fout2->dshort.i , tw1->dshort.i)), 1);
             ti = SHR32(ADD32(MULT16_16(Fout2->dshort.i , tw1->dshort.r),MULT16_16(Fout2->dshort.r , tw1->dshort.i)), 1);
#endif

			 
             tw1 += fstride;
             Fout2->dshort.r = PSHR32(SUB32(SHL32(EXTEND32(Fout->dshort.r), 14), tr), 15);
             Fout2->dshort.i = PSHR32(SUB32(SHL32(EXTEND32(Fout->dshort.i), 14), ti), 15);
             Fout->dshort.r = PSHR32(ADD32(SHL32(EXTEND32(Fout->dshort.r), 14), tr), 15);
             Fout->dshort.i = PSHR32(ADD32(SHL32(EXTEND32(Fout->dshort.i), 14), ti), 15);
             ++Fout2;
             ++Fout;
          }
       }
    } else {
       int i,j;
       kiss_fft_cpx * Fout_beg = Fout;
       for (i=0;i<N;i++)
       {
          Fout = Fout_beg + i*mm;
          Fout2 = Fout + m;
          tw1 = st->twiddles;
          for(j=0;j<m;j++)
          {
             C_MUL (t,  *Fout2 , *tw1);
             tw1 += fstride;
             C_SUB( *Fout2 ,  *Fout , t );
             C_ADDTO( *Fout ,  t );
             ++Fout2;
             ++Fout;
          }
       }
    }
}

static void kf_bfly4(
        kiss_fft_cpx * Fout,
        const size_t fstride,
        const kiss_fft_cfg st,
        int m,
        int N,
        int mm
        )
{
    kiss_fft_cpx *tw1,*tw2,*tw3;
    kiss_fft_cpx scratch[6];
    const size_t m2=2*m;
    const size_t m3=3*m;
    int i, j;

    if (st->inverse)
    {
       kiss_fft_cpx * Fout_beg = Fout;
       for (i=0;i<N;i++)
       {
          Fout = Fout_beg + i*mm;
          tw3 = tw2 = tw1 = st->twiddles;
          for (j=0;j<m;j++)
          {
             C_MUL(scratch[0],Fout[m] , *tw1 );
             C_MUL(scratch[1],Fout[m2] , *tw2 );
             C_MUL(scratch[2],Fout[m3] , *tw3 );
             
             C_SUB( scratch[5] , *Fout, scratch[1] );
             C_ADDTO(*Fout, scratch[1]);
             C_ADD( scratch[3] , scratch[0] , scratch[2] );
             C_SUB( scratch[4] , scratch[0] , scratch[2] );
             C_SUB( Fout[m2], *Fout, scratch[3] );
             tw1 += fstride;
             tw2 += fstride*2;
             tw3 += fstride*3;
             C_ADDTO( *Fout , scratch[3] );
             
#if defined(FIXED_POINT) && defined(KISSFFT_FAST_IMPL)
             Fout[m].sreg=__QASX(scratch[5].sreg,scratch[4].sreg);
                      Fout[m3].sreg=__QSAX(scratch[5].sreg,scratch[4].sreg);
#else
             Fout[m].dshort.r = scratch[5].dshort.r - scratch[4].dshort.i;
             Fout[m].dshort.i = scratch[5].dshort.i + scratch[4].dshort.r;
             Fout[m3].dshort.r = scratch[5].dshort.r + scratch[4].dshort.i;
             Fout[m3].dshort.i = scratch[5].dshort.i - scratch[4].dshort.r;

/*			 Fout[m].dshort.r = SATURATE32(SUB32(scratch[5].dshort.r , scratch[4].dshort.i),32767);
			 Fout[m].dshort.i = SATURATE32(ADD32(scratch[5].dshort.i , scratch[4].dshort.r), 32767);
			 Fout[m3].dshort.r = SATURATE32(ADD32(scratch[5].dshort.r , scratch[4].dshort.i), 32767);
			 Fout[m3].dshort.i = SATURATE32(SUB32(scratch[5].dshort.i , scratch[4].dshort.r), 32767);
*/
#endif
             ++Fout;
          }
       }
    } else
    {
       kiss_fft_cpx * Fout_beg = Fout;
       for (i=0;i<N;i++)
       {
          Fout = Fout_beg + i*mm;
          tw3 = tw2 = tw1 = st->twiddles;
          for (j=0;j<m;j++)
          {
             C_MUL4(scratch[0],Fout[m] , *tw1 );
             C_MUL4(scratch[1],Fout[m2] , *tw2 );
             C_MUL4(scratch[2],Fout[m3] , *tw3 );
             
             Fout->dshort.r = PSHR16(Fout->dshort.r, 2);
             Fout->dshort.i = PSHR16(Fout->dshort.i, 2);
             C_SUB( scratch[5] , *Fout, scratch[1] );
             C_ADDTO(*Fout, scratch[1]);
             C_ADD( scratch[3] , scratch[0] , scratch[2] );
             C_SUB( scratch[4] , scratch[0] , scratch[2] );
             Fout[m2].dshort.r = PSHR16(Fout[m2].dshort.r, 2);
             Fout[m2].dshort.i = PSHR16(Fout[m2].dshort.i, 2);
             C_SUB( Fout[m2], *Fout, scratch[3] );
             tw1 += fstride;
             tw2 += fstride*2;
             tw3 += fstride*3;
             C_ADDTO( *Fout , scratch[3] );
             
#if defined(FIXED_POINT) && defined(KISSFFT_FAST_IMPL)
             Fout[m].sreg=__QSAX(scratch[5].sreg,scratch[4].sreg);
             Fout[m3].sreg=__QASX(scratch[5].sreg,scratch[4].sreg);
#else
             Fout[m].dshort.r = scratch[5].dshort.r + scratch[4].dshort.i;
             Fout[m].dshort.i = scratch[5].dshort.i - scratch[4].dshort.r;
             Fout[m3].dshort.r = scratch[5].dshort.r - scratch[4].dshort.i;
             Fout[m3].dshort.i = scratch[5].dshort.i + scratch[4].dshort.r;
#endif
 
             ++Fout;
          }
       }
    }
}

static void kf_bfly3(
         kiss_fft_cpx * Fout,
         const size_t fstride,
         const kiss_fft_cfg st,
         size_t m
         )
{
     size_t k=m;
     const size_t m2 = 2*m;
     kiss_fft_cpx *tw1,*tw2;
     kiss_fft_cpx scratch[5];
     kiss_fft_cpx epi3;
     epi3 = st->twiddles[fstride*m];

     tw1=tw2=st->twiddles;

     do{
        if (!st->inverse) {
         C_FIXDIV(*Fout,3); C_FIXDIV(Fout[m],3); C_FIXDIV(Fout[m2],3);
	}

         C_MUL(scratch[1],Fout[m] , *tw1);
         C_MUL(scratch[2],Fout[m2] , *tw2);

         C_ADD(scratch[3],scratch[1],scratch[2]);
         C_SUB(scratch[0],scratch[1],scratch[2]);
         tw1 += fstride;
         tw2 += fstride*2;

         Fout[m].dshort.r = Fout->dshort.r - HALF_OF(scratch[3].dshort.r);
         Fout[m].dshort.i = Fout->dshort.i - HALF_OF(scratch[3].dshort.i);

         C_MULBYSCALAR( scratch[0] , epi3.dshort.i );

         C_ADDTO(*Fout,scratch[3]);

#if defined(FIXED_POINT) && defined(KISSFFT_FAST_IMPL)
         Fout[m2].sreg=__QSAX(Fout[m].sreg,scratch[0].sreg);
         Fout[m].sreg=__QASX(Fout[m].sreg,scratch[0].sreg);
#else
         Fout[m2].dshort.r = Fout[m].dshort.r + scratch[0].dshort.i;
         Fout[m2].dshort.i = Fout[m].dshort.i - scratch[0].dshort.r;
         
         Fout[m].dshort.r -= scratch[0].dshort.i;
         Fout[m].dshort.i += scratch[0].dshort.r;
#endif

         ++Fout;
     }while(--k);
}

static void kf_bfly5(
        kiss_fft_cpx * Fout,
        const size_t fstride,
        const kiss_fft_cfg st,
        int m
        )
{
    kiss_fft_cpx *Fout0,*Fout1,*Fout2,*Fout3,*Fout4;
    int u;
    kiss_fft_cpx scratch[13];
    kiss_fft_cpx * twiddles = st->twiddles;
    kiss_fft_cpx *tw;
    kiss_fft_cpx ya,yb;

#if defined(FIXED_POINT) && defined(KISSFFT_FAST_IMPL)
    kiss_fft_scalar temp;
#endif

    ya = twiddles[fstride*m];
    yb = twiddles[fstride*2*m];

    Fout0=Fout;
    Fout1=Fout0+m;
    Fout2=Fout0+2*m;
    Fout3=Fout0+3*m;
    Fout4=Fout0+4*m;

    tw=st->twiddles;

#if defined(FIXED_POINT) && defined(KISSFFT_FAST_IMPL)
	temp=ya.dshort.i;
	ya.dshort.i=yb.dshort.r;
	yb.dshort.r=temp;
#endif
	
    for ( u=0; u<m; ++u ) {
        if (!st->inverse) {
        C_FIXDIV( *Fout0,5); C_FIXDIV( *Fout1,5); C_FIXDIV( *Fout2,5); C_FIXDIV( *Fout3,5); C_FIXDIV( *Fout4,5);
	}
        scratch[0] = *Fout0;

        C_MUL(scratch[1] ,*Fout1, tw[u*fstride]);
        C_MUL(scratch[2] ,*Fout2, tw[2*u*fstride]);
        C_MUL(scratch[3] ,*Fout3, tw[3*u*fstride]);
        C_MUL(scratch[4] ,*Fout4, tw[4*u*fstride]);

        C_ADD( scratch[7],scratch[1],scratch[4]);
        C_SUB( scratch[10],scratch[1],scratch[4]);
        C_ADD( scratch[8],scratch[2],scratch[3]);
        C_SUB( scratch[9],scratch[2],scratch[3]);

#if defined(FIXED_POINT) && defined(KISSFFT_FAST_IMPL)
         Fout0->sreg=__QADD16(Fout0->sreg,scratch[7].sreg);
         Fout0->sreg=__QADD16(Fout0->sreg,scratch[8].sreg);


	temp=scratch[7].dshort.i;
	scratch[7].dshort.i=scratch[8].dshort.r;
	scratch[8].dshort.r=temp;

	temp=scratch[9].dshort.i;
	scratch[9].dshort.i=scratch[10].dshort.r;
	scratch[10].dshort.r=temp;
	
	scratch[5].dshort.r = scratch[0].dshort.r +(__SMLAD(scratch[7].sreg,ya.sreg,(1<<(FRACBITS-1)))>>FRACBITS);
       scratch[5].dshort.i = scratch[0].dshort.i + (__SMLAD(scratch[8].sreg,ya.sreg,(1<<(FRACBITS-1)))>>FRACBITS);
 
       scratch[6].dshort.r =__SMLADX(scratch[10].sreg,yb.sreg,(1<<(FRACBITS-1)))>>FRACBITS;
       scratch[6].dshort.i =- (__SMLADX(scratch[9].sreg,yb.sreg,(1<<(FRACBITS-1)))>>FRACBITS);
#else
        Fout0->dshort.r += scratch[7].dshort.r + scratch[8].dshort.r;
        Fout0->dshort.i += scratch[7].dshort.i + scratch[8].dshort.i;

        scratch[5].dshort.r = scratch[0].dshort.r + S_MUL(scratch[7].dshort.r,ya.dshort.r) + S_MUL(scratch[8].dshort.r,yb.dshort.r);
        scratch[5].dshort.i = scratch[0].dshort.i + S_MUL(scratch[7].dshort.i,ya.dshort.r) + S_MUL(scratch[8].dshort.i,yb.dshort.r);
 
        scratch[6].dshort.r =  S_MUL(scratch[10].dshort.i,ya.dshort.i) + S_MUL(scratch[9].dshort.r,yb.dshort.i);
        scratch[6].dshort.i = -S_MUL(scratch[10].dshort.r,ya.dshort.i) - S_MUL(scratch[9].dshort.r,yb.dshort.i);
#endif

        C_SUB(*Fout1,scratch[5],scratch[6]);
        C_ADD(*Fout4,scratch[5],scratch[6]);

#if defined(FIXED_POINT) && defined(KISSFFT_FAST_IMPL)
        scratch[11].dshort.r = scratch[0].dshort.r +(__SMLADX(scratch[7].sreg,ya.sreg,(1<<(FRACBITS-1)))>>FRACBITS);;
        scratch[11].dshort.i = scratch[0].dshort.i + (__SMLADX(scratch[8].sreg,ya.sreg,(1<<(FRACBITS-1)))>>FRACBITS);;
        scratch[12].dshort.r = (__SMLSD(scratch[10].sreg,yb.sreg,(1<<(FRACBITS-1)))>>FRACBITS);
        scratch[12].dshort.i = -(__SMLSD(scratch[9].sreg,yb.sreg,(1<<(FRACBITS-1)))>>FRACBITS);
#else
        scratch[11].dshort.r = scratch[0].dshort.r + S_MUL(scratch[7].dshort.r,yb.dshort.r) + S_MUL(scratch[8].dshort.r,ya.dshort.r);
        scratch[11].dshort.i = scratch[0].dshort.i + S_MUL(scratch[7].dshort.i,yb.dshort.r) + S_MUL(scratch[8].dshort.i,ya.dshort.r);
        scratch[12].dshort.r = - S_MUL(scratch[10].dshort.i,yb.dshort.i) + S_MUL(scratch[9].dshort.r,ya.dshort.i);
        scratch[12].dshort.i = S_MUL(scratch[10].dshort.r,yb.dshort.i) - S_MUL(scratch[9].dshort.r,ya.dshort.i);
#endif

        C_ADD(*Fout2,scratch[11],scratch[12]);
        C_SUB(*Fout3,scratch[11],scratch[12]);

        ++Fout0;++Fout1;++Fout2;++Fout3;++Fout4;
    }
}

/* perform the butterfly for one stage of a mixed radix FFT */
static void kf_bfly_generic(
        kiss_fft_cpx * Fout,
        const size_t fstride,
        const kiss_fft_cfg st,
        int m,
        int p
        )
{
    int u,k,q1,q;
    kiss_fft_cpx * twiddles = st->twiddles;
    kiss_fft_cpx t;
    kiss_fft_cpx scratchbuf[17];
    int Norig = st->nfft;

    /*CHECKBUF(scratchbuf,nscratchbuf,p);*/
	if (p > 17) {
		printf("KissFFT: max radix supported is 17\n");
		exit(1);
	}
    
    for ( u=0; u<m; ++u ) {
        k=u;
        for ( q1=0 ; q1<p ; ++q1 ) {
            scratchbuf[q1] = Fout[ k  ];
        if (!st->inverse) {
            C_FIXDIV(scratchbuf[q1],p);
	}
            k += m;
        }

        k=u;
        for ( q1=0 ; q1<p ; ++q1 ) {
            int twidx=0;
            Fout[ k ] = scratchbuf[0];
            for (q=1;q<p;++q ) {
                twidx += fstride * k;
                if (twidx>=Norig) twidx-=Norig;
                C_MUL(t,scratchbuf[q] , twiddles[twidx] );
                C_ADDTO( Fout[ k ] ,t);
            }
            k += m;
        }
    }
}
               
static
void kf_shuffle(
         kiss_fft_cpx * Fout,
         const kiss_fft_cpx * f,
         const size_t fstride,
         int in_stride,
         int * factors,
         const kiss_fft_cfg st
            )
{
   const int p=*factors++; /* the radix  */
   const int m=*factors++; /* stage's fft length/p */
   
    /*printf ("fft %d %d %d %d %d %d\n", p*m, m, p, s2, fstride*in_stride, N);*/
   if (m==1)
   {
      int j;
      for (j=0;j<p;j++)
      {
         Fout[j] = *f;
         f += fstride*in_stride;
      }
   } else {
      int j;
      for (j=0;j<p;j++)
      {
         kf_shuffle( Fout , f, fstride*p, in_stride, factors,st);
         f += fstride*in_stride;
         Fout += m;
      }
   }
}

static
void kf_work(
        kiss_fft_cpx * Fout,
        const kiss_fft_cpx * f,
        const size_t fstride,
        int in_stride,
        int * factors,
        const kiss_fft_cfg st,
        int N,
        int s2,
        int m2
        )
{
   int i;
    kiss_fft_cpx * Fout_beg=Fout;
    const int p=*factors++; /* the radix  */
    const int m=*factors++; /* stage's fft length/p */
#if 0
    /*printf ("fft %d %d %d %d %d %d\n", p*m, m, p, s2, fstride*in_stride, N);*/
    if (m==1)
    {
    /*   int j;
       for (j=0;j<p;j++)
       {
          Fout[j] = *f;
          f += fstride*in_stride;
       }*/
    } else {
       int j;
       for (j=0;j<p;j++)
       {
          kf_work( Fout , f, fstride*p, in_stride, factors,st, N*p, fstride*in_stride, m);
          f += fstride*in_stride;
          Fout += m;
       }
    }

    Fout=Fout_beg;

    switch (p) {
        case 2: kf_bfly2(Fout,fstride,st,m); break;
        case 3: kf_bfly3(Fout,fstride,st,m); break; 
        case 4: kf_bfly4(Fout,fstride,st,m); break;
        case 5: kf_bfly5(Fout,fstride,st,m); break; 
        default: kf_bfly_generic(Fout,fstride,st,m,p); break;
    }
#else
    /*printf ("fft %d %d %d %d %d %d %d\n", p*m, m, p, s2, fstride*in_stride, N, m2);*/
    if (m==1) 
    {
       /*for (i=0;i<N;i++)
       {
          int j;
          Fout = Fout_beg+i*m2;
          const kiss_fft_cpx * f2 = f+i*s2;
          for (j=0;j<p;j++)
          {
             *Fout++ = *f2;
             f2 += fstride*in_stride;
          }
       }*/
    }else{
       kf_work( Fout , f, fstride*p, in_stride, factors,st, N*p, fstride*in_stride, m);
    }

    
       
       
       switch (p) {
          case 2: kf_bfly2(Fout,fstride,st,m, N, m2); break;
          case 3: for (i=0;i<N;i++){Fout=Fout_beg+i*m2; kf_bfly3(Fout,fstride,st,m);} break; 
          case 4: kf_bfly4(Fout,fstride,st,m, N, m2); break;
          case 5: for (i=0;i<N;i++){Fout=Fout_beg+i*m2; kf_bfly5(Fout,fstride,st,m);} break; 
          default: for (i=0;i<N;i++){Fout=Fout_beg+i*m2; kf_bfly_generic(Fout,fstride,st,m,p);} break;
    }    
#endif
}

/*  facbuf is populated by p1,m1,p2,m2, ...
    where 
    p[i] * m[i] = m[i-1]
    m0 = n                  */
static 
void kf_factor(int n,int * facbuf)
{
    int p = 4;

    /*factor out powers of 4, powers of 2, then any remaining primes */
    do {
        while (n % p) {
            switch (p) {
                case 4: p = 2; break;
                case 2: p = 3; break;
                default: p += 2; break;
            }
            if (p > 32000 || p * p > n)
                p = n;          /* no more factors, skip to end */
        }
        n /= p;
        *facbuf++ = p;
        *facbuf++ = n;
    } while (n > 1);
}
/*
 *
 * User-callable function to allocate all necessary storage space for the fft.
 *
 * The return value is a contiguous block of memory, allocated with malloc.  As such,
 * It can be freed with free(), rather than a kiss_fft-specific function.
 * */
kiss_fft_cfg FLASH_TEXT_LOC kiss_fft_alloc(int nfft,int inverse_fft,void * mem,size_t * lenmem )
{
    kiss_fft_cfg st = NULL;
    size_t memneeded = sizeof(struct kiss_fft_state)
        + sizeof(kiss_fft_cpx) * (nfft - 1); /* twiddle factors*/

    if ( lenmem == NULL ) {
        st = (kiss_fft_cfg)speech_calloc(1, memneeded);
    } else {
        if (mem != NULL && *lenmem >= memneeded)
            st = (kiss_fft_cfg)mem;
        *lenmem = memneeded;
    }
    if (st) {
        int i;
        st->nfft = nfft;
        st->inverse = inverse_fft;
        for (i = 0;i < nfft;++i) {
           const double pi = 3.14159265358979323846264338327;
           double phase = ( -2 * pi /nfft ) * i;
           if (st->inverse)
              phase *= -1;
           kf_cexp(st->twiddles + i, phase );
        }
        kf_factor(nfft,st->factors);
    }
    return st;
}

    
void kiss_fft_stride(kiss_fft_cfg st,const kiss_fft_cpx *fin,kiss_fft_cpx *fout,int in_stride)
{
    if (fin == fout) {
       printf("In-place FFT not supported\n");
	   exit(1);
       /*CHECKBUF(tmpbuf,ntmpbuf,st->nfft);
       kf_work(tmpbuf,fin,1,in_stride, st->factors,st);
       SPEEX_MOVE(fout,tmpbuf,st->nfft);*/
    } else {
       kf_shuffle( fout, fin, 1,in_stride, st->factors,st);
       kf_work( fout, fin, 1,in_stride, st->factors,st, 1, in_stride, 1);
    }
}

void kiss_fft(kiss_fft_cfg cfg,const kiss_fft_cpx *fin,kiss_fft_cpx *fout)
{
    kiss_fft_stride(cfg,fin,fout,1);
}

