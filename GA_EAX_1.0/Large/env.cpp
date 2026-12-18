#include "env.h"
#include "rand.h"

#include <stdio.h>
#include <stdlib.h>
#include <chrono>

/* temps reel en secondes (steady_clock : pas de debordement sur des runs de plusieurs jours, contrairement a
   clock(), qui mesure de plus le temps processeur sous Linux) */
static double NowWallSecs()
{
  return std::chrono::duration<double>( std::chrono::steady_clock::now().time_since_epoch() ).count();
}
     

TEnvironment::TEnvironment()
{
  fEvaluator = new TEvaluator();
  fPrevBestValue = 0;     /* valeur de tBest.fEvaluationValue a la construction de TIndi */
  tCross = NULL;
  tKopt = NULL;
  tCurPop = NULL;
  fIndexForMating = NULL;
  fFileNameInitPop = NULL;
  fStartStage2 = false;
  fKoptRapide = false;
  fG7Min = -1;
  fGraphFile = NULL;
  fHilbert = false;
  fMaxGen = 0;
  fTimeLimitSec = 0.0;
  fCheckpointIntervalSec = 0;
}


TEnvironment::~TEnvironment()
{
  fEdgeFreq.Free();

  delete [] fIndexForMating;
  delete [] tCurPop;
  delete tCross;
  delete tKopt;
  delete fEvaluator;
}


void TEnvironment::Define()
{
  if( fHilbert ) gRand30 = true;   /* sinon les departs Rand() % n < 32768 tombent dans une seule zone du plan */
  fEvaluator->fHilbert = fHilbert;
  fEvaluator->SetInstance( fFileNameTSP );
  if( fGraphFile ) fEvaluator->LoadGraph( fGraphFile, fG7Min > 0 ? fG7Min : 0 );
  else if( fG7Min >= 0 ) fEvaluator->BuildG7( fG7Min );
  int N = fEvaluator->Ncity;

  fIndexForMating = new int [ fNumOfPop + 1 ];  

  tCurPop = new TIndi [ fNumOfPop ];
  for ( int i = 0; i < fNumOfPop; ++i )
    tCurPop[i].Define( N );

  tBest.Define( N );

  tCross = new TCross( fEvaluator, fNumOfPop );

  tKopt = new TKopt( fEvaluator );
  tKopt->fRapide = fKoptRapide;

  fEdgeFreq.Alloc( N, fEvaluator->fNearNumMax+1 ); // Large
}


void TEnvironment::DoIt()
{
  fWallStart = NowWallSecs();
  fLastCheckpointSecs = fWallStart;

  if( fFileNameInitPop == NULL )
    this->InitPop();                       
  else
    this->ReadPop( fFileNameInitPop );     

  fWallInit = NowWallSecs();

  this->Init();
  this->GetEdgeFreq();

  while( 1 )
  {
    this->SetAverageBest();
    printf( "%d: %d %lf t=%.3f\n", fCurNumOfGen, fBestValue, fAverageValue, NowWallSecs() - fWallStart );
    fflush( stdout );

    if( fCheckpointIntervalSec > 0 && NowWallSecs() - fLastCheckpointSecs >= fCheckpointIntervalSec ){
      this->WriteCheckpoint();
      fLastCheckpointSecs = NowWallSecs();
    }

    if( this->TerminationCondition() ) break;

    this->SelectForMating();

    for( int s =0; s < fNumOfPop; ++s )
      this->GenerateKids( s );     
    ++fCurNumOfGen;
  }

  tBest = tCurPop[ fBestIndex ];   /* meilleur de la derniere generation, comme dans le code d'origine */
  fWallEnd = NowWallSecs();
}
 
/* See Section 2.2 */
void TEnvironment::Init()
{
  fCurNumOfGen = 0;
  fStagBest = 0;
  fMaxStagBest = 0;
  fCurNumOfGen1 = 0;
  fStage = 1;          /* Stage I */
  fFlagC[ 0 ] = 4;     /* Diversity preservation: 1:Greedy, 4:Entropy (see Section 4) */
  fFlagC[ 1 ] = 1;     /* Eset Type: 1:Single-AB, 2:Block2 (see Section 3) */ 
  if( fStartStage2 ){  /* reprise du Stage II depuis une population sauvegardee */
    fStage = 2;
    fFlagC[ 1 ] = 2;
  }
} 

