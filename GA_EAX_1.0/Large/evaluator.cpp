#include "evaluator.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <limits.h>
#include <string.h>
#include <cmath>
#include <algorithm>

TEvaluator::TEvaluator()
{
  fHilbert = false;
  fWeightKind = -1;
  x = NULL;
  y = NULL;
  Ncity = 0;
  fNearNumMax = 100;                               // Large
}

TEvaluator::~TEvaluator()
{
  fEdgeDisOrder.Free();
  fNearCity.Free();
  
  delete [] x;
  delete [] y;
}

void TEvaluator::SetInstance( const char* filename )
{
  FILE* fp = fopen( filename, "r" );
  if( fp == NULL ){
    printf( "Cannot open %s\n", filename );
    exit( 1 );
  }

  ////// read instance //////
  /* En-tete lu ligne par ligne : "MOT : valeur", "MOT: valeur" et "MOT:valeur" sont acceptes. */
  char line[ 4096 ];
  char type[ 80 ] = "";
  bool coordSection = false;
  Ncity = 0;
  while( fgets( line, sizeof( line ), fp ) != NULL ){
    char key[ 80 ];
    char *p = line;
    int k = 0;
    while( *p == ' ' || *p == '\t' ) ++p;
    while( ( isalnum( (unsigned char)*p ) || *p == '_' ) && k < 79 ) key[ k++ ] = *p++;
    key[ k ] = '\0';
    while( *p == ' ' || *p == '\t' ) ++p;
    if( *p == ':' ) ++p;

    if( strcmp( key, "NODE_COORD_SECTION" ) == 0 ){
      coordSection = true;
      break;
    }
    if( strcmp( key, "DIMENSION" ) == 0 )
      sscanf( p, "%d", &Ncity );
    else if( strcmp( key, "EDGE_WEIGHT_TYPE" ) == 0 )
      sscanf( p, "%79s", type );
  }
  if( !coordSection || Ncity < 2 ){
    printf( "%s : no NODE_COORD_SECTION, or DIMENSION < 2\n", filename );
    exit( 1 );
  }

  if( strcmp( type, "EUC_2D" ) == 0 ) fWeightKind = EUC_2D;
  else if( strcmp( type, "CEIL_2D" ) == 0 ) fWeightKind = CEIL_2D;
  else if( strcmp( type, "ATT" ) == 0 ) fWeightKind = ATT;
  else{
    printf( "EDGE_WEIGHT_TYPE %s is not supported (EUC_2D, CEIL_2D, ATT)\n", type );
    exit( 1 );
  }

  x = new double [ Ncity ]; 
  y = new double [ Ncity ]; 

  double xmin = HUGE_VAL, xmax = -HUGE_VAL, ymin = HUGE_VAL, ymax = -HUGE_VAL;
  for( int i = 0; i < Ncity; ++i ) 
  {
    int n;
    char wx[ 80 ], wy[ 80 ], *ex, *ey;
    if( fscanf( fp, "%d %79s %79s", &n, wx, wy ) != 3 || n != i+1 ){
      printf( "%s : city %d is missing or out of order\n", filename, i+1 );
      exit( 1 );
    }
    x[ i ] = strtod( wx, &ex );
    y[ i ] = strtod( wy, &ey );
    if( *ex != '\0' || *ey != '\0' || !std::isfinite( x[ i ] ) || !std::isfinite( y[ i ] ) ){
      printf( "%s : city %d has invalid coordinates (%s %s)\n", filename, i+1, wx, wy );
      exit( 1 );
    }
    xmin = std::min( xmin, x[ i ] ); xmax = std::max( xmax, x[ i ] );
    ymin = std::min( ymin, y[ i ] ); ymax = std::max( ymax, y[ i ] );
  }
  fclose( fp );

  /* distances entieres, et sommes de deux distances (2-opt, EAX) : doivent tenir dans un int */
  if( !( sqrt( (xmax-xmin)*(xmax-xmin) + (ymax-ymin)*(ymax-ymin) ) < 1073741823.0 ) ){
    printf( "%s : distances too large (>= 2^30)\n", filename );
    exit( 1 );
  }

  fEdgeDisOrder.Alloc( Ncity, fNearNumMax+1 );   // Large
  fNearCity.Alloc( Ncity, fNearNumMax+1 );

  /* Le parcours d'origine coute O(N^2 * fNearNumMax) : plus de 400 s a 100 000 villes. La grille donne les
     memes listes ; le parcours d'origine reste pour N <= fNearNumMax (listes incompletes, voir plus bas). */
  if( fHilbert ) this->RenumberHilbert();
  if( Ncity - 1 < fNearNumMax )
    this->BuildNearListNaive();
  else
    this->BuildNearListGrid();
}


