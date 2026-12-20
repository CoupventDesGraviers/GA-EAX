#include "env.h"
#include "rand.h"

#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <filesystem>
#include <string>
#include <system_error>
#include <vector>

/* usage : jikken <essais> <prefixe> <N_pop> <N_ch> <instance.tsp> [population initiale] [options]
   options :
     --seed N        graine (1111 par defaut, celle du code d'origine)
     --max-gen N     arret apres N generations (0 : pas de limite)
     --time-limit S  arret apres S secondes de temps reel par essai (initialisation comprise ; 0 : pas de limite)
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
     --2opt-rapide   2-opt initial sans la chasse des villes actives (O(N^2) chez Nagata)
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


/* entier >= mini, sinon message et arret */
static int Entier( const char* texte, const char* nom, int mini )
{
  char* fin;
  long long v = strtoll( texte, &fin, 10 );
  if( fin == texte || *fin != '\0' || v < mini || v > INT_MAX ){
    fprintf( stderr, "%s : entier >= %d attendu, \"%s\" recu\n", nom, mini, texte );
    exit( 2 );
  }
  return (int)v;
}


/* Le dossier du prefixe existe-t-il et est-il inscriptible ? Verifie au depart : sinon l'echec n'apparaitrait qu'a
   la fin du run. Le fichier d'essai est cree en exclusivite ("x" : echoue s'il existe deja), donc jamais un fichier de
   l'utilisateur ; il est supprime aussitot. */
static void VerifieSortie( const char* dstFile )
{
  for( int k = 0; k < 1000; ++k ){
    const std::string name = std::string( dstFile ) + "_essai" + std::to_string( k ) + ".tmp";
    FILE* fp = fopen( name.c_str(), "wx" );
    if( fp != NULL ){
      fclose( fp );
      remove( name.c_str() );
      return;
    }
    if( errno != EEXIST ) break;
  }
  fprintf( stderr, "cannot write %s* (missing directory ?)\n", dstFile );
  exit( 1 );
}


/* Chaque essai relit la population initiale : avec plusieurs essais, aucun fichier ecrit (ou renomme : .tmp) avant le
   dernier ne doit etre ce fichier (les essais suivants partiraient d'une population deja evoluee, ou absente). */
static void VerifieInitPop( const char* initPop, const char* dstFile, int essais, bool writePop, bool popSnapshot )
{
  const std::string base = std::string( dstFile ) + "_POP_";
  std::vector<std::string> sorties;
  for( int n = 0; writePop && n < essais - 1; ++n ) sorties.push_back( base + std::to_string( n ) );
  if( popSnapshot && essais > 1 ){
    sorties.push_back( base + "snapshot" );
    sorties.push_back( base + "snapshot.prev" );
  }
  for( const std::string& s : sorties ){
    std::error_code ec;
    if( std::filesystem::equivalent( initPop, s, ec ) || std::filesystem::equivalent( initPop, s + ".tmp", ec ) ){
      fprintf( stderr, "%s : population initiale de tous les essais, mais serait ecrasee par ce run\n", initPop );
      exit( 2 );
    }
  }
}


int main( int argc, char* argv[] )
{
  if( argc < 6 )
    Usage( argv[0] );

  const int maxNumOfTrial = Entier( argv[1], "essais", 0 );
  const char* dstFile = argv[2];
  
  TEnvironment* gEnv = new TEnvironment();
  gEnv->fNumOfPop = Entier( argv[3], "N_pop", 1 );
  gEnv->fNumOfKids = Entier( argv[4], "N_ch", 1 );
  gEnv->fFileNameTSP = argv[5];

  int seed = 1111;
  bool writePop = false, popSnapshot = false;
  for( int a = 6; a < argc; ++a ){
    if( strcmp( argv[a], "--seed" ) == 0 && a + 1 < argc )
      seed = Entier( argv[++a], "--seed", INT_MIN );
    else if( strcmp( argv[a], "--max-gen" ) == 0 && a + 1 < argc )
      gEnv->fMaxGen = Entier( argv[++a], "--max-gen", 0 );
    else if( strcmp( argv[a], "--time-limit" ) == 0 && a + 1 < argc ){
      char* fin;
      gEnv->fTimeLimitSec = strtod( argv[++a], &fin );
      if( fin == argv[a] || *fin != '\0' || !( gEnv->fTimeLimitSec >= 0.0 ) ){
        fprintf( stderr, "--time-limit : nombre de secondes attendu, \"%s\" recu\n", argv[a] );
        return 2;
      }
    }
    else if( strcmp( argv[a], "--write-pop" ) == 0 )
      writePop = true;
    else if( strcmp( argv[a], "--checkpoint-interval" ) == 0 && a + 1 < argc )
      gEnv->fCheckpointIntervalSec = Entier( argv[++a], "--checkpoint-interval", 0 );
    else if( strcmp( argv[a], "--start-stage2" ) == 0 )
      gEnv->fStartStage2 = true;
    else if( strcmp( argv[a], "--g7" ) == 0 ){
      if( gEnv->fG7Min < 0 ) gEnv->fG7Min = 0;
    }
    else if( strcmp( argv[a], "--g7-min" ) == 0 && a + 1 < argc )
      gEnv->fG7Min = Entier( argv[++a], "--g7-min", 0 );
    else if( strcmp( argv[a], "--graph" ) == 0 && a + 1 < argc )
      gEnv->fGraphFile = argv[++a];
    else if( strcmp( argv[a], "--hilbert" ) == 0 )
      gEnv->fHilbert = true;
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
    gEnv->fCheckpointFile = std::string( dstFile ) + "_Checkpoint.tour";
    if( popSnapshot )
      gEnv->fPopSnapshotFile = std::string( dstFile ) + "_POP_snapshot";
  }
  else if( popSnapshot ){
    fprintf( stderr, "--pop-snapshot demande --checkpoint-interval\n" );
    return 2;
  }

  VerifieSortie( dstFile );
  if( gEnv->fFileNameInitPop != NULL )
    VerifieInitPop( gEnv->fFileNameInitPop, dstFile, maxNumOfTrial, writePop, popSnapshot );

  InitURandom( seed );   /* 1111 : graine fixe du code d'origine */

  gEnv->Define();

  bool ok = true;     /* un resultat non ecrit est signale aussi par le code de sortie */
  for( int n = 0; n < maxNumOfTrial; ++n )
  { 
    gEnv->DoIt();

    if( !gEnv->PrintOn( n, dstFile ) ) ok = false;
    if( !gEnv->WriteBest( dstFile ) ) ok = false;
    if( writePop && !gEnv->WritePop( n, dstFile ) ) ok = false;
  }

  delete gEnv;
  return ok ? 0 : 1;
}
