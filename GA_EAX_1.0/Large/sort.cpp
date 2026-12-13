#ifndef __Sort__
#include "sort.h"
#endif
#include <algorithm>
#include <vector>

TSort* tSort = NULL;

void InitSort( void )
{
  tSort = new TSort();
}

TSort::TSort()
{
}

TSort::~TSort()
{
}


void TSort::Index( double* Arg, int numOfArg, int* indexOrderd, int numOfOrd )
{
  int indexBest = 0;
  double valueBest;
  int *checked;
  checked = new int [ numOfArg ];

  assert( Arg[0] < 99999999999.9 );

  for( int i = 0 ; i < numOfArg ; ++i ) 
    checked[ i ] = 0;
  
  for( int i = 0; i < numOfOrd; ++i )
  {
    valueBest = 99999999999.9;
    for( int j = 0; j < numOfArg; ++j )
    {
      if( ( Arg[j] < valueBest ) && checked[j]==0){
	valueBest = Arg[j];
	indexBest = j;
      }
    }
    indexOrderd[ i ]=indexBest;
    checked[ indexBest ]=1;
  }

  delete [] checked;
}


void TSort::Index_B( double* Arg, int numOfArg, int* indexOrderd, int numOfOrd )
{
  int indexBest = 0; 
  double valueBest;
  int *checked;
  checked = new int [ numOfArg ];

  assert( Arg[0] > -99999999999.9 );

  for( int i = 0 ; i < numOfArg ; ++i ) 
    checked[ i ] = 0;
  
  for( int i = 0; i < numOfOrd; ++i )
  {
    valueBest = -99999999999.9;
    for( int j = 0; j < numOfArg; ++j )
    {
      if( ( Arg[j] > valueBest ) && checked[j]==0){
	valueBest = Arg[j];
	indexBest = j;
      }
    }
    indexOrderd[ i ]=indexBest;
    checked[ indexBest ]=1;
  }

  delete [] checked;
}


void TSort::Index( int* Arg, int numOfArg, int* indexOrderd, int numOfOrd )
{
  int indexBest = 0;
  int valueBest;
  int *checked;
  checked = new int [ numOfArg ];

  assert( Arg[0] < 99999999 );

  for( int i = 0 ; i < numOfArg ; ++i ) 
    checked[ i ] = 0;
  
  for( int i = 0; i < numOfOrd; ++i )
  {
    valueBest = 99999999;
    for( int j = 0; j < numOfArg; ++j )
    {
      if( ( Arg[j] < valueBest ) && checked[j]==0){
	valueBest = Arg[j];
	indexBest = j;
      }
    }
    indexOrderd[ i ]=indexBest;
    checked[ indexBest ]=1;
  }

  delete [] checked;
}


/* Indices tries par valeur decroissante ; a egalite, indice croissant (la selection de Nagata prenait le premier
   maximum strict). Tri stable en O(n log n) au lieu de la selection en O(n * numOfOrd) : meme resultat, tant que
   les valeurs depassent la sentinelle de Nagata (-999999999), ce que l'assertion verifie pour Arg[0]. */
void TSort::Index_B( int* Arg, int numOfArg, int* indexOrderd, int numOfOrd )
{
  assert( Arg[0] > -999999999 );
  std::vector<int> idx( numOfArg );
  for( int i = 0; i < numOfArg; ++i ) idx[ i ] = i;
  std::stable_sort( idx.begin(), idx.end(), [Arg]( int x, int y ){ return Arg[ x ] > Arg[ y ]; } );
  for( int i = 0; i < numOfOrd; ++i ) indexOrderd[ i ] = idx[ i ];
}


/* Tri croissant (selection chez Nagata) : des entiers, donc std::sort donne le meme tableau. */
void TSort::Sort( int* Arg, int numOfArg )
{
  assert( Arg[0] < 99999999 );
  std::sort( Arg, Arg + numOfArg );
}
