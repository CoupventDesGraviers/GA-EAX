// Structure en segments du 2-opt (TKopt) : echanges tires au hasard, compares apres chacun a un renversement fait sur
// un simple tableau, avec CheckDetail et CheckValid ; puis recherche complete (Sub et SubRapide). De 2 a 400 villes.
#undef NDEBUG
#define private public
#include "../../env.h"
#undef private
#include <vector>
#include <algorithm>


/* le tour du TKopt est-il le cycle v, dans un sens ou dans l'autre ? */
static bool MemeCycle( TKopt* k, const std::vector<int>& v )
{
  int N = (int)v.size(); bool av = true, ar = true;
  for( int i = 0; i < N; ++i ){
    int a = v[ i ], b = v[ ( i + 1 ) % N ];
    if( k->GetNext( a ) != b || k->GetPrev( b ) != a ) av = false;
    if( k->GetPrev( a ) != b || k->GetNext( b ) != a ) ar = false;
  }
  return av || ar;
}

static std::vector<int> Suite( TIndi& t, int N )
{
  std::vector<int> v( N ); v[ 0 ] = 0;
  for( int i = 1; i < N; ++i ) v[ i ] = t.fLink[ v[ i-1 ] ][ 1 ];
  return v;
}

static bool Valide( TEvaluator* ev, TIndi& t )
{
  int N = ev->Ncity, d = 0; std::vector<int> v = Suite( t, N ), w( v );
  for( int i = 0; i < N; ++i ){
    d += ev->Direct( v[ i ], v[ ( i + 1 ) % N ] );
    if( t.fLink[ v[ ( i + 1 ) % N ] ][ 0 ] != v[ i ] ) return false;
  }
  std::sort( w.begin(), w.end() );
  for( int i = 0; i < N; ++i ) if( w[ i ] != i ) return false;
  return d == t.fEvaluationValue;
}

int main( int, char* argv[] )
{
  InitURandom( 4321 );
  InitSort();
  char base[ 4096 ];
  snprintf( base, sizeof( base ), "%s.tsp", argv[ 0 ] );
  const int tailles[] = { 2, 3, 4, 5, 6, 7, 8, 9, 10, 12, 15, 16, 17, 25, 30, 45, 49, 50, 51, 99, 101, 102, 160, 400 };
  int erreurs = 0;
  for( int it = 0; it < (int)( sizeof( tailles ) / sizeof( int ) ); ++it )
  for( int cote = 1; cote <= 3; ++cote )      /* 1 : petit carre, villes confondues et distances egales ; 2 : grand ;
                                                3 : petit carre et une ville isolee */
  {
    const int N = tailles[ it ], L = cote == 1 ? 6 : cote == 2 ? 10000 : 8;
    FILE* fp = fopen( base, "w" );
    fprintf( fp, "NAME : petit\nDIMENSION : %d\nEDGE_WEIGHT_TYPE : EUC_2D\nNODE_COORD_SECTION\n", N );
    for( int i = 0; i < N; ++i ) fprintf( fp, "%d %d %d\n", i + 1, Rand() % L + ( cote == 3 && i == 0 ? 1000 : 0 ), Rand() % L );
    fclose( fp );
    TEvaluator* ev = new TEvaluator();
    ev->SetInstance( base );
    if( cote == 3 && N > 101 ) ev->BuildG7( 0 );   /* N = 400 : candidats G7 de rang 50 et plus */
    TKopt* k = new TKopt( N );
    k->eval = ev;
    k->SetInvNearList();
    TIndi t; t.Define( N );
    int nEch = 0, err0 = erreurs;

    for( int i = 0; i < N && ev->fG7; ++i ) for( int q = 0; q < ev->G7Count( i ); ++q ){   /* candidats G7 : idem */
      int c = ev->fNearCity[ i ][ ev->G7Ranks( i )[ q ] ]; bool la = k->fNumOfINL[ c ] >= 500;
      for( int z = 0; z < k->fNumOfINL[ c ] && !la; ++z ) la = k->fInvNearList[ k->fInvStart[ c ] + z ] == i;
      if( !la && ++erreurs - err0 <= 3 ) printf( "N=%d : %d absente de la liste inverse de %d (G7)\n", N, i, c );
    }
    /* listes inverses completes (sauf au-dela de 500) : i est dans celle de chacun de ses voisins */
    for( int i = 0; i < N; ++i ) for( int r = 0; r < std::min( 50, N ); ++r ){
      int c = ev->fNearCity[ i ][ r ]; bool la = k->fNumOfINL[ c ] >= 500 && N >= 500;
      for( int q = 0; q < k->fNumOfINL[ c ] && !la; ++q ) la = k->fInvNearList[ k->fInvStart[ c ] + q ] == i;
      if( !la && ++erreurs - err0 <= 3 ) printf( "N=%d : %d absente de la liste inverse de %d\n", N, i, c );
    }

    for( int e = 0; e < 40 && N >= 4; ++e ){
      k->MakeRandSol( t );
      k->TransIndiToTree( t );
      std::vector<int> v = Suite( t, N );
      for( int m = 0; m < 100; ++m ){
        k->fFlagRev = Rand() % 2;
        int t1 = RandMod( N ), t4 = RandMod( N );
        int t2 = k->fFlagRev == 0 ? k->GetPrev( t1 ) : k->GetNext( t1 );
        int t3 = k->fFlagRev == 0 ? k->GetPrev( t4 ) : k->GetNext( t4 );
        if( t4 == t1 || t4 == t2 || t3 == t1 ) continue;   /* aretes voisines ou confondues : jamais un gain */
        k->fT[ 1 ] = t1; k->fT[ 2 ] = t2; k->fT[ 3 ] = t3; k->fT[ 4 ] = t4;
        k->IncrementImp(); ++nEch;
        /* aretes (t1,t2) et (t3,t4) remplacees par (t1,t4) et (t2,t3) : renverser entre les deux coupures */
        std::vector<int> pos( N ); for( int i = 0; i < N; ++i ) pos[ v[ i ] ] = i;
        int c1 = ( pos[ t1 ] + 1 ) % N == pos[ t2 ] ? pos[ t1 ] : pos[ t2 ];
        int c2 = ( pos[ t3 ] + 1 ) % N == pos[ t4 ] ? pos[ t3 ] : pos[ t4 ];
        if( c1 > c2 ) std::swap( c1, c2 );
        std::reverse( v.begin() + c1 + 1, v.begin() + c2 + 1 );
        if( !MemeCycle( k, v ) ){
          if( ++erreurs - err0 <= 3 ) printf( "N=%d essai %d echange %d : tour faux\n", N, e, m );
          break;
        }
        k->CheckDetail(); k->CheckValid();
      }
    }
    for( int mode = 0; mode < 2; ++mode ) for( int e = 0; e < 20; ++e ){
      k->fRapide = mode == 1;
      k->MakeRandSol( t ); ev->DoIt( t );
      int avant = t.fEvaluationValue;
      k->DoIt( t );
      if( !Valide( ev, t ) || t.fEvaluationValue > avant )
        if( ++erreurs - err0 <= 3 ) printf( "N=%d mode %d essai %d : tour invalide\n", N, mode, e );
    }
    printf( "N=%-3d L=%-5d : %d echanges, %d erreurs\n", N, L, nEch, erreurs - err0 );
    fflush( stdout );
    delete k; delete ev;
  }
  remove( base );
  printf( "%d erreurs\n", erreurs );
  return erreurs ? 1 : 0;
}
