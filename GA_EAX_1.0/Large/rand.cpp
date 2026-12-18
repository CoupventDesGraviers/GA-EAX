#ifndef __RAND__
#include "rand.h"
#endif

#include <stddef.h>
#include <vector>

TRandom* tRand = NULL;
bool gRand30 = false;
unsigned int gRandState = 1;     /* comme rand() sans srand */

/* drand48 de POSIX (absent de MinGW), ecrit ici pour avoir la meme suite partout :
   X <- (0x5DEECE66D X + 0xB) mod 2^48, rend X / 2^48. */
static unsigned long long gDrand48State = 0x1234ABCD330EULL;

static double Drand48()
{
  gDrand48State = ( 0x5DEECE66DULL * gDrand48State + 0xBULL ) & ( ( 1ULL << 48 ) - 1 );
  return (double)gDrand48State / (double)( 1ULL << 48 );
}


/* Etats de Nagata : srand( seed ), et seed48( { 100, 200, seed } ), qui ne garde que 16 bits de la graine. */
void InitURandom( int seed )
{
  gRandState = (unsigned int)seed;
  gDrand48State = ( (unsigned long long)( seed & 0xFFFF ) << 32 ) | ( 200ULL << 16 ) | 100ULL;
  if( tRand == NULL ) tRand = new TRandom();
}


int TRandom::Integer( int minNumber, int maxNumber )
{
  return minNumber + (int)(Drand48() * (double)(maxNumber - minNumber + 1));
}


/* A chaque tirage r, le r-ieme des elements restants, dans l'ordre croissant (comme Nagata, qui les recomptait). */
void TRandom::Permutation( int *array, int numOfElement )
{
  std::vector<int> reste( numOfElement );
  for( int i = 0; i < numOfElement; ++i ) reste[ i ] = i;
  for( int i = 0; i < numOfElement; ++i ){
    const int r = RandMod( numOfElement - i );
    array[ i ] = reste[ r ];
    reste.erase( reste.begin() + r );
  }
}
