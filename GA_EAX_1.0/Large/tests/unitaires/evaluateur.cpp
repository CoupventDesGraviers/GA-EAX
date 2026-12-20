// TEvaluator : tours ecrits puis relus (avec et sans --hilbert), tours invalides refuses, longueur au-dela de 2^30,
// listes de voisins par la grille sur des instances aplaties ou a villes confondues.
#undef NDEBUG
#include "../../env.h"
#include "../../rand.h"
#include <string>
#include <vector>
#include <limits.h>

static int erreurs = 0;
static void Verifie( bool ok, const std::string& quoi )
{
  if( !ok ) ++erreurs;
  printf( "%s : %s\n", quoi.c_str(), ok ? "OK" : "ERREUR" ); fflush( stdout );
}

static std::string base;

/* forme : 0 carre, 1 presque alignees (hauteur 1e-9), 2 alignees, 3 villes confondues, 4 distances proches de 2^30 */
static TEvaluator* Cree( int N, int forme, const char* type, bool hilbert )
{
  FILE* fp = fopen( base.c_str(), "w" );
  fprintf( fp, "DIMENSION: %d\nEDGE_WEIGHT_TYPE: %s\nNODE_COORD_SECTION\n", N, type );
  for( int i = 0; i < N; ++i ){
    double u = ( Rand() * 32768.0 + Rand() ) / 1073741824.0, v = Rand() / 32768.0;
    if( forme == 0 ){ u *= 1e4; v *= 1e4; }
    else if( forme == 1 ){ u *= 1e6; v *= 1e-9; }
    else if( forme == 2 ){ u *= 1e6; v = 0.0; }
    else if( forme == 3 ){ u = (int)( u * 5 ); v = (int)( v * 4 ); }
    else{ u *= 7e8; v *= 7e8; }
    fprintf( fp, "%d %.17g %.17g\n", i + 1, u, v );
  }
  fclose( fp );
  TEvaluator* ev = new TEvaluator();
  ev->fHilbert = hilbert;
  ev->SetInstance( base.c_str() );
  return ev;
}

static bool Relit( TEvaluator* ev, const std::string& texte, TIndi& t )
{
  FILE* fp = fopen( base.c_str(), "w" ); fputs( texte.c_str(), fp ); fclose( fp );
  fp = fopen( base.c_str(), "r" ); bool ok = ev->ReadFrom( fp, t ); fclose( fp );
  return ok;
}

static std::string Ecrit( TEvaluator* ev, const TIndi& t, bool& ok )
{
  FILE* fp = fopen( base.c_str(), "w" ); ok = ev->WriteTo( fp, t ); fclose( fp );
  std::string s; int c;
  fp = fopen( base.c_str(), "r" ); while( ( c = fgetc( fp ) ) != EOF ) s += (char)c; fclose( fp );
  return s;
}