/* See Section 2.2 */
bool TEnvironment::TerminationCondition()
{
  if( fTimeLimitSec > 0.0 && NowWallSecs() - fWallStart >= fTimeLimitSec )
    return true;
  if( fMaxGen > 0 && fCurNumOfGen >= fMaxGen )
    return true;

  if ( fAverageValue - fBestValue < 0.001 )  
    return true;

  /* 1500/N_ch, G/10 : see Section 2.2. Nagata teste fStagBest == 1500/N_ch, vrai a une seule generation : si G < 10
     a ce moment (possible seulement a partir de 137 enfants), G/10 = 0, la limite n'etait plus jamais fixee et le run
     pouvait ne pas finir. Jusqu'a 136 enfants, >= donne exactement la meme suite. */
  if( fStagBest >= 1500/fNumOfKids && fMaxStagBest == 0 )
    fMaxStagBest = ( fCurNumOfGen - fCurNumOfGen1 ) / 10; /* G/10, G : generations du Stage */
  else if( fMaxStagBest != 0 && fMaxStagBest <= fStagBest ){
    if( fStage == 2 )           /* Terminate Stage II and GA */
      return true;
    fStagBest = 0;              /* Terminate Stage I (proceed to Stage II) */
    fMaxStagBest = 0;
    fCurNumOfGen1 = fCurNumOfGen;
    fFlagC[ 1 ] = 2; 
    fStage = 2;      
  }
  return false;
}


void TEnvironment::SetAverageBest() 
{
  int stockBest = fPrevBestValue;
  
  fAverageValue = 0.0;
  fBestIndex = 0;
  fBestValue = tCurPop[0].fEvaluationValue;
  
  for(int i = 0; i < fNumOfPop; ++i ){
    fAverageValue += tCurPop[i].fEvaluationValue;
    if( tCurPop[i].fEvaluationValue < fBestValue ){
      fBestIndex = i;
      fBestValue = tCurPop[i].fEvaluationValue;
    }
  }
  
  /* Le code d'origine recopiait ici tCurPop[ fBestIndex ] dans tBest a chaque generation (O(N)). La copie
     est faite une fois, a la fin de l'essai (DoIt). */
  fPrevBestValue = fBestValue;
  fAverageValue /= (double)fNumOfPop;

  if( fBestValue < stockBest )
    fStagBest = 0;
  else ++fStagBest;
}


void TEnvironment::InitPop()
{
  for ( int i = 0; i < fNumOfPop; ++i ){ 
    tKopt->MakeRandSol( tCurPop[ i ] );    /* Make a random tour */
    tKopt->DoIt( tCurPop[ i ] );           /* Apply the local search with the 2-opt neighborhood */ 
    fEvaluator->TranceLinkOrder( tCurPop[ i ] );  // Large 
  }
}


void TEnvironment::SelectForMating()
{
  /* fIndexForMating[] <-- a random permutation of 0, ..., fNumOfPop-1 */
  TRandom::Permutation( fIndexForMating, fNumOfPop );
  fIndexForMating[ fNumOfPop ] = fIndexForMating[ 0 ];
}


void TEnvironment::GenerateKids( int s )
{
  tCross->SetParents( tCurPop[fIndexForMating[s]], tCurPop[fIndexForMating[s+1]], fFlagC, fNumOfKids );  
  
  /* Note: tCurPop[fIndexForMating[s]] is replaced with a best offspring solutions in tCross->DoIt(). 
     fEdgeFreq[][] is also updated there. */
  tCross->DoIt( tCurPop[fIndexForMating[s]], tCurPop[fIndexForMating[s+1]], fNumOfKids, fFlagC, fEdgeFreq );
}


void TEnvironment::GetEdgeFreq()  // Large
{
  int N = fEvaluator->Ncity;
  int k0, k1;
  
  for( int j1 = 0; j1 < N; ++j1 )
    for( int j2 = 0; j2 <= fEvaluator->fNearNumMax; ++j2 ) 
      fEdgeFreq[ j1 ][ j2 ] = 0;

  
  for( int i = 0; i < fNumOfPop; ++i )
  {
    for(int j = 0; j < N; ++j )
    {
      k0 = tCurPop[ i ].fOrder[ j ][ 0 ];      
      k1 = tCurPop[ i ].fOrder[ j ][ 1 ];
      if( k0 != -1 ) 
	++fEdgeFreq[ j ][ k0 ];
      if( k1 != -1 ) 
	++fEdgeFreq[ j ][ k1 ];
    }
  }
}


/* Ouvre un fichier de sortie. Un echec (disque plein, fichier verrouille...) est signale ; le run continue. */
static FILE* OuvreSortie( const std::string& name, const char* mode )
{
  FILE* fp = fopen( name.c_str(), mode );
  if( fp == NULL ){
    fprintf( stderr, "cannot write %s\n", name.c_str() );
    fflush( stderr );
  }
  return fp;
}


/* Ferme un fichier de sortie ; rend false, et le signale, si une ecriture a echoue (disque plein...) */
static bool FermeSortie( FILE* fp, const std::string& name )
{
  bool ok = ( ferror( fp ) == 0 );
  if( fclose( fp ) != 0 ) ok = false;
  if( !ok ){
    fprintf( stderr, "write FAILED: %s\n", name.c_str() );
    fflush( stderr );
  }
  return ok;
}


