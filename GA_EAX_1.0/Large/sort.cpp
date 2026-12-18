#ifndef __SORT__
#include "sort.h"
#endif

#include <stddef.h>
#include <algorithm>

TSort* tSort = NULL;

void InitSort( void )
{
  if( tSort == NULL ) tSort = new TSort();
}


/* Indices tries par valeur decroissante ; a egalite, indice croissant (la selection de Nagata prenait le premier
   maximum strict). Tri stable en O(n log n) au lieu de la selection en O(n^2) : meme resultat. */
void TSort::Index_B( const int* Arg, int numOfArg, int* indexOrderd )
{
  for( int i = 0; i < numOfArg; ++i ) indexOrderd[ i ] = i;
  std::stable_sort( indexOrderd, indexOrderd + numOfArg, [Arg]( int x, int y ){ return Arg[ x ] > Arg[ y ]; } );
}


/* Tri croissant (selection chez Nagata) : des entiers, donc std::sort donne le meme tableau. */
void TSort::Sort( int* Arg, int numOfArg )
{
  std::sort( Arg, Arg + numOfArg );
}
