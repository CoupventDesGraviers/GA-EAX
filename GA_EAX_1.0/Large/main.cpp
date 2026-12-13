#ifndef __ENVIRONMENT__
#include "env.h"
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* usage : jikken <essais> <prefixe> <N_pop> <N_ch> <instance.tsp> [population initiale] [options]
   options :
     --seed N        graine (1111 par defaut, celle du code d'origine)
     --max-gen N     arret apres N generations
     --time-limit S  arret apres S secondes de temps reel par essai (initialisation comprise)
     --write-pop     population finale de chaque essai dans <prefixe>_POP_<essai>
     --start-stage2  commencer directement au Stage II (Block2), pour reprendre une population sauvegardee
     --checkpoint-interval S   toutes les S secondes : meilleur tour dans <prefixe>_Checkpoint.tour (+ .log)
     --pop-snapshot  a chaque sauvegarde, aussi la population dans <prefixe>_POP_snapshot (ancienne : .prev)
   Options non exactes (autre trajectoire que le code de Nagata) :
     --g7            candidats du 2-opt et premier passage du recollage : graphe des 7 plus proches voisins
                     mutuels (ex-aequo compris) au lieu des rangs 1 a 49 et 1 a 9
     --g7-min K      --g7, et les villes de moins de K voisins G7 completees par leurs plus proches voisins
     --graph F       comme --g7, avec le graphe des candidats du fichier F (Concorde : "n m" puis "u v poids")
     --hilbert       villes renumerotees selon une courbe de Hilbert (implique --rand30) ; fichiers inchanges
     --rand30        tirages Rand() sur 30 bits quand n > 32768 (identique a Nagata jusqu'a 32768 villes)
     --2opt-rapide     2-opt initial sans la chasse des villes actives (O(N^2) chez Nagata)
   Chaque ligne de generation donne aussi " t=" : temps reel depuis le debut de l'essai.
*/

static void Usage( const char* prog )
{
  fprintf( stderr, "usage : %s <essais> <prefixe> <N_pop> <N_ch> <instance.tsp> [population initiale] [options]\n"
                   "options : --seed N, --max-gen N, --time-limit S, --write-pop,\n"
                   "          --checkpoint-interval S, --pop-snapshot, --start-stage2,\n"
                  "          non exactes : --2opt-rapide, --rand30, --g7, --g7-min K, --graph F,\n"
                   "          --hilbert\n", prog );
  exit( 2 );
}


int main( int argc, char* argv[] )
{
  if( argc < 6 )
    Usage( argv[0] );

  int maxNumOfTrial;
  
  sscanf( argv[1], "%d", &maxNumOfTrial );
  char* dstFile = argv[2];
  
  TEnvironment* gEnv = NULL;
  gEnv = new TEnvironment();

  int d;
  sscanf( argv[3], "%d", &d );
  gEnv->fNumOfPop = d;
  sscanf( argv[4], "%d", &d );
  gEnv->fNumOfKids = d;
  gEnv->fFileNameTSP = argv[5];
  gEnv->fFileNameInitPop = NULL;

  int seed = 1111;
  bool writePop = false, popSnapshot = false;
  for( int a = 6; a < argc; ++a ){
    if( strcmp( argv[a], "--seed" ) == 0 && a + 1 < argc )
      seed = atoi( argv[++a] );
    else if( strcmp( argv[a], "--max-gen" ) == 0 && a + 1 < argc )
      gEnv->fMaxGen = atoi( argv[++a] );
    else if( strcmp( argv[a], "--time-limit" ) == 0 && a + 1 < argc )
      gEnv->fTimeLimitSec = atof( argv[++a] );
    else if( strcmp( argv[a], "--write-pop" ) == 0 )
      writePop = true;
    else if( strcmp( argv[a], "--checkpoint-interval" ) == 0 && a + 1 < argc )
      gEnv->fCheckpointIntervalSec = atoll( argv[++a] );
    else if( strcmp( argv[a], "--start-stage2" ) == 0 )
      gEnv->fStartStage2 = true;
    else if( strcmp( argv[a], "--g7" ) == 0 ){
      if( gEnv->fG7Min < 0 ) gEnv->fG7Min = 0;
    }
    else if( strcmp( argv[a], "--g7-min" ) == 0 && a + 1 < argc )
      gEnv->fG7Min = atoi( argv[++a] );
    else if( strcmp( argv[a], "--graph" ) == 0 && a + 1 < argc )
      gEnv->fGraphFile = argv[++a];
    else if( strcmp( argv[a], "--hilbert" ) == 0 ){
      gEnv->fHilbert = true;
      gRand30 = true;     /* sinon les departs Rand() % n < 32768 tombent dans une seule zone du plan */
    }
    else if( strcmp( argv[a], "--rand30" ) == 0 )
      gRand30 = true;
    else if( strcmp( argv[a], "--2opt-rapide" ) == 0 )
      gEnv->fKoptRapide = true;
    else if( strcmp( argv[a], "--pop-snapshot" ) == 0 )
      popSnapshot = true;
    else if( strncmp( argv[a], "--", 2 ) == 0 ){
      fprintf( stderr, "option inconnue ou incomplete : %s\n", argv[a] );
      Usage( argv[0] );
    }
    else if( gEnv->fFileNameInitPop == NULL )
      gEnv->fFileNameInitPop = argv[a];
    else
      Usage( argv[0] );
  }

  if( gEnv->fCheckpointIntervalSec > 0 ){
    gEnv->fCheckpointFile = new char[ strlen( dstFile ) + 32 ];
    sprintf( gEnv->fCheckpointFile, "%s_Checkpoint.tour", dstFile );
    if( popSnapshot ){
      gEnv->fPopSnapshotFile = new char[ strlen( dstFile ) + 32 ];
      sprintf( gEnv->fPopSnapshotFile, "%s_POP_snapshot", dstFile );
    }
  }
  else if( popSnapshot ){
    fprintf( stderr, "--pop-snapshot demande --checkpoint-interval\n" );
    return 2;
  }

  InitURandom( seed );   /* InitURandom() du code d'origine = InitURandom( 1111 ) */
  InitSort();     /* tSort restait NULL : ses methodes etaient appelees sur un pointeur nul */

  gEnv->Define();
  
  for( int n = 0; n < maxNumOfTrial; ++n )
  { 
    gEnv->DoIt();

    gEnv->PrintOn( n, dstFile );       
    gEnv->WriteBest( dstFile );  
    if( writePop )
      gEnv->WritePop( n, dstFile );
  }

  delete gEnv;
  return 0;
}
