#include "kopt.h"
#include "rand.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>


TKopt::TKopt( const TEvaluator* evaluator )
{
  eval = evaluator;
  fN = eval->Ncity;

  fLink = new int [ fN ][ 2 ];
  fOrdCity = new int [ fN ];
  fOrdSeg = new int [ fN ];
  fSegCity = new int [ fN ];
  fOrient = new int [ fN ];
  fLinkSeg = new int [ fN ][ 2 ];
  fSizeSeg = new int [ fN ];
  fCitySeg = new int [ fN ][ 2 ];

  fActiveV = new int [ fN ];
  fRapide = false;
  fNumOfINL = new int [ fN ];

  fArray = new int [ fN+2 ]; 
  fB = new int [ fN ];
  fGene = new int [ fN ];

  this->SetInvNearList();
}

TKopt::~TKopt()
{
  delete [] fLink;
  delete [] fLinkSeg;
  delete [] fCitySeg;
  delete [] fOrdCity;
  delete [] fOrdSeg;
  delete [] fSegCity;
  delete [] fOrient;
  delete [] fSizeSeg;
  delete [] fActiveV;
  delete [] fNumOfINL;
  delete [] fArray;
  delete [] fB;
  delete [] fGene;
}


/* Listes inverses : les villes i dont c est l'un des 50 premiers voisins (rang 0, la ville elle-meme, compris).
   Rangees a plat (CSR) : fInvNearList[ fInvStart[ c ] + k ], k < fNumOfINL[ c ]. Nagata reservait 500 cases par
   ville (2 Go a 1 million de villes) ; au-dela de 500, il ignorait les suivantes : la meme limite est gardee. */
void TKopt::SetInvNearList()
{
  assert( eval->fNearNumMax >= 50 ); 

  /* moins de 50 villes : les rangs a partir de fN repetent la derniere ville trouvee ; une ville isolee pouvait
     ainsi depasser 500 entrees et perdre de vraies voisines */
  const int rangs = fN < 50 ? fN : 50;
  int c;
  for( int i = 0; i < fN; ++i ) 
    fNumOfINL[ i ] = 0;

  for( int i = 0; i < fN; ++i )
    for( int k = 0; k < rangs; ++k )
      ++fNumOfINL[ eval->fNearCity[i][k] ];

  /* --g7, --graph : candidats de rang 50 et plus (ex-aequo, aretes longues du graphe lu), sinon jamais reactives */
  std::vector< std::pair<int,int> > loin;   /* ( ville, i ) */
  for( int i = 0; i < fN && eval->fG7; ++i )
    for( int q = 0; q < eval->G7Count( i ); ++q )
      if( eval->G7Ranks( i )[ q ] >= rangs )
	loin.push_back( std::make_pair( eval->fNearCity[ i ][ eval->G7Ranks( i )[ q ] ], i ) );
  for( size_t t = 0; t < loin.size(); ++t )
    ++fNumOfINL[ loin[ t ].first ];

  fInvStart.assign( fN + 1, 0 );
  for( int i = 0; i < fN; ++i ){
    for( ; fNumOfINL[ i ] > 500; --fNumOfINL[ i ] ){   /* un message par entree ignoree, comme Nagata */
      printf( "Check fNumOfINL[c] < 500 ) in kopt.cpp \n" );
      fflush( stdout );
    }
    fInvStart[ i + 1 ] = fInvStart[ i ] + fNumOfINL[ i ];
    fNumOfINL[ i ] = 0;
  }
  fInvNearList.assign( fInvStart[ fN ], 0 );

  for( int i = 0; i < fN; ++i ){ 
    for( int k = 0; k < rangs; ++k ){ 
      c = eval->fNearCity[i][k];
      if( fNumOfINL[c] < fInvStart[ c + 1 ] - fInvStart[ c ] )
	fInvNearList[ fInvStart[ c ] + fNumOfINL[c]++ ] = i;  
    }
  } 
  for( size_t t = 0; t < loin.size(); ++t ){
    c = loin[ t ].first;
    if( fNumOfINL[c] < fInvStart[ c + 1 ] - fInvStart[ c ] )
      fInvNearList[ fInvStart[ c ] + fNumOfINL[c]++ ] = loin[ t ].second;
  }
}


/* indi doit etre oriente : fLink[ v ][ 1 ] = ville suivante, partout (c'est le cas apres MakeRandSol et
   TransTreeToIndi, pas apres un croisement). */
