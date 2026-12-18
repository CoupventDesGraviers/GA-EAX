// Rand() en ligne doit redonner exactement la suite de rand() de la bibliotheque C (MinGW : msvcrt/UCRT).
#include "../../rand.h"
#include <stdio.h>
#include <stdlib.h>
int main()
{
#if !defined(_WIN32)
  printf( "non teste : compare avec rand() de Windows\n" );
  return 0;
#else
  int graines[] = { 1, 1111, 12345, 2147483647 };
  long long n = 0;
  for( int g : graines ){
    InitURandom( g ); srand( g );
    for( int i = 0; i < 10000000; ++i, ++n )
      if( Rand() != rand() ){ printf( "ECHEC graine %d tirage %d\n", g, i ); return 1; }
  }
  printf( "%lld tirages identiques\nOK\n", n );
  return 0;
#endif
}
