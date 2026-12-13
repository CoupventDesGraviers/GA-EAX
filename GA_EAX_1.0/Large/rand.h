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


