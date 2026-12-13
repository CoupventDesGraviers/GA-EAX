#ifndef __ENVIRONMENT__
#include "env.h"
#endif

#include <math.h> 
#include <chrono>

/* temps reel en secondes (steady_clock : pas de debordement sur des runs de plusieurs jours, contrairement a
   clock(), qui mesure de plus le temps processeur sous Linux) */
static double NowWallSecs()
{
  return std::chrono::duration<double>( std::chrono::steady_clock::now().time_since_epoch() ).count();
}
     
void MakeRandSol( TEvaluator* eval , TIndi& indi );
void Make2optSol( TEvaluator* eval , TIndi& indi );

TEnvironment::TEnvironment()
{
  fEvaluator = new TEvaluator();
  fPrevBestValue = 0;     /* valeur de tBest.fEvaluationValue a la construction de TIndi */
  fStartStage2 = false;
  fKoptRapide = false;
  fG7Min = -1;
  fGraphFile = NULL;
  fHilbert = false;
  fMaxGen = 0;
  fTimeLimitSec = 0.0;
  fCheckpointIntervalSec = 0;
  fCheckpointFile = NULL;
  fPopSnapshotFile = NULL;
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

  tCross = new TCross( N );
  tCross->eval = fEvaluator;                 
  tCross->fNumOfPop = fNumOfPop;             

  tKopt = new TKopt( N );
  tKopt->eval = fEvaluator;
  tKopt->SetInvNearList();
  tKopt->fRapide = fKoptRapide;

  fEdgeFreq.Alloc( N, fEvaluator->fNearNumMax+1 ); // Large
}


void TEnvironment::DoIt()
{
  this->fTimeStart = clock();   
  fWallStart = NowWallSecs();
  fLastCheckpointSecs = fWallStart;

  if( fFileNameInitPop == NULL )
    this->InitPop();                       
  else
    this->ReadPop( fFileNameInitPop );     

  this->fTimeInit = clock();    

  this->Init();
  this->GetEdgeFreq();

  while( 1 )
 {
    this->SetAverageBest();
    printf( "%d: %d %lf t=%.3f\n", fCurNumOfGen, fBestValue, fAverageValue, NowWallSecs() - fWallStart );
    fflush( stdout );

    if( fCheckpointIntervalSec > 0 && NowWallSecs() - fLastCheckpointSecs >= (double)fCheckpointIntervalSec ){
      this->WriteCheckpoint();
      fLastCheckpointSecs = NowWallSecs();
    }

    if( this->TerminationCondition() ) break;

    this->SelectForMating();

    for( int s =0; s < fNumOfPop; ++s )
    {
      this->GenerateKids( s );     
      this->SelectForSurvival( s ); 
    }
    ++fCurNumOfGen;
  }

  tBest = tCurPop[ fBestIndex ];   /* meilleur de la derniere generation, comme dans le code d'origine */
  this->fTimeEnd = clock();   
}
 