void TKopt::TransIndiToTree( TIndi& indi )
{
  int num;
  int size;
  const int orient = 1;
  /* Villes par segment, en plus de la premiere et de la derniere. 4 villes : 0, pour avoir deux segments
     (IncrementImp suppose que les deux bouts d'un segment ne se suivent pas dans le tour). */
  const int milieu = fN <= 4 ? 0 : (int)sqrt( fN )-1;

  fArray[1] = 0; 
  for( int i = 2; i <= fN; ++i )
    fArray[i] = indi.fLink[ fArray[i-1] ][ 1 ]; 
  assert( indi.fLink[ fArray[fN] ][ 1 ] == 0 );   /* faux si le tour n'est pas oriente */
  fArray[0] = fArray[fN]; 
  fArray[fN+1] = fArray[1]; 

  num = 1;
  fNumOfSeg = 0;

  while(1){
    size = 0;

    fOrient[ fNumOfSeg ] = orient;
    fOrdSeg[ fNumOfSeg ] = fNumOfSeg;

    fLink[ fArray[ num ] ][ 0 ] = -1;
    fLink[ fArray[ num ] ][ 1 ] = fArray[ num+1 ];
    fOrdCity[ fArray[ num ] ] = size;
    fSegCity[ fArray[ num ] ] = fNumOfSeg;
    fCitySeg[ fNumOfSeg ][ 1-orient ] = fArray[ num ];
    ++num;
    ++size;

    for( int i = 0; i < milieu; ++i )
    {
      if( num == fN )
	break;
      fLink[ fArray[ num ] ][ 0 ] = fArray[ num-1 ];
      fLink[ fArray[ num ] ][ 1 ] = fArray[ num+1 ];
      fOrdCity[ fArray[ num ] ] = size;
      fSegCity[ fArray[ num ] ] = fNumOfSeg;
      ++num;
      ++size;
    }

    if( num == fN-1 ){
      fLink[ fArray[ num ] ][ 0 ] = fArray[ num-1 ];
      fLink[ fArray[ num ] ][ 1 ] = fArray[ num+1 ];
      fOrdCity[ fArray[ num ] ] = size;
      fSegCity[ fArray[ num ] ] = fNumOfSeg;
      ++num;
      ++size;
    }
    
    fLink[ fArray[ num ] ][ 0 ] = fArray[ num-1 ];
    fLink[ fArray[ num ] ][ 1 ] = -1;
    fOrdCity[ fArray[ num ] ] = size;
    fSegCity[ fArray[ num ] ] = fNumOfSeg;
    fCitySeg[ fNumOfSeg ][ orient ] = fArray[ num ];
    ++num;
    ++size;

    fSizeSeg[ fNumOfSeg ] = size;
    ++fNumOfSeg; 

    if( num == fN+1 )
      break;
  }


  for( int s = 0; s < fNumOfSeg; ++s ){
    fLinkSeg[ s ][ 0 ] = s > 0 ? s-1 : fNumOfSeg-1;
    fLinkSeg[ s ][ 1 ] = s < fNumOfSeg-1 ? s+1 : 0;
  }

  fFixNumOfSeg = fNumOfSeg;
}


void TKopt::TransTreeToIndi( TIndi& indi )
{
  int t_p, t_n;
  for( int t = 0; t < fN; ++t )
  {
    t_p = this->GetPrev( t );
    t_n = this->GetNext( t );
    
    indi.fLink[ t ][ 0 ] = t_p;
    indi.fLink[ t ][ 1 ] = t_n;
  }
  eval->DoIt( indi );
}


void TKopt::DoIt( TIndi& tIndi )
{ 
  this->TransIndiToTree( tIndi );
  if( fRapide ) this->SubRapide();
  else this->Sub();
  this->TransTreeToIndi( tIndi );
}


/* Premier echange ameliorant qui part de fT[1], d'abord avec la ville precedente (fFlagRev = 0), puis avec la
   suivante (1). Rend true et laisse l'echange dans fT[1..4] et fFlagRev, pour IncrementImp. */
bool TKopt::FindExchange()
{
  const int t1 = fT[1];
  for( int rev = 0; rev < 2; ++rev )
  {
    fFlagRev = rev;
    const int t2 = rev == 0 ? this->GetPrev( t1 ) : this->GetNext( t1 );
    const int dis12 = eval->Direct( t1, t2 );
    const int nq = eval->fG7 ? eval->G7Count( t1 ) : 49;   /* --g7 : candidats G7, sinon rangs 1 a 49 */
    const int* rq = eval->fG7 ? eval->G7Ranks( t1 ) : NULL;
    for( int q = 0; q < nq; ++q )
    {
      const int num1 = rq ? rq[ q ] : q + 1;
      const int dis1 = dis12 - eval->fEdgeDisOrder[ t1 ][ num1 ];  /* = Direct( t1, t4 ), deja calcule */
      if( dis1 <= 0 )
	break;

      const int t4 = eval->fNearCity[ t1 ][ num1 ]; 
      const int t3 = rev == 0 ? this->GetPrev( t4 ) : this->GetNext( t4 );
      if( dis1 + eval->Direct( t3, t4 ) - eval->Direct( t3, t2 ) > 0 ){  // Large
	fT[2] = t2; fT[3] = t3; fT[4] = t4;
	return true;
      }
    }
  }
  return false;
}