/* Construction d'origine : pour chaque ville i, fNearNumMax fois la plus proche des villes non encore prises.
   A distance egale, la derniere en indice (test <=). Ordre obtenu : distance croissante, puis indice
   decroissant. Si N - 1 < fNearNumMax, les rangs en trop repetent la derniere ville trouvee (distance INT_MAX). */
void TEvaluator::BuildNearListNaive()
{
  std::vector<int> DisTmp( Ncity ), checkedN( Ncity );
  int city_num = 0;
  int min_dis;

  for( int i = 0; i < Ncity ; ++i )
  {
    for( int j = 0; j < Ncity ; ++j ){
      DisTmp[ j ] = this->Direct( i, j );
      checkedN[ j ] = 0;
    }

    checkedN[ i ] = 1;                          // Large
    fNearCity[ i ][ 0 ] = i;                    // Large
    fEdgeDisOrder[ i ][ 0 ] = 0;                // Large
    
    for( int j1 = 1; j1 <= fNearNumMax; ++j1 )  // Large
    {
      min_dis = INT_MAX;         /* 100000000 a l'origine : distances au-dela, city_num restait celui du tour precedent */
      for( int j2 = 0; j2 < Ncity ; ++j2 )
      { 
	if( DisTmp[ j2 ] <= min_dis && checkedN[ j2 ] == 0 )
	{
	  city_num = j2;
	  min_dis = DisTmp[ j2 ];
	}
      }
      fNearCity[ i ][ j1 ] = city_num;
      fEdgeDisOrder[ i ][ j1 ] = min_dis;
      checkedN[ city_num ] = 1;
    }
  }
}


/* Memes listes que BuildNearListNaive (N - 1 >= fNearNumMax), par une grille. Pour la ville i : les villes a
   distance reelle <= R ; si on en a au moins fNearNumMax, D = distance entiere (Direct) de la fNearNumMax-ieme
   dans l'ordre (distance, indice decroissant) ; toute ville de distance entiere <= D est a distance reelle
   <= rmax( D ) (EUC_2D : < D + 0.5 ; CEIL_2D : <= D ; ATT : <= D * sqrt(10)). Si R couvre rmax( D ) (avec une
   marge pour les arrondis), l'ensemble est complet et son tri donne exactement la liste d'origine ; sinon on
   recommence avec R plus grand. Les distances entieres sont celles de Direct : memes formules que l'origine. */
