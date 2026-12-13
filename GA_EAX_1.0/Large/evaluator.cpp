#ifndef __EVALUATOR__
#include "evaluator.h"
#endif

#include <ctype.h>
#include <vector>
#include <limits.h>
#include <algorithm>

TEvaluator::TEvaluator()
{
  fHilbert = false;
  fG7 = false;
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

void TEvaluator::SetInstance( char filename[] )
{
  FILE* fp;
  int n;
  char word[ 80 ];

  fp = fopen( filename, "r" );
  if( fp == NULL ){
    printf( "Cannot open %s\n", filename );
    exit( 1 );
  }

  ////// read instance //////
  /* En-tete lu ligne par ligne : "MOT : valeur", "MOT: valeur" et "MOT:valeur" sont acceptes. */
  char line[ 4096 ];
  bool coordSection = false;
  Ncity = 0;
  fType[ 0 ] = '\0';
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
      sscanf( p, "%79s", fType );
  }
  if( !coordSection || Ncity <= 0 ){
    printf( "Error in reading the instance\n" );
    exit(0);
  }

  x = new double [ Ncity ]; 
  y = new double [ Ncity ]; 

  for( int i = 0; i < Ncity; ++i ) 
  {
    fscanf( fp, "%d", &n );
    assert( i+1 == n ); 
    fscanf( fp, "%s", word ); 
    x[ i ] = atof( word );
    fscanf( fp, "%s", word ); 
    y[ i ] = atof( word );
  }

  fclose(fp);
  //////////////////////////

  fEdgeDisOrder.Alloc( Ncity, fNearNumMax+1 );   // Large
  fNearCity.Alloc( Ncity, fNearNumMax+1 );

  if( strcmp( fType, "EUC_2D" ) == 0 ) fWeightKind = EUC_2D;
  else if( strcmp( fType, "CEIL_2D" ) == 0 ) fWeightKind = CEIL_2D;
  else if( strcmp( fType, "ATT" ) == 0 ) fWeightKind = ATT;
  else{
    printf( "EDGE_WEIGHT_TYPE %s is not supported (EUC_2D, CEIL_2D, ATT)\n", fType );
    exit( 1 );
  }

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
  int *DisTmp = new int [ Ncity ];                  // Large
  std::vector<int> checkedN( Ncity );   /* sur le tas : tableau de longueur variable sur la pile a l'origine */
  int city_num = 0;
  int min_dis;

  for( int i = 0; i < Ncity ; ++i )
  {
    if( strcmp( fType, "EUC_2D" ) == 0  ) {
      for( int j = 0; j < Ncity ; ++j )
	DisTmp[ j ] = (int)(sqrt((x[i]-x[j])*(x[i]-x[j])+(y[i]-y[j])*(y[i]-y[j]))+0.5);
    }
    else if( strcmp( fType, "ATT" ) == 0  ) { 
      for( int j = 0; j < Ncity ; ++j ){
	double r = (sqrt(((x[i]-x[j])*(x[i]-x[j])+(y[i]-y[j])*(y[i]-y[j]))/10.0));
	int t = (int)r;
	if( (double)t < r ) DisTmp[ j ] = t+1;
	else DisTmp[ j ] = t; 
      }
    }
    else if( strcmp( fType, "CEIL_2D" ) == 0  ) {  
      for( int j = 0; j < Ncity ; ++j )
	DisTmp[ j ] = (int)ceil(sqrt((x[i]-x[j])*(x[i]-x[j])+(y[i]-y[j])*(y[i]-y[j])));
    }
    else{
      printf( "EDGE_WEIGHT_TYPE is not supported\n" );
      exit( 1 );
    }


    for( int j3 = 0; j3 < Ncity; ++j3 )         // Large
      checkedN[ j3 ] = 0;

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

  delete [] DisTmp;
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
  int gw = (int)( w / cell ) + 1, gh = (int)( h / cell ) + 1;
  while( (long long)gw * gh > 4LL * Ncity + 16 ){ cell *= 1.5; gw = (int)( w / cell ) + 1; gh = (int)( h / cell ) + 1; }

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


void TEvaluator::DoIt( TIndi& indi )
{
  int d;
  d = 0;  
  for(int i = 0; i < Ncity; ++i )
  {  
    d = d + this->Direct( i, indi.fLink[i][0] );
    d = d + this->Direct( i, indi.fLink[i][1] );
  }
  indi.fEvaluationValue = d/2;
}


int TEvaluator::Direct( int i, int j )  // Large
{
  /* Le code d'origine ne calculait que EUC_2D (les autres formules en commentaire) et SetInstance refusait
     les autres types. Choix par fWeightKind (fixe une fois dans SetInstance) plutot que par strcmp. */
  double dx = x[i]-x[j];
  double dy = y[i]-y[j];
  if( fWeightKind == EUC_2D )
    return (int)(sqrt(dx*dx+dy*dy)+0.5);
  if( fWeightKind == CEIL_2D )
    return (int)ceil(sqrt(dx*dx+dy*dy));
  double r = sqrt((dx*dx+dy*dy)/10.0);  // ATT
  int t = (int)r;
  if( (double)t < r ) return t+1;
  return t;
}


void TEvaluator::TranceLinkOrder( TIndi& indi )  // Large
{
  int a, b;
  for(int i = 0; i < Ncity; ++i )
  {  
    a = i;
    b = indi.fLink[ i ][ 0 ];
    indi.fOrder[ i ][ 0 ] = this->GetOrd( a, b );

    b = indi.fLink[ i ][ 1 ];
    indi.fOrder[ i ][ 1 ] = this->GetOrd( a, b );
  }
}


void TEvaluator::LoadGraph( const char* path, int minDeg )
{
  FILE* fp = fopen( path, "r" );
  if( fp == NULL ){ printf( "--graph : impossible d'ouvrir %s\n", path ); exit( 1 ); }
  int n = 0; long long m = 0;
  if( fscanf( fp, "%d %lld", &n, &m ) != 2 || n != Ncity ){
    printf( "--graph : en-tete invalide ou %d villes au lieu de %d\n", n, Ncity ); exit( 1 );
  }
  if( minDeg > fNearNumMax ) minDeg = fNearNumMax;
  std::vector<std::vector<int> > rangs( Ncity );
  long long ignorees = 0, completes = 0;
  for( long long e = 0; e < m; ++e ){
    int a, b, w;
    if( fscanf( fp, "%d %d %d", &a, &b, &w ) != 3 || a < 0 || a >= n || b < 0 || b >= n || a == b ){
      printf( "--graph : arete %lld invalide\n", e ); exit( 1 );
    }
    int u = fHilbert ? fNew[ a ] : a, v = fHilbert ? fNew[ b ] : b;
    if( Direct( u, v ) != w ){
      printf( "--graph : arete %d-%d de poids %d au lieu de %d\n", a, b, w, Direct( u, v ) ); exit( 1 );
    }
    int ru = GetOrd( u, v ), rv = GetOrd( v, u );
    if( ru > 0 ) rangs[ u ].push_back( ru );
    if( rv > 0 ) rangs[ v ].push_back( rv );
    if( ru <= 0 || rv <= 0 ) ++ignorees;
  }
  fclose( fp );
  fG7Start.assign( Ncity + 1, 0 );
  fG7Rank.clear();
  long long demi = 0;
  for( int u = 0; u < Ncity; ++u ){
    std::vector<int>& r = rangs[ u ];
    std::sort( r.begin(), r.end() );
    r.erase( std::unique( r.begin(), r.end() ), r.end() );
    demi += r.size();
    for( int k = 1, q = 0; k <= fNearNumMax && (int)r.size() < minDeg; ++k ){
      while( q < (int)r.size() && r[ q ] < k ) ++q;
      if( q < (int)r.size() && r[ q ] == k ) continue;
      r.insert( r.begin() + q, k ); ++completes;
    }
    fG7Rank.insert( fG7Rank.end(), r.begin(), r.end() );
    fG7Start[ u+1 ] = (int)fG7Rank.size();
  }
  fG7 = true;
  fprintf( stderr, "graphe %s : %lld aretes, %lld demi-aretes rangees, %lld ignorees (hors des %d plus proches"
           " voisins), %lld candidats ajoutes (--g7-min %d)\n", path, m, demi, ignorees, fNearNumMax, completes, minDeg );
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


void TEvaluator::BuildG7( int minDeg )
{
  const int K = 7;
  if( Ncity - 1 < fNearNumMax || fNearNumMax < K + 1 ){
    printf( "--g7 : il faut plus de %d villes\n", fNearNumMax + 1 );
    exit( 1 );
  }
  if( minDeg > fNearNumMax ) minDeg = fNearNumMax;
  /* m[ u ] : nombre de rangs (a partir de 1) a distance <= celle du 7e voisin */
  std::vector<int> m( Ncity );
  int tronques = 0;
  for( int u = 0; u < Ncity; ++u ){
    int d7 = fEdgeDisOrder[ u ][ K ], r = K;
    while( r < fNearNumMax && fEdgeDisOrder[ u ][ r+1 ] <= d7 ) ++r;
    if( r == fNearNumMax && fEdgeDisOrder[ u ][ r ] == d7 ) ++tronques;
    m[ u ] = r;
  }
  fG7Start.assign( Ncity + 1, 0 );
  fG7Rank.clear();
  long long aretes = 0, completes = 0;
  int hist[ 12 ] = { 0 };
  std::vector<char> pris( fNearNumMax + 1 );
  for( int u = 0; u < Ncity; ++u ){
    int deb = (int)fG7Rank.size(), g7 = 0;
    std::fill( pris.begin(), pris.end(), 0 );
    for( int r = 1; r <= m[ u ]; ++r ){
      int v = fNearCity[ u ][ r ];
      int rv = GetOrd( v, u );
      if( rv >= 1 && rv <= m[ v ] ){ pris[ r ] = 1; ++g7; }
    }
    int manque = minDeg - g7;
    for( int r = 1; r <= fNearNumMax && manque > 0; ++r )
      if( !pris[ r ] ){ pris[ r ] = 1; --manque; ++completes; }
    for( int r = 1; r <= fNearNumMax; ++r )
      if( pris[ r ] ) fG7Rank.push_back( r );
    fG7Start[ u+1 ] = (int)fG7Rank.size();
    aretes += g7;
    ++hist[ g7 < 11 ? g7 : 11 ];
    (void)deb;
  }
  fG7 = true;
  fprintf( stderr, "G7 : %lld aretes, degres", aretes / 2 );
  for( int d = 0; d < 12; ++d ) if( hist[ d ] ) fprintf( stderr, " %d%s:%d", d, d == 11 ? "+" : "", hist[ d ] );
  fprintf( stderr, " ; %lld candidats ajoutes (--g7-min %d)", completes, minDeg );
  if( tronques ) fprintf( stderr, " ; %d villes a plus de %d ex-aequo (tronquees)", tronques, fNearNumMax );
  fprintf( stderr, "\n" );
}


int TEvaluator::GetOrd( int a, int b )  // Large
{
  for( int s = 0; s <= fNearNumMax; ++s )
  {
    if( fNearCity[ a ][ s ] == b )
      return s;
  }
  return -1;
}


void TEvaluator::WriteTo( FILE* fp, TIndi& indi ) 
{
  assert( Ncity == indi.fN );
  std::vector<int> Array( Ncity );
  int curr, next, pre, st, count;

  count = 0;
  pre = -1;
  curr = fHilbert ? fNew[ 0 ] : 0;   /* --hilbert : le tour ecrit commence aussi par la ville 1 */
  st = curr;
  while( 1 )
  {
    Array[ count++ ] = curr + 1;

    if( count > Ncity ){
      printf( "Invalid\n" );
      return;
    } 
 
    if( indi.fLink[ curr ][ 0 ] == pre )
      next = indi.fLink[ curr ][ 1 ];
    else 
      next = indi.fLink[ curr ][ 0 ];

    pre = curr;
    curr = next;
    if( curr == st )
      break;
  }

  if( this->CheckValid( Array.data(), indi.fEvaluationValue ) == false ){
    printf( "Individual is invalid \n" );
  }
  if( fHilbert )
    for( int i = 0; i < Ncity; ++i ) Array[ i ] = fOld[ Array[ i ] - 1 ] + 1;

  fprintf( fp, "%d %d\n", indi.fN, indi.fEvaluationValue );
  for( int i = 0; i < indi.fN; ++i )
    fprintf( fp, "%d ", Array[ i ] );
  fprintf( fp, "\n" ); 
}


bool TEvaluator::ReadFrom( FILE* fp, TIndi& indi )
{
  assert( Ncity == indi.fN );
  std::vector<int> Array( Ncity );
  int curr, next, pre, st, count;
  int N, value;

  if( fscanf( fp, "%d %d", &N, &value ) == EOF ) 
    return false;
  assert( N == Ncity );
  indi.fN = N;
  indi.fEvaluationValue = value;

  for( int i = 0; i < Ncity; ++i ){ 
    if( fscanf( fp, "%d", &Array[ i ] ) == EOF )
      return false;
  }
  if( fHilbert )
    for( int i = 0; i < Ncity; ++i ){
      if( Array[ i ] < 1 || Array[ i ] > Ncity ) return false;
      Array[ i ] = fNew[ Array[ i ] - 1 ] + 1;
    }

  if( this->CheckValid( Array.data(), indi.fEvaluationValue ) == false ){
    printf( "Individual is invalid \n" );
    return false;
  }

  for( int i = 0; i < Ncity; ++i ){ 
    Array[ i ] -= 1; 
  }

  for( int i = 1; i < Ncity-1; ++i ){ 
    indi.fLink[ Array[ i ] ][ 0 ] = Array[ i-1 ]; 
    indi.fLink[ Array[ i ] ][ 1 ] = Array[ i+1 ]; 
  }
  indi.fLink[ Array[ 0 ] ][ 0 ] = Array[ Ncity-1 ]; 
  indi.fLink[ Array[ 0 ] ][ 1 ] = Array[ 1 ]; 
  indi.fLink[ Array[ Ncity-1 ] ][ 0 ] = Array[ Ncity-2 ]; 
  indi.fLink[ Array[ Ncity-1 ] ][ 1 ] = Array[ 0 ]; 

  return true;
}    


bool TEvaluator::CheckValid( int* array, int value )
{
  std::vector<int> check( Ncity );
  int distance;

  for( int i = 0; i < Ncity; ++i ){
    check[ i ] = 0;
  }

  for( int i = 0; i < Ncity; ++i )
    ++check[ array[ i ]-1 ];

  for( int i = 0; i < Ncity; ++i ){
    if( check[ i ] != 1 ){
      return false;
    }
  }
    
  distance = 0;  
  for( int i = 0; i < Ncity-1; ++i ){
    distance += this->Direct( array[ i ]-1, array[ i+1 ]-1 );   // Large
  }
  distance += this->Direct( array[ Ncity-1 ]-1, array[ 0 ]-1 ); // Large
  if( distance != value ){
    return false;
  }
  return true;
}
