#ifndef __RAND__
#define __RAND__

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>

#if defined(_WIN32)
extern unsigned short* seed48( unsigned short seed16v[3] );   /* rand.cpp : absents de MinGW */
extern double drand48( void );
#endif

/* Rand() : le rand() de la bibliotheque C de Windows (msvcrt/UCRT : x <- 214013 x + 2531011, bits 16 a 30),
   meme suite pour une meme graine (srand), mais en ligne : l'appel a la DLL coute ~35 ns, contre ~2 ns.
   C'est le rand() que voit le code de Nagata compile sous MinGW (la reference des tests de trajectoire). */
extern unsigned int gRandState;
static inline int Rand() { gRandState = gRandState * 214013u + 2531011u; return (int)( ( gRandState >> 16 ) & 0x7fff ); }

/* RandMod( n ) : entier dans [0, n). Par defaut Rand() % n, comme Nagata : avec 15 bits, pour n > 32768 seules les
   valeurs < 32768 sortent (villes de depart de la marche des cycles AB, tours aleatoires du 2-opt, etc. : un tiers
   des villes de pla33810, la moitie de mona-lisa100K jamais tirees en premier). --rand30 (gRand30) : deux tirages
   (30 bits) quand n > 32768. Pour n <= 32768, meme tirage dans les deux cas. */
extern bool gRand30;
static inline int RandMod( int n )
{
  if( gRand30 && n > 32768 ) return (int)( ( ( (unsigned int)Rand() << 15 ) | (unsigned int)Rand() ) % (unsigned int)n );
  return Rand() % n;
}

extern void InitURandom( int );    
extern void InitURandom( void );   

class TRandom {
 public:
  TRandom();
  ~TRandom();
  int Integer( int minNumber, int maxNumber ); 
  double Double( double minNumber, double maxNumber );
  void Permutation( int *array, int numOfelement, int numOfSample );
  double NormalDistribution( double mu, double sigma );
  void Shuffle( int *array, int numOfElement );
};

extern TRandom* tRand;


#endif