void TEvaluator::BuildNearListGrid()
{
  const int K = fNearNumMax;
  double xmin = x[ 0 ], xmax = x[ 0 ], ymin = y[ 0 ], ymax = y[ 0 ];
  for( int i = 1; i < Ncity; ++i ){
    if( x[ i ] < xmin ) xmin = x[ i ];
    if( x[ i ] > xmax ) xmax = x[ i ];
    if( y[ i ] < ymin ) ymin = y[ i ];
    if( y[ i ] > ymax ) ymax = y[ i ];
  }
  double w = xmax - xmin, h = ymax - ymin;
  if( w <= 0.0 ) w = 1.0;
  if( h <= 0.0 ) h = 1.0;
  /* environ 2 villes par case */
  double cell = sqrt( w * h * 2.0 / Ncity );
  if( !( cell > 0.0 ) ) cell = 1.0;
  /* en double : villes presque alignees, w / cell peut depasser un int */
  while( ( w / cell + 1.0 ) * ( h / cell + 1.0 ) > 4.0 * Ncity + 16.0 ) cell *= 1.5;
  const int gw = (int)( w / cell ) + 1, gh = (int)( h / cell ) + 1;

  std::vector<int> start( (size_t)gw * gh + 1, 0 ), items( Ncity );
  std::vector<int> cx( Ncity ), cy( Ncity );
  for( int i = 0; i < Ncity; ++i ){
    cx[ i ] = (int)( ( x[ i ] - xmin ) / cell ); if( cx[ i ] >= gw ) cx[ i ] = gw - 1; if( cx[ i ] < 0 ) cx[ i ] = 0;
    cy[ i ] = (int)( ( y[ i ] - ymin ) / cell ); if( cy[ i ] >= gh ) cy[ i ] = gh - 1; if( cy[ i ] < 0 ) cy[ i ] = 0;
    ++start[ (size_t)cy[ i ] * gw + cx[ i ] + 1 ];
  }
  for( size_t c = 0; c < (size_t)gw * gh; ++c ) start[ c + 1 ] += start[ c ];
  {
    std::vector<int> pos( start.begin(), start.end() - 1 );
    for( int i = 0; i < Ncity; ++i ) items[ pos[ (size_t)cy[ i ] * gw + cx[ i ] ]++ ] = i;
  }

  std::vector< std::pair<int,int> > cand;   /* ( distance entiere, -indice ) : tri croissant = ordre d'origine */
  double R = cell * sqrt( ( K + 1 ) * 1.5 / ( 2.0 * 3.14159265358979 ) ) + cell;
  for( int i = 0; i < Ncity; ++i ){
    double r = R;
    while( 1 ){
      cand.clear();
      int k = (int)( r / cell ) + 1;
      int x0 = cx[ i ] - k, x1 = cx[ i ] + k, y0 = cy[ i ] - k, y1 = cy[ i ] + k;
      if( x0 < 0 ) x0 = 0;
      if( y0 < 0 ) y0 = 0;
      if( x1 >= gw ) x1 = gw - 1;
      if( y1 >= gh ) y1 = gh - 1;
      double r2 = r * r;
      for( int gy = y0; gy <= y1; ++gy )
        for( int gx = x0; gx <= x1; ++gx ){
          size_t c = (size_t)gy * gw + gx;
          for( int t = start[ c ]; t < start[ c + 1 ]; ++t ){
            int j = items[ t ];
            if( j == i ) continue;
            double dx = x[ i ] - x[ j ], dy = y[ i ] - y[ j ];
            if( dx * dx + dy * dy <= r2 )
              cand.push_back( std::make_pair( this->Direct( i, j ), -j ) );
          }
        }
      bool toutCouvert = ( x0 == 0 && y0 == 0 && x1 == gw - 1 && y1 == gh - 1 && r >= ( w + h ) * 2.0 + cell );
      if( (int)cand.size() >= K || toutCouvert ){
        if( (int)cand.size() < K ){ r *= 2.0; continue; }   /* impossible si N - 1 >= K : par securite */
        std::nth_element( cand.begin(), cand.begin() + ( K - 1 ), cand.end() );
        int D = cand[ K - 1 ].first;
        double rmax;
        if( fWeightKind == EUC_2D ) rmax = D + 0.5;
        else if( fWeightKind == CEIL_2D ) rmax = D;
        else rmax = D * sqrt( 10.0 );
        rmax = rmax * ( 1.0 + 1e-9 ) + 1e-6;
        if( r >= rmax ){
          std::partial_sort( cand.begin(), cand.begin() + K, cand.end() );
          break;
        }
        r = rmax;
      }
      else
        r *= 1.6;
    }
    fNearCity[ i ][ 0 ] = i;
    fEdgeDisOrder[ i ][ 0 ] = 0;
    for( int k = 0; k < K; ++k ){
      fNearCity[ i ][ k + 1 ] = -cand[ k ].second;
      fEdgeDisOrder[ i ][ k + 1 ] = cand[ k ].first;
    }
  }
}


/* Longueur du tour, dans indi.fEvaluationValue. Somme sur 64 bits : chaque arete y est comptee deux fois, et un int
   debordait (valeurs fausses) des que la longueur depassait 2^30. */
void TEvaluator::DoIt( TIndi& indi ) const
{
  long long d = 0;
  for( int i = 0; i < Ncity; ++i )
    d += (long long)this->Direct( i, indi.fLink[i][0] ) + this->Direct( i, indi.fLink[i][1] );
  d /= 2;
  if( d > INT_MAX ){
    printf( "tour length %lld does not fit in an int\n", d );
    fflush( stdout );
    exit( 1 );
  }
  indi.fEvaluationValue = (int)d;
}


void TEvaluator::TranceLinkOrder( TIndi& indi ) const  // Large
{
  for( int i = 0; i < Ncity; ++i )
    for( int j = 0; j < 2; ++j )
      indi.fOrder[ i ][ j ] = this->GetOrd( i, indi.fLink[ i ][ j ] );
}


/* indice de (px, py) sur la courbe de Hilbert d'un carre n x n (n puissance de 2) ; repris de ga-eax-g7 */
static unsigned long long HilbertIndex( unsigned int n, unsigned int px, unsigned int py )
{
  unsigned long long d = 0;
  for( unsigned int s = n / 2; s > 0; s /= 2 ){
    const unsigned int rx = ( px & s ) > 0, ry = ( py & s ) > 0;
    d += (unsigned long long)s * s * ( ( 3 * rx ) ^ ry );
    if( ry == 0 ){
      if( rx == 1 ){
        px = n - 1 - px;
        py = n - 1 - py;
      }
      const unsigned int t = px; px = py; py = t;
    }
  }
  return d;
}