void TKopt::Sub()
{
  for( int t = 0; t < fN; ++t ) 
    fActiveV[ t ] = 1;
  
  int t1_st = RandMod(fN);
  int t1 = t1_st;

  while(1)   // t1's loop
  {
    /* Ville active suivante, ou retour a t1_st. Meme suite que GetNext, mais le segment et son sens ne sont relus
       qu'au changement de segment : c'est la boucle la plus chaude de l'initialisation. */
    int seg = fSegCity[ t1 ], orient = fOrient[ seg ];
    do{
      t1 = fLink[ t1 ][ orient ];
      if( t1 == -1 ){
	seg = fLinkSeg[ seg ][ orient ];
	orient = fOrient[ seg ];
	t1 = fCitySeg[ seg ][ this->Turn( orient ) ];
      }
    } while( fActiveV[ t1 ] == 0 && t1 != t1_st );
    if( fActiveV[ t1 ] == 0 )
      break;

    fT[1] = t1;
    if( this->FindExchange() )
    {
      this->IncrementImp();
      for( int a = 1; a <= 4; ++a )
	for( int k = 0; k < fNumOfINL[fT[a]]; ++k )
	  fActiveV[ fInvNearList[ fInvStart[fT[a]] + k ] ] = 1;

      t1_st = RandMod(fN);
      t1 = t1_st;
    }
    else
    {
      fActiveV[ t1 ] = 0;
      if( t1 == t1_st ) 
	break;
    }
  }
}


/* --2opt-rapide (non exact) : apres un echange, les villes dont fT[1..4] sont voisines (listes inverses, fT[a]
   comprise) redeviennent actives et entrent dans l'ensemble des villes actives si elles n'y sont pas. */
void TKopt::ReactivateAndEnqueue()
{
  for( int a = 1; a <= 4; ++a ){
    for( int k = 0; k < fNumOfINL[fT[a]]; ++k ){
      int c = fInvNearList[ fInvStart[fT[a]] + k ];
      fActiveV[ c ] = 1;
      if( fPosAct[ c ] < 0 ){
        fPosAct[ c ] = (int)fQueue.size();
        fQueue.push_back( c );
      }
    }
  }
}


/* --2opt-rapide (non exact) : le meme 2-opt que Sub() (memes candidats, rangs 1 a 49, memes deux sens, premier
   echange ameliorant), sans la chasse de Sub(). Sub() repart, apres chaque echange, d'une ville tiree au hasard
   et suit le tour jusqu'a la prochaine ville active : O(N / densite des actives) par echange, O(N^2) en tout a
   la fin de la recherche. Ici, les villes actives sont gardees dans un ensemble : apres un echange, on en tire
   une au hasard ; apres un echec, on passe a la ville suivante du tour si elle est active (le balayage de Sub()),
   sinon on tire. Une file FIFO (ga-eax-large) donnait des tours 1 a 2 % plus longs que Sub() ; le tirage seul,
   0,5 a 1 % ; ce melange 0,1 a 1 % (tests/unitaires/deux_opt.cpp, rl11849 : +0,08 % sur la moyenne de la
   population initiale). */
void TKopt::SubRapide()
{
  /* ensemble des villes actives, avec tirage uniforme : fQueue = liste, fPosAct[c] = place ou -1 */
  fPosAct.assign( fN, -1 );
  fQueue.clear();
  for( int c = 0; c < fN; ++c ){ fPosAct[ c ] = (int)fQueue.size(); fQueue.push_back( c ); fActiveV[ c ] = 1; }

  int suivant = -1;
  while( !fQueue.empty() ){
    if( suivant >= 0 && fActiveV[ suivant ] ) fT[1] = suivant;
    else{
      int m = (int)fQueue.size();
      int r = m <= 32768 ? Rand() % m : Rand30Mod( m );   /* 30 bits meme sans --rand30 */
      fT[1] = fQueue[ r ];
    }
    suivant = -1;

    if( this->FindExchange() ){
      this->IncrementImp();
      this->ReactivateAndEnqueue();
    }
    else{
      suivant = this->GetNext( fT[1] );
      fActiveV[ fT[1] ] = 0;
      int p = fPosAct[ fT[1] ], last = fQueue.back();
      fQueue[ p ] = last; fPosAct[ last ] = p;
      fQueue.pop_back(); fPosAct[ fT[1] ] = -1;
    }
  }
}


