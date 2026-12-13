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


