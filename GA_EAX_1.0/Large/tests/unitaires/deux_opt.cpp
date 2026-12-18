// 2-opt de la population initiale : Sub() (Nagata) et SubRapide() (--2opt-rapide) doivent rendre un tour valide,
// et pour au moins la moitie un optimum local du voisinage (candidats de rang 1 a 49, deux sens).
// Affiche aussi la longueur moyenne.
#define private public
#include "../../env.h"
#undef private
#include <vector>

static bool OptimumLocal( TEvaluator* ev, TIndi& t )
{
  int N = ev->Ncity;
  for( int t1 = 0; t1 < N; ++t1 )
    for( int rev = 0; rev < 2; ++rev ){
      int t2 = t.fLink[ t1 ][ rev == 0 ? 0 : 1 ];
      int d12 = ev->Direct( t1, t2 );
      for( int k = 1; k < 50; ++k ){
        int t4 = ev->fNearCity[ t1 ][ k ];
        int t3 = t.fLink[ t4 ][ rev == 0 ? 0 : 1 ];
        int d1 = d12 - ev->fEdgeDisOrder[ t1 ][ k ];
        if( d1 <= 0 ) break;
        if( d1 + ev->Direct( t3, t4 ) - ev->Direct( t3, t2 ) > 0 ) return false;
      }
    }
  return true;
}

static bool Valide( TEvaluator* ev, TIndi& t )
{
  int N = ev->Ncity;
  std::vector<char> vu( N, 0 );
  int prec = t.fLink[ 0 ][ 0 ], c = 0, d = 0;
  for( int i = 0; i < N; ++i ){
    if( vu[ c ] ) return false;
    vu[ c ] = 1;
    int suiv = t.fLink[ c ][ 0 ] == prec ? t.fLink[ c ][ 1 ] : t.fLink[ c ][ 0 ];
    if( t.fLink[ c ][ 0 ] != prec && t.fLink[ c ][ 1 ] != prec ) return false;
    d += ev->Direct( c, suiv );
    prec = c; c = suiv;
  }
  return c == 0 && d == t.fEvaluationValue;
}

int main( int argc, char* argv[] )
{
  int echec = 0;
  InitURandom( 1 );
  for( int a = 1; a < argc; ++a ){
    TEvaluator* ev = new TEvaluator();
    ev->SetInstance( argv[ a ] );
    if( ev->Ncity < 200 ){ delete ev; continue; }
    TKopt* k = new TKopt( ev->Ncity );
    k->eval = ev;
    k->SetInvNearList();
    TIndi t; t.Define( ev->Ncity );
    for( int mode = 0; mode < 2; ++mode ){
      k->fRapide = ( mode == 1 );
      double somme = 0; int n = 30, bons = 0;
      for( int r = 0; r < n; ++r ){
        k->MakeRandSol( t );
        k->DoIt( t );
        if( !Valide( ev, t ) ){ printf( "%s mode %d : TOUR INVALIDE\n", argv[ a ], mode ); echec = 1; }
        else bons += OptimumLocal( ev, t );
        somme += t.fEvaluationValue;
      }
      printf( "%s %-8s : %d/%d optimums locaux, longueur moyenne %.1f\n", argv[ a ], mode ? "rapide" : "Nagata",
              bons, n, somme / n );
      if( bons < n / 2 ) echec = 1;   /* Sub() de Nagata ne garantit pas l optimum local (retournements) */
    }
    delete k; delete ev;
  }
  printf( echec ? "ECHEC\n" : "OK\n" );
  return echec;
}