int TKopt::GetNext( int t )
{
  int t_n, seg, orient;

  seg = fSegCity[ t ];
  orient = fOrient[ seg ];

  t_n = fLink[ t ][ orient ];
  if( t_n == -1 ){
    seg = fLinkSeg[ seg ][ orient ];
    orient = Turn( fOrient[ seg ] );
    t_n = fCitySeg[ seg ][ orient ];
  }
  return t_n;
}


int TKopt::GetPrev( int t )
{
  int t_p, seg, orient;

  seg = fSegCity[ t ];
  orient = fOrient[ seg ];

  t_p = fLink[ t ][ this->Turn( orient ) ];
  if( t_p == -1 ){
    seg = fLinkSeg[ seg ][ Turn(orient) ];
    orient = fOrient[ seg ];
    t_p = fCitySeg[ seg ][ orient ];
  }
  return t_p;
}

int TKopt::Turn( int orient )
{
  assert( orient == 0 || orient == 1 );
  return 1 - orient;
}

void TKopt::IncrementImp()
{
  int t1_s, t1_e, t2_s, t2_e;
  int seg_t1_s, seg_t1_e, seg_t2_s, seg_t2_e;
  int ordSeg_t1_s, ordSeg_t1_e, ordSeg_t2_s, ordSeg_t2_e;
  int orient_t1_s, orient_t1_e, orient_t2_s, orient_t2_e;
  int numOfSeg1, numOfSeg2;
  int curr;
  int ord;

  int flag_t2e_t1s;    
  int flag_t2s_t1e;    
  int length_t1s_seg;  
  int length_t1e_seg;
  int seg;

  // Seg1: b->d path
  // Seg2: c->a path

  if( fFlagRev == 0 ){
    t1_s = fT[1];
    t1_e = fT[3];
    t2_s = fT[4];
    t2_e = fT[2];
  }
  else{
    t1_s = fT[2];
    t1_e = fT[4];
    t2_s = fT[3];
    t2_e = fT[1];
  }
  
  seg_t1_s = fSegCity[ t1_s ];
  ordSeg_t1_s = fOrdSeg[ seg_t1_s ];
  orient_t1_s = fOrient[ seg_t1_s ];
  seg_t1_e = fSegCity[ t1_e ];
  ordSeg_t1_e = fOrdSeg[ seg_t1_e ];
  orient_t1_e = fOrient[ seg_t1_e ];
  seg_t2_s = fSegCity[ t2_s ];
  ordSeg_t2_s = fOrdSeg[ seg_t2_s ];
  orient_t2_s = fOrient[ seg_t2_s ];
  seg_t2_e = fSegCity[ t2_e ];
  ordSeg_t2_e = fOrdSeg[ seg_t2_e ];
  orient_t2_e = fOrient[ seg_t2_e ];
  
  //////////////////// Type1 ////////////////////////
  if( ( seg_t1_s == seg_t1_e ) && ( seg_t1_s == seg_t2_s ) && ( seg_t1_s == seg_t2_e ) ){ 

    if( (fOrient[seg_t1_s] == 1 && (fOrdCity[ t1_s ] > fOrdCity[ t1_e ])) || 
        (fOrient[seg_t1_s] == 0 && (fOrdCity[ t1_s ] < fOrdCity[ t1_e ]))){
      std::swap( t1_s, t2_s );
      std::swap( t1_e, t2_e );
      std::swap( seg_t1_s, seg_t2_s );
      std::swap( seg_t1_e, seg_t2_e );
      std::swap( ordSeg_t1_s, ordSeg_t2_s );
      std::swap( ordSeg_t1_e, ordSeg_t2_e );
      std::swap( orient_t1_s, orient_t2_s );
      std::swap( orient_t1_e, orient_t2_e );
    }

    curr = t1_s;
    ord = fOrdCity[ t1_e ];

    while(1)
    {
      std::swap( fLink[curr][0], fLink[curr][1] );
      fOrdCity[ curr ] = ord;
      if( curr == t1_e )
	break;
      curr = fLink[curr][Turn(orient_t1_s)];
      if( orient_t1_s == 0 )
	++ord;
      else 
	--ord;
    }

    fLink[t2_e][orient_t1_s] = t1_e;
    fLink[t2_s][Turn(orient_t1_s)] = t1_s;
    fLink[t1_s][orient_t1_s] = t2_s;
    fLink[t1_e][Turn(orient_t1_s)] = t2_e;

    return;
  }
  //////////////////// Type1 ///////////////////////


  if( ordSeg_t1_e >= ordSeg_t1_s )
    numOfSeg1 = ordSeg_t1_e - ordSeg_t1_s + 1;
  else
    numOfSeg1 = ordSeg_t1_e - ordSeg_t1_s + 1 + fNumOfSeg;
  if( ordSeg_t2_e >= ordSeg_t2_s )
    numOfSeg2 = ordSeg_t2_e - ordSeg_t2_s + 1;
  else 
    numOfSeg2 = ordSeg_t2_e - ordSeg_t2_s + 1 + fNumOfSeg;

  if( numOfSeg1 > numOfSeg2 ){
    std::swap( numOfSeg1, numOfSeg2 );
    std::swap( t1_s, t2_s );
    std::swap( t1_e, t2_e );
    std::swap( seg_t1_s, seg_t2_s );
    std::swap( seg_t1_e, seg_t2_e );
    std::swap( ordSeg_t1_s, ordSeg_t2_s );
    std::swap( ordSeg_t1_e, ordSeg_t2_e );
    std::swap( orient_t1_s, orient_t2_s );
    std::swap( orient_t1_e, orient_t2_e );
  }

  if( fLink[ t2_e ][ orient_t2_e ] == -1 ) flag_t2e_t1s = 1;
  else flag_t2e_t1s = 0;
  if( fLink[ t2_s ][ this->Turn(orient_t2_s) ] == -1 ) flag_t2s_t1e = 1;
  else flag_t2s_t1e = 0;

  length_t1s_seg = abs( fOrdCity[ t2_e ] 
                      - fOrdCity[ fCitySeg[ seg_t2_e ][ orient_t2_e ] ] );
  length_t1e_seg = abs( fOrdCity[ t2_s ] 
          - fOrdCity[ fCitySeg[ seg_t2_s ][ this->Turn(orient_t2_s) ] ] );
  
  ///////////////////// Type2 /////////////////
  if( seg_t1_s == seg_t1_e )
  {
    if( flag_t2e_t1s == 1 && flag_t2s_t1e == 1 )
    {
      orient_t1_s = Turn( fOrient[ seg_t1_s ] ); 
      fOrient[ seg_t1_s ] = orient_t1_s;
      fCitySeg[ seg_t1_s ][ orient_t1_s ] = t1_s;
      fCitySeg[ seg_t1_s ][ Turn(orient_t1_s) ] = t1_e;
      fLinkSeg[ seg_t1_s ][ orient_t1_s ] = seg_t2_s;
      fLinkSeg[ seg_t1_s ][ Turn(orient_t1_s) ] = seg_t2_e;

      return;
    }
    
    if( flag_t2e_t1s == 0 && flag_t2s_t1e == 1 )
    {
      curr = t1_e;
      ord = fOrdCity[ t1_s ];
      while(1)
      {
	std::swap( fLink[curr][0], fLink[curr][1] );
	fOrdCity[ curr ] = ord;
	if( curr == t1_s )
	  break;
	curr = fLink[curr][orient_t2_e];
	if( orient_t2_e == 0 )
	  --ord;
	else
	  ++ord;
      }

      fLink[t2_e][orient_t2_e] = t1_e;
      fLink[t1_s][orient_t2_e] = -1;
      fLink[t1_e][Turn(orient_t2_e)] = t2_e;
      fCitySeg[seg_t2_e][orient_t2_e] = t1_s;


      return;
    }

    if( flag_t2e_t1s == 1 && flag_t2s_t1e == 0 )
    {
      curr = t1_s;
      ord = fOrdCity[ t1_e ];
      while(1)
      {
	std::swap( fLink[curr][0], fLink[curr][1] );
	fOrdCity[ curr ] = ord;
	if( curr == t1_e )  
	  break;
	curr = fLink[curr][Turn(orient_t2_s)];
	if( orient_t2_s == 0 )
	  ++ord;
	else
	  --ord;
      }

      fLink[t2_s][Turn(orient_t2_s)] = t1_s;
      fLink[t1_e][Turn(orient_t2_s)] = -1;
      fLink[t1_s][orient_t2_s] = t2_s;
      fCitySeg[seg_t2_s][Turn(orient_t2_s)] = t1_e;


      return;
    }
  }


  ///////////////////// Type3 /////////////////

  if( flag_t2e_t1s == 1 ){
    fLinkSeg[seg_t1_s][Turn(orient_t1_s)] = seg_t2_s;
  }
  else
  {
    seg_t1_s = fNumOfSeg++;
    orient_t1_s = orient_t2_e;
    fLink[ t1_s ][Turn(orient_t1_s)] = -1;
    fLink[ fCitySeg[seg_t2_e][orient_t2_e]][orient_t1_s] = -1;
    fOrient[seg_t1_s] = orient_t1_s;
    fSizeSeg[seg_t1_s] = length_t1s_seg;
    fCitySeg[seg_t1_s][Turn(orient_t1_s)] = t1_s;   
    fCitySeg[seg_t1_s][orient_t1_s] = fCitySeg[seg_t2_e][orient_t2_e];
    fLinkSeg[seg_t1_s][Turn(orient_t1_s)] = seg_t2_s;
    fLinkSeg[seg_t1_s][orient_t1_s] = fLinkSeg[seg_t2_e][orient_t2_e];
    seg = fLinkSeg[seg_t2_e][orient_t2_e];
    fLinkSeg[seg][Turn(fOrient[seg])] = seg_t1_s;
  }

  if( flag_t2s_t1e == 1 ){
    fLinkSeg[seg_t1_e][orient_t1_e] = seg_t2_e;
  }
  else
  {
    seg_t1_e = fNumOfSeg++;
    orient_t1_e = orient_t2_s;
    fLink[ t1_e ][orient_t1_e] = -1;
    fLink[ fCitySeg[seg_t2_s][Turn(orient_t2_s)] ][Turn(orient_t1_e)] = -1;
    fOrient[seg_t1_e] = orient_t1_e;
    fSizeSeg[seg_t1_e] = length_t1e_seg;
    fCitySeg[seg_t1_e][orient_t1_e] = t1_e;   
    fCitySeg[seg_t1_e][Turn(orient_t1_e)] = fCitySeg[seg_t2_s][Turn(orient_t2_s)];
    fLinkSeg[seg_t1_e][orient_t1_e] = seg_t2_e;
    fLinkSeg[seg_t1_e][Turn(orient_t1_e)] = fLinkSeg[seg_t2_s][Turn(orient_t2_s)];
    seg = fLinkSeg[seg_t2_s][Turn(orient_t2_s)];
    fLinkSeg[seg][fOrient[seg]] = seg_t1_e;
  }

  fLink[t2_e][orient_t2_e] = -1;
  fSizeSeg[seg_t2_e] -= length_t1s_seg;
  fCitySeg[seg_t2_e][orient_t2_e] = t2_e;
  fLinkSeg[seg_t2_e][orient_t2_e] = seg_t1_e;
  fLink[t2_s][Turn(orient_t2_s)] = -1;
  fSizeSeg[seg_t2_s] -= length_t1e_seg;
  fCitySeg[seg_t2_s][Turn(orient_t2_s)] = t2_s;
  fLinkSeg[seg_t2_s][Turn(orient_t2_s)] = seg_t1_s;

  seg = seg_t1_e;
  while(1)
  {
    fOrient[seg] = Turn(fOrient[seg]); 
    if( seg == seg_t1_s )
      break;
    seg = fLinkSeg[seg][fOrient[seg]];
  }
  

  if( fSizeSeg[seg_t2_e] < length_t1s_seg )
  {  
    seg = fLinkSeg[seg_t2_e][Turn(fOrient[seg_t2_e])];
    fLinkSeg[seg][fOrient[seg]] = seg_t1_s;
    seg = fLinkSeg[seg_t2_e][fOrient[seg_t2_e]];
    fLinkSeg[seg][Turn(fOrient[seg])] = seg_t1_s;
    seg = fLinkSeg[seg_t1_s][Turn(fOrient[seg_t1_s])];
    fLinkSeg[seg][fOrient[seg]] = seg_t2_e;
    seg = fLinkSeg[seg_t1_s][fOrient[seg_t1_s]];
    fLinkSeg[seg][Turn(fOrient[seg])] = seg_t2_e;
    
    std::swap( fOrient[seg_t2_e], fOrient[seg_t1_s] );
    std::swap( fSizeSeg[seg_t2_e], fSizeSeg[seg_t1_s] );
    std::swap( fCitySeg[seg_t2_e][0], fCitySeg[seg_t1_s][0] );
    std::swap( fCitySeg[seg_t2_e][1], fCitySeg[seg_t1_s][1] );
    std::swap( fLinkSeg[seg_t2_e][0], fLinkSeg[seg_t1_s][0] );
    std::swap( fLinkSeg[seg_t2_e][1], fLinkSeg[seg_t1_s][1] );
    std::swap( seg_t2_e, seg_t1_s );
  }

  if( fSizeSeg[seg_t2_s] < length_t1e_seg )
  {  
    seg = fLinkSeg[seg_t2_s][Turn(fOrient[seg_t2_s])];
    fLinkSeg[seg][fOrient[seg]] = seg_t1_e;
    seg = fLinkSeg[seg_t2_s][fOrient[seg_t2_s]];
    fLinkSeg[seg][Turn(fOrient[seg])] = seg_t1_e;
    seg = fLinkSeg[seg_t1_e][Turn(fOrient[seg_t1_e])];
    fLinkSeg[seg][fOrient[seg]] = seg_t2_s;
    seg = fLinkSeg[seg_t1_e][fOrient[seg_t1_e]];
    fLinkSeg[seg][Turn(fOrient[seg])] = seg_t2_s;

    std::swap( fOrient[seg_t2_s], fOrient[seg_t1_e] );
    std::swap( fSizeSeg[seg_t2_s], fSizeSeg[seg_t1_e] );
    std::swap( fCitySeg[seg_t2_s][0], fCitySeg[seg_t1_e][0] );
    std::swap( fCitySeg[seg_t2_s][1], fCitySeg[seg_t1_e][1] );
    std::swap( fLinkSeg[seg_t2_s][0], fLinkSeg[seg_t1_e][0] );
    std::swap( fLinkSeg[seg_t2_s][1], fLinkSeg[seg_t1_e][1] );
    std::swap( seg_t2_s, seg_t1_e );
  }


  while( fNumOfSeg > fFixNumOfSeg )
  {
    if( fSizeSeg[ fLinkSeg[fNumOfSeg-1][0] ] < 
        fSizeSeg[ fLinkSeg[fNumOfSeg-1][1] ] )  
      this->CombineSeg( fLinkSeg[fNumOfSeg-1][0], fNumOfSeg-1 );
    else 
      this->CombineSeg( fLinkSeg[fNumOfSeg-1][1], fNumOfSeg-1 );
  }

  int ordSeg = 0;
  seg = 0;

  while(1)
  {
    fOrdSeg[seg] = ordSeg;
    ++ordSeg;

    seg = fLinkSeg[seg][ fOrient[seg] ];
    if( seg == 0 )
      break;
  }

  return;
}