int main( int, char* argv[] )
{
  InitURandom( 99 );
  base = std::string( argv[ 0 ] ) + ".tmp";
  const char* types[] = { "EUC_2D", "CEIL_2D", "ATT" };

  for( int h = 0; h < 2; ++h ) for( int N = 2; N <= 300; N = N < 6 ? N + 1 : N * 3 ){
    TEvaluator* ev = Cree( N, 0, types[ N % 3 ], h == 1 );
    TKopt* k = new TKopt( ev );
    TIndi t, u; t.Define( N ); u.Define( N );
    bool ok = true, o;
    for( int e = 0; e < 20; ++e ){
      k->MakeRandSol( t ); ev->DoIt( t );
      std::string s = Ecrit( ev, t, o );
      ok = ok && o && Relit( ev, s, u ) && u.fEvaluationValue == t.fEvaluationValue;
      s = Ecrit( ev, u, o );                      /* chaque relecture inverse le sens d'ecriture : deux fois */
      ok = ok && o && Relit( ev, s, u ) && Ecrit( ev, u, o ) == Ecrit( ev, t, o );
    }
    Verifie( ok, "ecriture et relecture, N = " + std::to_string( N ) + ( h ? " (--hilbert)" : "" ) );
    delete k; delete ev;
  }

  { /* tours invalides */
    TEvaluator* ev = Cree( 10, 0, "EUC_2D", false );
    TKopt* k = new TKopt( ev );
    TIndi t, u; t.Define( 10 ); u.Define( 10 );
    k->MakeRandSol( t ); ev->DoIt( t );
    const std::string v = std::to_string( t.fEvaluationValue );
    Verifie( !Relit( ev, "", u ) && !Relit( ev, "10 abc\n", u ) && !Relit( ev, "9 1\n1 2 3 4 5 6 7 8 9\n", u ), "en-tete invalide" );
    Verifie( !Relit( ev, "10 " + v + "\n1 2 3 4 5\n", u ) && !Relit( ev, "10 " + v + "\n1 2 3 4 5 6 7 8 9 9\n", u )
             && !Relit( ev, "10 " + v + "\n1 2 3 4 5 6 7 8 9 11\n", u ) && !Relit( ev, "10 " + v + "\n-9000000 2 3 4 5 6 7 8 9 10\n", u ),
             "villes invalides" );
    Verifie( !Relit( ev, "10 1\n1 2 3 4 5 6 7 8 9 10\n", u ), "longueur fausse" );
    Verifie( !Relit( ev, "10 -1\n1 2 3 4 5 6 7 8 9 9\n", u ), "ville en double, longueur annoncee -1" );
    bool o;
    for( int i = 0; i < 10; ++i ){ int g = i / 5 * 5; t.fLink[ i ][ 0 ] = g + ( i + 4 ) % 5; t.fLink[ i ][ 1 ] = g + ( i + 1 ) % 5; }
    Verifie( Ecrit( ev, t, o ).empty() && !o, "deux sous-tours : rien n'est ecrit" );
    for( int i = 0; i < 10; ++i ){ t.fLink[ i ][ 0 ] = i == 0 ? 9 : i == 1 ? 5 : i - 1; t.fLink[ i ][ 1 ] = ( i + 1 ) % 10; }
    Verifie( Ecrit( ev, t, o ).empty() && !o, "cycle sans retour au depart : rien n'est ecrit" );
    delete k; delete ev;
  }

  { /* 6 villes, tour de plus de 2^30 : le double de la longueur ne tient pas dans un int */
    TEvaluator* ev = Cree( 6, 4, "EUC_2D", false );
    TIndi t; t.Define( 6 );
    std::vector<int> a( 6 ); long long best = 0;
    for( int e = 0; e < 1000; ++e ){
      TRandom::Permutation( a.data(), 6 );
      for( int i = 0; i < 6; ++i ) ++a[ i ];
      const long long d = ev->TourLength( a );
      if( d > INT_MAX || d <= best ) continue;
      best = d;
      for( int i = 0; i < 6; ++i ){ int p = a[ i ] - 1, q = a[ ( i + 1 ) % 6 ] - 1; t.fLink[ p ][ 1 ] = q; t.fLink[ q ][ 0 ] = p; }
    }
    ev->DoIt( t );
    Verifie( best > 1LL << 30 && t.fEvaluationValue == best, "longueur " + std::to_string( best ) );
    delete ev;
  }

  for( int forme = 0; forme < 4; ++forme ) for( int ty = 0; ty < 3; ++ty ){
    const int N = 700;
    TEvaluator* ev = Cree( N, forme, types[ ty ], false );
    std::vector<int> v;
    for( int i = 0; i < N; ++i ) for( int k = 0; k <= ev->fNearNumMax; ++k ){ v.push_back( ev->fNearCity[ i ][ k ] ); v.push_back( ev->fEdgeDisOrder[ i ][ k ] ); }
    ev->BuildNearListNaive();
    bool ok = true; size_t p = 0;
    for( int i = 0; i < N; ++i ) for( int k = 0; k <= ev->fNearNumMax; ++k, p += 2 ) if( v[ p ] != ev->fNearCity[ i ][ k ] || v[ p+1 ] != ev->fEdgeDisOrder[ i ][ k ] ) ok = false;
    Verifie( ok, "voisins, forme " + std::to_string( forme ) + " " + types[ ty ] );
    delete ev;
  }

  remove( base.c_str() );
  printf( "%d erreurs\n", erreurs );
  return erreurs ? 1 : 0;
}
