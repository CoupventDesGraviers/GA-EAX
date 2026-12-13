// Listes de voisins : la construction par grille (BuildNearListGrid) doit donner exactement les listes de la
// construction d'origine (BuildNearListNaive) : memes villes, meme ordre, memes distances.
// usage : voisins instance.tsp [...]
#include "../../env.h"
#include <vector>

int main( int argc, char* argv[] )
{
  int erreurs = 0;
  for( int a = 1; a < argc; ++a ){
    TEvaluator* ev = new TEvaluator();
    ev->SetInstance( argv[ a ] );
    int N = ev->Ncity, S = ev->fNearNumMax + 1;
    std::vector<int> v1( (size_t)N * S ), d1( (size_t)N * S );
    for( int i = 0; i < N; ++i ) for( int k = 0; k < S; ++k ){ v1[ (size_t)i*S+k ] = ev->fNearCity[ i ][ k ]; d1[ (size_t)i*S+k ] = ev->fEdgeDisOrder[ i ][ k ]; }
    ev->BuildNearListNaive();
    int diff = 0;
    for( int i = 0; i < N; ++i ) for( int k = 0; k < S; ++k )
      if( v1[ (size_t)i*S+k ] != ev->fNearCity[ i ][ k ] || d1[ (size_t)i*S+k ] != ev->fEdgeDisOrder[ i ][ k ] ){
        if( diff < 5 ) printf( "  ville %d rang %d : %d (%d) au lieu de %d (%d)\n", i, k, v1[ (size_t)i*S+k ], d1[ (size_t)i*S+k ],
                               ev->fNearCity[ i ][ k ], ev->fEdgeDisOrder[ i ][ k ] );
        ++diff;
      }
    printf( "%s : %d villes, %s\n", argv[ a ], N, diff ? "LISTES DIFFERENTES" : "listes identiques" );
    if( diff ) ++erreurs;
    delete ev;
  }
  printf( erreurs ? "ECHEC\n" : "OK\n" );
  return erreurs ? 1 : 0;
}