void TKopt::CombineSeg( int segL, int segS )
{
  int seg;
  int t_s, t_e, direction;
  int ord;
  int increment;
  int curr, next;

  if( fLinkSeg[segL][fOrient[segL]] == segS ){ 
    fLink[fCitySeg[segL][fOrient[segL]]][fOrient[segL]] = 
    fCitySeg[segS][Turn(fOrient[segS])]; 

    fLink[fCitySeg[segS][Turn(fOrient[segS])]][Turn(fOrient[segS])] = fCitySeg[segL][fOrient[segL]];
    ord = fOrdCity[fCitySeg[segL][fOrient[segL]]]; 

    fCitySeg[segL][fOrient[segL]] = fCitySeg[segS][fOrient[segS]]; 
    fLinkSeg[segL][fOrient[segL]] = fLinkSeg[segS][fOrient[segS]]; 
    seg = fLinkSeg[segS][fOrient[segS]]; 
    fLinkSeg[seg][Turn(fOrient[seg])] = segL;

    t_s = fCitySeg[segS][Turn(fOrient[segS])];
    t_e = fCitySeg[segS][fOrient[segS]];
    direction = fOrient[segS];


    if( fOrient[segL] == 1 )
      increment = 1;
    else 
      increment = -1;
  }
  else{
    assert( fLinkSeg[segL][Turn(fOrient[segL])] == segS );
    fLink[fCitySeg[segL][Turn(fOrient[segL])]][Turn(fOrient[segL])] = 
    fCitySeg[segS][fOrient[segS]]; 

    fLink[fCitySeg[segS][fOrient[segS]]][fOrient[segS]] = fCitySeg[segL][Turn(fOrient[segL])];
    ord = fOrdCity[fCitySeg[segL][Turn(fOrient[segL])]]; 

    fCitySeg[segL][Turn(fOrient[segL])] = fCitySeg[segS][Turn(fOrient[segS])]; 
    fLinkSeg[segL][Turn(fOrient[segL])] = fLinkSeg[segS][Turn(fOrient[segS])]; 
    seg = fLinkSeg[segS][Turn(fOrient[segS])]; 
    fLinkSeg[seg][fOrient[seg]] = segL;

    t_s = fCitySeg[segS][fOrient[segS]];
    t_e = fCitySeg[segS][Turn(fOrient[segS])];
    direction = Turn(fOrient[segS]);


    if( fOrient[segL] == 1 )
      increment = -1;
    else 
      increment = 1;
  }
  curr = t_s;
  ord = ord + increment;

  while(1)
  {
    fSegCity[curr] = segL;
    fOrdCity[curr] = ord;

    next = fLink[curr][direction];
    if( fOrient[segL] != fOrient[segS] )
      std::swap( fLink[curr][0], fLink[curr][1] );

    if( curr == t_e )
      break;
    curr = next;
    ord += increment;
  }
  fSizeSeg[segL] += fSizeSeg[segS];
  --fNumOfSeg;
}



