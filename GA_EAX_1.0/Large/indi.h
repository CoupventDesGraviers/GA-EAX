#ifndef __INDI__
#define __INDI__


#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>



class TIndi {
public:
  TIndi();
  ~TIndi();
  void Define( int N );
  TIndi& operator = ( const TIndi& src );
  bool operator == (  const TIndi& indi2 );

  int fN;
  int (*fLink)[ 2 ];    /* fLink[ v ][ 0..1 ] : les deux voisins de v dans le tour (un seul bloc de N x 2) */
  int (*fOrder)[ 2 ];   /* fOrder[ v ][ j ] : rang de fLink[ v ][ j ] dans la liste de voisins de v, -1 si absent */
  int fEvaluationValue;
};


#endif