bool TEnvironment::PrintOn( int n, const char* dstFile )
{
  const int timeInit = (int)( fWallInit - fWallStart ), timeAll = (int)( fWallEnd - fWallStart );

  printf( "n = %d val = %d Gen = %d Time = %d %d\n", n, tBest.fEvaluationValue, fCurNumOfGen, timeInit, timeAll );
  fflush( stdout );

  const std::string name = std::string( dstFile ) + "_Result";
  FILE* fp = OuvreSortie( name, "a" );
  if( fp == NULL ) return false;
  fprintf( fp, "%d %d %d %d %d\n", n, tBest.fEvaluationValue, fCurNumOfGen, timeInit, timeAll );
  return FermeSortie( fp, name );
}


bool TEnvironment::WriteBest( const char* dstFile )
{
  const std::string name = std::string( dstFile ) + "_BestSol";
  FILE* fp = OuvreSortie( name, "a" );
  if( fp == NULL ) return false;
  const bool ok = fEvaluator->WriteTo( fp, tBest );
  return FermeSortie( fp, name ) && ok;
}


/* Ecrit n tours dans <name>.tmp, jamais dans <name> : un arret pendant l'ecriture ne perd pas la version precedente.
   Rend false, et le signale, si l'ecriture echoue. */
bool TEnvironment::WriteTmp( const std::string& name, TIndi* tours, int n )
{
  const std::string tmpName = name + ".tmp";
  FILE* fp = OuvreSortie( tmpName, "w" );
  if( fp == NULL ) return false;
  bool ok = true;
  for( int s = 0; s < n; ++s )
    if( !fEvaluator->WriteTo( fp, tours[ s ] ) ) ok = false;
  if( FermeSortie( fp, tmpName ) && ok ) return true;
  remove( tmpName.c_str() );
  return false;
}


/* <name>.tmp devient <name> ; l'ancien <name> doit avoir ete supprime ou renomme (rename() n'ecrase pas sous Windows) */
static bool RenameTmp( const std::string& name )
{
  if( rename( ( name + ".tmp" ).c_str(), name.c_str() ) == 0 ) return true;
  fprintf( stderr, "rename FAILED: %s.tmp\n", name.c_str() );
  fflush( stderr );
  return false;
}


bool TEnvironment::WritePop( int n, const char* dstFile )
{
  const std::string name = std::string( dstFile ) + "_POP_" + std::to_string( n );
  if( !this->WriteTmp( name, tCurPop, fNumOfPop ) ) return false;
  remove( name.c_str() );
  return RenameTmp( name );
}


void TEnvironment::ReadPop( const char* fileName )
{
  FILE* fp = fopen( fileName, "r" );
  if( fp == NULL ){
    printf( "Cannot open %s\n", fileName ); 
    fflush( stdout );
    exit( 1 );
  }

  for ( int i = 0; i < fNumOfPop; ++i ){ 
    if( fEvaluator->ReadFrom( fp, tCurPop[ i ] ) == false ){
      printf( "%s : tour %d / %d absent or invalid\n", fileName, i+1, fNumOfPop ); 
      fflush( stdout );
      exit( 1 );
    }
    fEvaluator->TranceLinkOrder( tCurPop[ i ] );  // Large
  }
  fclose( fp );
}


/* fCheckpointFile : dernier meilleur tour (remplace) ; <fCheckpointFile>.log : une ligne par sauvegarde */
void TEnvironment::WriteCheckpoint()
{
  bool ok = this->WriteTmp( fCheckpointFile, &tCurPop[ fBestIndex ], 1 );
  if( ok ){
    remove( fCheckpointFile.c_str() );
    ok = RenameTmp( fCheckpointFile );
  }

  FILE* lp = OuvreSortie( fCheckpointFile + ".log", "a" );
  if( lp != NULL ){
    fprintf( lp, "elapsed=%.3fh gen=%d stage=%d best=%d avg=%.3f\n",
             ( NowWallSecs() - fWallStart ) / 3600.0, fCurNumOfGen, fStage, fBestValue, fAverageValue );
    fclose( lp );
  }
  if( ok ){
    fprintf( stderr, "checkpoint written: %s (gen=%d best=%d)\n", fCheckpointFile.c_str(), fCurNumOfGen, fBestValue );
    fflush( stderr );
  }

  if( !fPopSnapshotFile.empty() )
    this->WritePopSnapshot();
}


/* La nouvelle population est complete sur disque (.tmp) avant de toucher a l'ancienne, gardee en .prev :
   un arret a tout moment laisse au moins une population lisible. Un echec d'ecriture est signale, le run
   continue. */
void TEnvironment::WritePopSnapshot()
{
  if( !this->WriteTmp( fPopSnapshotFile, tCurPop, fNumOfPop ) ) return;

  const std::string prevName = fPopSnapshotFile + ".prev";
  remove( prevName.c_str() );
  rename( fPopSnapshotFile.c_str(), prevName.c_str() );    /* echoue sans consequence a la premiere sauvegarde */
  if( !RenameTmp( fPopSnapshotFile ) ) return;
  fprintf( stderr, "population snapshot written: %s (gen=%d stage=%d best=%d)\n",
           fPopSnapshotFile.c_str(), fCurNumOfGen, fStage, fBestValue );
  fflush( stderr );
}