void TKopt::CheckDetail()
{
  int seg, seg_p, seg_n;
  int ord, ord_p, ord_n;
  int orient;
  int curr;

  for( int s = 0; s < fNumOfSeg; ++s ){

    seg = s;
    orient = fOrient[ seg ];
    seg_p = fLinkSeg[ seg ][ this->Turn(orient) ];
    seg_n = fLinkSeg[ seg ][ orient ];

    ord = fOrdSeg[ seg ];
    ord_p = ord - 1 ;
    if( ord_p < 0 ) 
      ord_p = fNumOfSeg - 1;
    ord_n = ord + 1;
    if( ord_n >= fNumOfSeg ) 
      ord_n = 0; 

    assert( ord_p == fOrdSeg[seg_p] ); 
    assert( ord_n == fOrdSeg[seg_n] );

    curr = fCitySeg[ s ][ 0 ];
    int count = 0;

    while(1)
    {
      ++count; 
      if( curr == fCitySeg[ s ][1] )
	break;
      curr = fLink[curr][1];
      assert( curr != -1 );
    }    
    assert( count == fSizeSeg[s] ); 
  }

  
  int t;
  int t_n, t_p, t_s, t_e;

  for( t = 0; t < fN; ++t )
  {
    seg = fSegCity[ t ];
    t_s = fCitySeg[ seg ][ 0 ]; 
    t_e = fCitySeg[ seg ][ 1 ]; 

    t_p = fLink[ t ][ 0 ];      
    t_n = fLink[ t ][ 1 ];

    if( t == t_s ){
      assert( t_p == -1 ); 
    }
    else{
      assert( t_p != -1 );       
      assert( t == fLink[ t_p ][ 1 ] );      
      assert( seg == fSegCity[ t_p ] );      
      assert( fOrdCity[ t ] == fOrdCity[ t_p ] + 1 );
    } 

    if( t == t_e ){
      assert( t_n == -1 ); 
    }
    else{
      assert( t_n != -1 );       
      assert( t == fLink[ t_n ][ 0 ] );      
      assert( seg == fSegCity[ t_n ] );      
      assert( fOrdCity[ t ] == fOrdCity[ t_n ] - 1 );
    } 
  }
}


