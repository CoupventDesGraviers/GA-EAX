// Croisement de deux parents identiques (aucun cycle AB), en Stage I (Single) et en Stage II (Block2).
// Attendu : pas de plantage, enfant identique au parent, aucune mise a jour des frequences.
// Construction : voir tests/unitaires/lancer.sh
#define private public   /* acces aux membres internes de TCross, pour le test seulement */
#include "../../env.h"
#undef private
#include <vector>

int main( int argc, char* argv[] )
{
  if( argc < 2 ){ fprintf( stderr, "usage : %s instance.tsp\n", argv[0] ); return 2; }
  InitURandom();
  InitSort();
  TEvaluator* ev = new TEvaluator();
  ev->SetInstance( argv[1] );
  int N = ev->Ncity;
  TKopt* kopt = new TKopt( N );
  kopt->eval = ev;
  kopt->SetInvNearList();
  TIndi a, b;
  a.Define( N ); b.Define( N );
  kopt->MakeRandSol( a );
  kopt->DoIt( a );
  ev->TranceLinkOrder( a );
  b = a;

  TCross* cross = new TCross( N );
  cross->eval = ev;
  cross->fNumOfPop = 100;
  int** freq = new int* [ N ];
  for( int i = 0; i < N; ++i ){ freq[ i ] = new int [ ev->fNearNumMax+1 ]; for( int k = 0; k <= ev->fNearNumMax; ++k ) freq[ i ][ k ] = 0; }

  int erreurs = 0;
  for( int type = 1; type <= 2; ++type ){
    int flagC[ 10 ] = { 4, type };
    /* fNumOfElementINAB : valeurs aberrantes, comme un reste d'un appel precedent */
    for( int k = 0; k < cross->fMaxNumOfABcycle; ++k ) cross->fNumOfElementINAB[ k ] = -2000000000;
    int avant = a.fEvaluationValue;
    cross->SetParents( a, b, flagC, 30 );
    cross->DoIt( a, b, 30, 1, flagC, freq );
    bool memes = ( a.fEvaluationValue == avant );
    for( int i = 0; i < N; ++i )
      if( a.fLink[ i ][ 0 ] != b.fLink[ i ][ 0 ] || a.fLink[ i ][ 1 ] != b.fLink[ i ][ 1 ] ) memes = false;
    for( int i = 0; i < N; ++i ) for( int k = 0; k <= ev->fNearNumMax; ++k ) if( freq[ i ][ k ] != 0 ) memes = false;
    printf( "%s : %d cycles AB, enfant %s\n", type == 1 ? "Single" : "Block2", cross->fNumOfABcycle,
            memes ? "identique au parent" : "MODIFIE" );
    if( !memes || cross->fNumOfABcycle != 0 ) ++erreurs;
  }
  for( int i = 0; i < N; ++i ) delete [] freq[ i ];
  delete [] freq;
  delete cross; delete kopt; delete ev;
  printf( erreurs ? "ECHEC\n" : "OK\n" );
  return erreurs ? 1 : 0;
}
