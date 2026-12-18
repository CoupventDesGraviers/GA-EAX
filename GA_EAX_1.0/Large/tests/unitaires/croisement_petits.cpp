// Croisements aleatoires sur de petites instances, en Single et en Block2, avec gardes memoire.
// Apres chaque croisement : l'enfant est un tour unique, sa longueur, ses rangs fOrder et les frequences des
// aretes sont exacts, et le second parent est inchange. Un bloc de new[] ecrit au-dela de sa fin est signale.
// Le cas "zigzag" donne deux parents sans arete commune dont les cycles AB peuvent etre tous de longueur 4 : c'est
// le pire cas pour la taille de fABcycleL (cem + 4 cases par cycle).
// Construction : voir tests/unitaires/lancer.sh
#include <vector>
#include <algorithm>
#include <new>
#include <string.h>
#define private public   /* acces aux membres internes de TCross, pour le test seulement */
#include "../../env.h"
#undef private

/* gardes : taille en tete, 64 octets connus a la fin, verifies a la liberation */
static int gDebordements = 0;
static void* Alloue( size_t n )
{
  unsigned char* p = (unsigned char*)malloc( n + 80 );
  if( p == NULL ) throw std::bad_alloc();
  *(size_t*)p = n;
  memset( p + 16, 0x5A, n < 4096 ? n : 4096 );
  memset( p + 16 + n, 0xC3, 64 );
  return p + 16;
}
static void Libere( void* q )
{
  if( q == NULL ) return;
  unsigned char* p = (unsigned char*)q - 16;
  size_t n = *(size_t*)p;
  for( int i = 0; i < 64; ++i ) if( p[ 16 + n + i ] != 0xC3 ){ ++gDebordements; break; }
  free( p );
}
void* operator new( size_t n ){ return Alloue( n ); }
void* operator new[]( size_t n ){ return Alloue( n ); }
void* operator new( size_t n, const std::nothrow_t& ) noexcept { return Alloue( n ); }       /* std::stable_sort */
void* operator new[]( size_t n, const std::nothrow_t& ) noexcept { return Alloue( n ); }
void operator delete( void* p, const std::nothrow_t& ) noexcept { Libere( p ); }
void operator delete[]( void* p, const std::nothrow_t& ) noexcept { Libere( p ); }
void operator delete( void* p ) noexcept { Libere( p ); }
void operator delete[]( void* p ) noexcept { Libere( p ); }
void operator delete( void* p, size_t ) noexcept { Libere( p ); }
void operator delete[]( void* p, size_t ) noexcept { Libere( p ); }

static void Poser( TEvaluator* ev, TIndi& t, const std::vector<int>& v )
{
  int n = (int)v.size();
  for( int i = 0; i < n; ++i ){
    t.fLink[ v[ i ] ][ 0 ] = v[ ( i + n - 1 ) % n ];
    t.fLink[ v[ i ] ][ 1 ] = v[ ( i + 1 ) % n ];
  }
  ev->DoIt( t );
  ev->TranceLinkOrder( t );
}

static void Frequences( TEvaluator* ev, TIndi* pop, int np, TLignes& f )
{
  for( int i = 0; i < ev->Ncity; ++i ) for( int k = 0; k <= ev->fNearNumMax; ++k ) f[ i ][ k ] = 0;
  for( int s = 0; s < np; ++s ) for( int i = 0; i < ev->Ncity; ++i ) for( int j = 0; j < 2; ++j )
    if( pop[ s ].fOrder[ i ][ j ] != -1 ) ++f[ i ][ pop[ s ].fOrder[ i ][ j ] ];
}

static const char* Controle( TEvaluator* ev, TIndi& t )
{
  int n = ev->Ncity, pre = -1, c = 0, vus = 0;
  do{
    int s = ( t.fLink[ c ][ 0 ] != pre ) ? t.fLink[ c ][ 0 ] : t.fLink[ c ][ 1 ];
    pre = c; c = s;
  } while( ++vus <= n && c != 0 );
  if( vus != n ) return "pas un tour unique";
  for( int i = 0; i < n; ++i ) for( int j = 0; j < 2; ++j )
    if( t.fOrder[ i ][ j ] != ev->GetOrd( i, t.fLink[ i ][ j ] ) ) return "fOrder faux";
  int val = t.fEvaluationValue;
  ev->DoIt( t );
  if( t.fEvaluationValue != val ) return "longueur fausse";
  return NULL;
}