void TKopt::CheckValid()
{
  std::vector<int> vu( fN, 0 );
  int t = 0;

  for( int count = 0; count < fN; ++count ){
    if( vu[ t ] != 0 ) break;
    vu[ t ] = 1;
    t = this->GetNext( t );
  }

  bool valide = ( t == 0 );
  for( int i = 0; i < fN; ++i )  
    if( vu[ i ] == 0 )
      valide = false;

  if( !valide ){
    printf( "Invalid \n" ); fflush( stdout );
    assert( 1 == 2 );
  }
}


/* fEvaluationValue n'est pas calculee : elle l'est par DoIt, apres le 2-opt */
void TKopt::MakeRandSol( TIndi& indi )
{
  int r;

  for( int j = 0; j < fN; ++j ) 
    fB[j] = j;

  for( int i = 0; i < fN; ++i )
  {  
    r = RandMod(fN-i);
    fGene[i] = fB[r];
    fB[r] = fB[fN-i-1];
  }
   
  for( int j2 = 1 ; j2 < fN-1; ++j2 )
  {
    indi.fLink[fGene[j2]][0] = fGene[j2-1];
    indi.fLink[fGene[j2]][1] = fGene[j2+1];
  }
  indi.fLink[fGene[0]][0] = fGene[fN-1];
  indi.fLink[fGene[0]][1] = fGene[1];  
  indi.fLink[fGene[fN-1]][0] = fGene[fN-2];
  indi.fLink[fGene[fN-1]][1] = fGene[0]; 
}