/* villes triees par indice de Hilbert (grille 65536 x 65536 ; egalites : numero d'origine) ; x, y renumerotes */
void TEvaluator::RenumberHilbert()
{
  const int n = Ncity;
  const unsigned int side = 1u << 16;
  double x0 = x[0], x1 = x[0], y0 = y[0], y1 = y[0];
  for( int i = 1; i < n; ++i ){
    x0 = std::min( x0, x[i] ); x1 = std::max( x1, x[i] );
    y0 = std::min( y0, y[i] ); y1 = std::max( y1, y[i] );
  }
  const double scale = ( side - 1 ) / std::max( std::max( x1 - x0, y1 - y0 ), 1.0 );
  std::vector<std::pair<unsigned long long,int> > key( n );
  for( int i = 0; i < n; ++i )
    key[ i ] = std::make_pair( HilbertIndex( side, (unsigned int)( ( x[i] - x0 ) * scale ),
                                             (unsigned int)( ( y[i] - y0 ) * scale ) ), i );
  std::sort( key.begin(), key.end() );
  fOld.resize( n ); fNew.resize( n );
  std::vector<double> nx( n ), ny( n );
  for( int k = 0; k < n; ++k ){
    const int o = key[ k ].second;
    fOld[ k ] = o; fNew[ o ] = k;
    nx[ k ] = x[ o ]; ny[ k ] = y[ o ];
  }
  for( int k = 0; k < n; ++k ){ x[ k ] = nx[ k ]; y[ k ] = ny[ k ]; }
}


int TEvaluator::GetOrd( int a, int b ) const  // Large
{
  for( int s = 0; s <= fNearNumMax; ++s )
  {
    if( fNearCity[ a ][ s ] == b )
      return s;
  }
  return -1;
}


/* Ecrit le tour. Si les liens ne forment pas un seul cycle sur toutes les villes : message, rien n'est ecrit, false.
   Longueur ecrite : celle recalculee ici (sinon ReadFrom refuserait le fichier). */
bool TEvaluator::WriteTo( FILE* fp, const TIndi& indi ) const
{
  assert( Ncity == indi.fN );
  std::vector<int> Array( Ncity );   /* villes 1..N, numerotation interne */
  const int st = fHilbert ? fNew[ 0 ] : 0;   /* --hilbert : le tour ecrit commence aussi par la ville 1 */
  int curr = st, pre = -1, count = 0;
  do{
    Array[ count++ ] = curr + 1;
    const int next = indi.fLink[ curr ][ 0 ] == pre ? indi.fLink[ curr ][ 1 ] : indi.fLink[ curr ][ 0 ];
    pre = curr;
    curr = next;
  } while( curr != st && count < Ncity );

  const long long length = curr == st && count == Ncity ? this->TourLength( Array ) : -1;
  if( length != indi.fEvaluationValue )
    printf( "Individual is invalid \n" );
  if( length < 0 )
    return false;

  fprintf( fp, "%d %lld\n", indi.fN, length );
  for( int i = 0; i < Ncity; ++i )
    fprintf( fp, "%d ", fHilbert ? fOld[ Array[ i ] - 1 ] + 1 : Array[ i ] );
  fprintf( fp, "\n" ); 
  return true;
}


/* Lit un tour ; false s'il est absent, incomplet, si ce n'est pas une permutation, ou si la longueur annoncee est
   fausse. */
bool TEvaluator::ReadFrom( FILE* fp, TIndi& indi ) const
{
  assert( Ncity == indi.fN );
  std::vector<int> Array( Ncity );
  int N, value;

  if( fscanf( fp, "%d %d", &N, &value ) != 2 || N != Ncity ) 
    return false;
  for( int i = 0; i < Ncity; ++i ){ 
    if( fscanf( fp, "%d", &Array[ i ] ) != 1 || Array[ i ] < 1 || Array[ i ] > Ncity )
      return false;
    if( fHilbert ) Array[ i ] = fNew[ Array[ i ] - 1 ] + 1;
  }
  const long long length = this->TourLength( Array );   /* -1 si ce n'est pas une permutation */
  if( length < 0 || length != value ){
    printf( "Individual is invalid \n" );
    return false;
  }

  indi.fEvaluationValue = value;
  for( int i = 0; i < Ncity; ++i ){ 
    const int a = Array[ i ] - 1, b = Array[ i+1 < Ncity ? i+1 : 0 ] - 1;
    indi.fLink[ a ][ 1 ] = b; 
    indi.fLink[ b ][ 0 ] = a; 
  }
  return true;
}    


/* Longueur du tour (villes 1..N), -1 si ce n'est pas une permutation */
long long TEvaluator::TourLength( const std::vector<int>& array ) const
{
  std::vector<char> check( Ncity, 0 );
  long long length = 0;
  for( int i = 0; i < Ncity; ++i ){
    const int a = array[ i ] - 1;
    if( a < 0 || a >= Ncity || check[ a ] ) return -1;
    check[ a ] = 1;
  }
  for( int i = 0; i < Ncity; ++i )
    length += this->Direct( array[ i ] - 1, array[ i+1 < Ncity ? i+1 : 0 ] - 1 );
  return length;
}