int main( int argc, char* argv[] )
{
  InitURandom( 4321 );
  InitSort();
  char base[ 4096 ];
  snprintf( base, sizeof( base ), "%s.tsp", argv[ 0 ] );
  const int tailles[] = { 5, 6, 8, 12, 20, 50, 101, 102, 160 }, NP = 8;
  int erreurs = 0;
  for( int it = 0; it < (int)( sizeof( tailles ) / sizeof( int ) ); ++it )
  for( int cote = 1; cote <= 2; ++cote )      /* 1 : petit carre, villes confondues et distances egales ; 2 : grand */
  {
    const int N = tailles[ it ], L = cote == 1 ? 6 : 10000;
    FILE* fp = fopen( base, "w" );
    fprintf( fp, "NAME : petit\nDIMENSION : %d\nEDGE_WEIGHT_TYPE : EUC_2D\nNODE_COORD_SECTION\n", N );
    for( int i = 0; i < N; ++i ) fprintf( fp, "%d %d %d\n", i + 1, Rand() % L, Rand() % L );
    fclose( fp );
    TEvaluator* ev = new TEvaluator();
    ev->SetInstance( base );
    if( N == 160 ) ev->BuildG7( cote == 1 ? 0 : 5 );
    TCross* cross = new TCross( N );
    cross->eval = ev;
    cross->fNumOfPop = NP;
    TLignes freq, ref;
    freq.Alloc( N, ev->fNearNumMax + 1 ); ref.Alloc( N, ev->fNearNumMax + 1 );
    int nCrois = 0, nAmel = 0, maxPos = 0;
    const int essais = N <= 20 ? 60 : 12;
    for( int e = 0; e < essais; ++e ){
      TIndi* pop = new TIndi [ NP ];
      std::vector<int> v( N );
      for( int s = 0; s < NP; ++s ){
        pop[ s ].Define( N );
        if( e % 3 == 0 && s % 2 == 1 && N % 2 == 0 ){   /* zigzag du tour precedent : N/2 echanges 2-opt disjoints */
          std::vector<int> w( v );
          for( int d = 0; N - 1 - d > d + 1; ++d ) std::reverse( w.begin() + d + 1, w.begin() + ( N - d ) );
          v = w;
        }
        else if( e % 3 == 1 && s > 0 ){                 /* parent voisin : quelques renversements */
          for( int r = 0; r < 3; ++r ){
            int a = Rand() % N, b = Rand() % N; if( a > b ) std::swap( a, b );
            std::reverse( v.begin() + a, v.begin() + b + 1 );
          }
        }
        else tRand->Permutation( v.data(), N );
        Poser( ev, pop[ s ], v );
      }
      Frequences( ev, pop, NP, freq );
      for( int g = 0; g < 12; ++g ) for( int s = 0; s < NP; ++s ){
        int flagC[ 10 ] = { ( e % 5 == 4 ) ? 1 : 4, g < 5 ? 1 : 2 };
        TIndi& A = pop[ s ]; TIndi& B = pop[ ( s + 1 + g % ( NP - 1 ) ) % NP ];
        TIndi avantB; avantB.Define( N ); avantB = B;
        int avant = A.fEvaluationValue;
        cross->SetParents( A, B, flagC, 30 );
        maxPos = std::max( maxPos, cross->fSPosi_ABL );
        cross->DoIt( A, B, 30, flagC, freq );
        ++nCrois;
        const char* m = Controle( ev, A );
        if( m == NULL ) cross->CheckValid( A );
        if( m == NULL && A.fEvaluationValue > avant ) m = "enfant plus long que le parent";
        if( m == NULL && ( memcmp( avantB.fLink, B.fLink, sizeof( int ) * 2 * N ) ||
                           avantB.fEvaluationValue != B.fEvaluationValue ) ) m = "second parent modifie";
        if( A.fEvaluationValue < avant ) ++nAmel;
        if( m == NULL ){
          Frequences( ev, pop, NP, ref );
          for( int i = 0; i < N && m == NULL; ++i ) for( int k = 0; k <= ev->fNearNumMax; ++k )
            if( freq[ i ][ k ] != ref[ i ][ k ] ){ m = "frequences fausses"; break; }
        }
        if( m != NULL ){
          if( ++erreurs <= 10 ) printf( "N=%d essai %d generation %d couple %d : %s\n", N, e, g, s, m );
          Frequences( ev, pop, NP, freq );
        }
      }
      delete [] pop;
    }
    freq.Free(); ref.Free();
    int d0 = gDebordements;
    delete cross;
    printf( "N=%-3d L=%-5d : %d croisements, %d ameliores, fABcycleL rempli jusqu'a %.2f N, %d blocs debordes\n",
            N, L, nCrois, nAmel, (double)maxPos / N, gDebordements - d0 );
    delete ev;
    fflush( stdout );
  }
  remove( base );
  printf( "%d erreurs, %d debordements\n", erreurs, gDebordements );
  return ( erreurs || gDebordements ) ? 1 : 0;
}