/* See Section 2.2 */
void TEnvironment::Init()
{
  fAccumurateNumCh = 0;
  fCurNumOfGen = 0;
  fStagBest = 0;
  fMaxStagBest = 0;
  fStage = 1;          /* Stage I */
  fFlagC[ 0 ] = 4;     /* Diversity preservation: 1:Greedy, 2:--- , 3:Distance, 4:Entropy (see Section 4) */
  fFlagC[ 1 ] = 1;     /* Eset Type: 1:Single-AB, 2:Block2 (see Section 3) */ 
  if( fStartStage2 ){  /* reprise du Stage II depuis une population sauvegardee */
    fStage = 2;
    fFlagC[ 1 ] = 2;
    fCurNumOfGen1 = 0;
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

  if( fStage == 1 ) /* Stage I */      
  {
    if( fStagBest == int(1500/fNumOfKids) && fMaxStagBest == 0 ){ /* 1500/N_ch (See Section 2.2) */
      fMaxStagBest =int( fCurNumOfGen / 10 );                  /* fMaxStagBest = G/10 (See Section 2.2) */
    } 
    else if( fMaxStagBest != 0 && fMaxStagBest <= fStagBest ){ /* Terminate Stage I (proceed to Stage II) */
      fStagBest = 0;
      fMaxStagBest = 0;
      fCurNumOfGen1 = fCurNumOfGen;
      fFlagC[ 1 ] = 2; 
      fStage = 2;      
    }
    return false;
  }

  if( fStage == 2 ){ /* Stage II */
    if( fStagBest == int(1500/fNumOfKids) && fMaxStagBest == 0 ){ /* 1500/N_ch (See Section 2.2) */
      fMaxStagBest = int( (fCurNumOfGen - fCurNumOfGen1) / 10 ); /* fMaxStagBest = G/10 (See Section 2.2) */
    } 
    else if( fMaxStagBest != 0 && fMaxStagBest <= fStagBest ){ /* Terminate Stage II and GA */
      return true;
    }

    return false;
  }
  return false;   /* inatteignable (fStage vaut 1 ou 2) ; sans lui, comportement indefini selon C++ */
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
     est faite seulement quand tBest est lu : fin de l'essai (DoIt) et points de controle. */
  fPrevBestValue = fBestValue;
  fAverageValue /= (double)fNumOfPop;

  if( fBestValue < stockBest ){
    fStagBest = 0;
    fBestNumOfGen = fCurNumOfGen;
    fBestAccumeratedNumCh = fAccumurateNumCh;
  }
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
  tRand->Permutation( fIndexForMating, fNumOfPop, fNumOfPop ); 
  fIndexForMating[ fNumOfPop ] = fIndexForMating[ 0 ];
}

void TEnvironment::SelectForSurvival( int s )
{
}


void TEnvironment::GenerateKids( int s )
{
  tCross->SetParents( tCurPop[fIndexForMating[s]], tCurPop[fIndexForMating[s+1]], fFlagC, fNumOfKids );  
  
  /* Note: tCurPop[fIndexForMating[s]] is replaced with a best offspring solutions in tCorss->DoIt(). 
     fEegeFreq[][] is also updated there. */
  tCross->DoIt( tCurPop[fIndexForMating[s]], tCurPop[fIndexForMating[s+1]], fNumOfKids, 1, fFlagC, fEdgeFreq );

  fAccumurateNumCh += tCross->fNumOfGeneratedCh;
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


void TEnvironment::PrintOn( int n, char* dstFile ) 
{
  printf( "n = %d val = %d Gen = %d Time = %d %d\n" , 
	  n, 
	  tBest.fEvaluationValue, 
	  fCurNumOfGen, 
	  (int)((double)(this->fTimeInit - this->fTimeStart)/(double)CLOCKS_PER_SEC), 
	  (int)((double)(this->fTimeEnd - this->fTimeStart)/(double)CLOCKS_PER_SEC) );
  fflush(stdout);

  FILE *fp;
  char filename[ 4096 ];
  snprintf( filename, sizeof( filename ), "%s_Result", dstFile );
  fp = fopen( filename, "a");
  
  fprintf( fp, "%d %d %d %d %d\n" , 
	   n, 
	   tBest.fEvaluationValue, 
	   fCurNumOfGen, 
	   (int)((double)(this->fTimeInit - this->fTimeStart)/(double)CLOCKS_PER_SEC), 
	   (int)((double)(this->fTimeEnd - this->fTimeStart)/(double)CLOCKS_PER_SEC) );
  
  fclose( fp );
}


void TEnvironment::WriteBest( char* dstFile ) 
{
  FILE *fp;
  char filename[ 4096 ];
  snprintf( filename, sizeof( filename ), "%s_BestSol", dstFile );
  fp = fopen( filename, "a");
  
  fEvaluator->WriteTo( fp, tBest );

  fclose( fp );
}


void TEnvironment::WritePop( int n, char* dstFile ) 
{
  FILE *fp;
  char filename[ 4096 ];
  snprintf( filename, sizeof( filename ), "%s_POP_%d", dstFile, n );
  fp = fopen( filename, "w");

  for( int s = 0; s < fNumOfPop; ++s )
    fEvaluator->WriteTo( fp, tCurPop[ s ] );

  fclose( fp );
}


void TEnvironment::ReadPop( char* fileName )
{
  FILE* fp;

  if( ( fp = fopen( fileName, "r" ) ) == NULL ){
    printf( "Read Error1\n"); 
    fflush( stdout );
    exit( 1 );
  }

  for ( int i = 0; i < fNumOfPop; ++i ){ 
    if( fEvaluator->ReadFrom( fp, tCurPop[ i ] ) == false ){
      printf( "Read Error2\n"); 
      fflush( stdout );
      exit( 1 );
    }
    fEvaluator->TranceLinkOrder( tCurPop[ i ] );  // Large
  }
  fclose( fp );
}


/* fCheckpointFile : dernier meilleur tour (ecrase) ; <fCheckpointFile>.log : une ligne par sauvegarde */
void TEnvironment::WriteCheckpoint()
{
  tBest = tCurPop[ fBestIndex ];
  FILE* fp = fopen( fCheckpointFile, "w" );
  if( fp != NULL ){
    fEvaluator->WriteTo( fp, tBest );
    fclose( fp );
  }

  char logname[ 4096 ];
  snprintf( logname, sizeof( logname ), "%s.log", fCheckpointFile );
  FILE* lp = fopen( logname, "a" );
  if( lp != NULL ){
    fprintf( lp, "elapsed=%.3fh gen=%d stage=%d best=%d avg=%.3f\n",
             ( NowWallSecs() - fWallStart ) / 3600.0, fCurNumOfGen, fStage, fBestValue, fAverageValue );
    fclose( lp );
  }
  fprintf( stderr, "checkpoint written: %s (gen=%d best=%d)\n", fCheckpointFile, fCurNumOfGen, fBestValue );
  fflush( stderr );

  if( fPopSnapshotFile != NULL )
    this->WritePopSnapshot();
}


/* La nouvelle population est complete sur disque (.tmp) avant de toucher a l'ancienne, gardee en .prev :
   un arret a tout moment laisse au moins une population lisible. Un echec d'ecriture est signale, le run
   continue. */
void TEnvironment::WritePopSnapshot()
{
  char tmpName[ 4096 ], prevName[ 4096 ];
  snprintf( tmpName, sizeof( tmpName ), "%s.tmp", fPopSnapshotFile );
  snprintf( prevName, sizeof( prevName ), "%s.prev", fPopSnapshotFile );

  FILE* fp = fopen( tmpName, "w" );
  bool ok = ( fp != NULL );
  if( ok ){
    for( int s = 0; s < fNumOfPop; ++s )
      fEvaluator->WriteTo( fp, tCurPop[ s ] );
    ok = ( ferror( fp ) == 0 );
    if( fclose( fp ) != 0 ) ok = false;
  }
  if( !ok ){
    fprintf( stderr, "population snapshot FAILED: %s\n", tmpName );
    fflush( stderr );
    remove( tmpName );
    return;
  }

  remove( prevName );
  rename( fPopSnapshotFile, prevName );    /* echoue sans consequence a la premiere sauvegarde */
  if( rename( tmpName, fPopSnapshotFile ) != 0 ){
    fprintf( stderr, "population snapshot rename FAILED: %s\n", tmpName );
    fflush( stderr );
    return;
  }
  fprintf( stderr, "population snapshot written: %s (gen=%d stage=%d best=%d)\n",
           fPopSnapshotFile, fCurNumOfGen, fStage, fBestValue );
  fflush( stderr );
}
