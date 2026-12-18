// Fichiers ecrits par TEnvironment : relecture d'un instantane de population, sauvegarde precedente intacte quand
// l'ecriture echoue, et dossier de sortie absent signale sans plantage (resultat final compris).
#include "../../env.h"
#include "../../rand.h"
#include <string>
#include <vector>
#if defined(_WIN32)
#include <direct.h>
static int CreeDossier( const std::string& d ) { return _mkdir( d.c_str() ); }
static int OteDossier( const std::string& d ) { return _rmdir( d.c_str() ); }
#else
#include <sys/stat.h>
#include <unistd.h>
static int CreeDossier( const std::string& d ) { return mkdir( d.c_str(), 0777 ); }
static int OteDossier( const std::string& d ) { return rmdir( d.c_str() ); }
#endif

static int erreurs = 0;
static void Verifie( bool ok, const char* quoi )
{
  printf( "%s : %s\n", quoi, ok ? "OK" : "ERREUR" ); fflush( stdout );
  if( !ok ) ++erreurs;
}

static std::string Contenu( const std::string& nom )
{
  std::string s; int c;
  FILE* fp = fopen( nom.c_str(), "rb" );
  if( fp == NULL ) return "(absent)";
  while( ( c = fgetc( fp ) ) != EOF ) s += (char)c;
  fclose( fp );
  return s;
}

int main( int argc, char* argv[] )
{
  if( argc < 2 ) return 2;
  InitURandom( 1111 );
  const std::string base = std::string( argv[ 0 ] ) + "_sauv", ck = base + "_Checkpoint.tour", pop = base + "_POP_snapshot";
  const std::string fichiers[] = { ck, ck + ".log", ck + ".tmp", pop, pop + ".prev", pop + ".tmp", base + "_POP_0" };
  const int nf = sizeof( fichiers ) / sizeof( fichiers[ 0 ] );
  for( int i = 0; i < nf; ++i ) remove( fichiers[ i ].c_str() );

  TEnvironment* env = new TEnvironment();
  env->fNumOfPop = 5; env->fNumOfKids = 10; env->fMaxGen = 3;
  env->fFileNameTSP = argv[ 1 ];
  env->Define();
  env->DoIt();
  env->fCheckpointFile = ck; env->fPopSnapshotFile = pop;

  env->WriteCheckpoint();
  const std::string ck1 = Contenu( ck ), pop1 = Contenu( pop );
  Verifie( ck1.size() > 200 && pop1.size() > 1000, "premiere sauvegarde" );
  env->WritePop( 0, base.c_str() );
  Verifie( Contenu( base + "_POP_0" ) == pop1, "--write-pop = instantane" );

  std::vector<int> val;
  for( int i = 0; i < 5; ++i ) val.push_back( env->tCurPop[ i ].fEvaluationValue );
  env->InitPop();
  env->SetAverageBest();
  env->WriteCheckpoint();
  Verifie( Contenu( pop + ".prev" ) == pop1 && Contenu( pop ) != pop1 && Contenu( ck ) != ck1, "seconde sauvegarde, .prev" );
  env->ReadPop( ( pop + ".prev" ).c_str() );
  bool memes = true;
  for( int i = 0; i < 5; ++i ) if( env->tCurPop[ i ].fEvaluationValue != val[ i ] ) memes = false;
  Verifie( memes, "population relue" );

  /* ecriture impossible : un dossier occupe la place des .tmp */
  const std::string ck2 = Contenu( ck ), pop2 = Contenu( pop );
  CreeDossier( ck + ".tmp" ); CreeDossier( pop + ".tmp" );
  env->WriteCheckpoint();
  Verifie( Contenu( ck ) == ck2 && Contenu( pop ) == pop2 && Contenu( pop + ".prev" ) == pop1, "echec : sauvegardes intactes" );
  OteDossier( ck + ".tmp" ); OteDossier( pop + ".tmp" );

  const std::string absent = base + "_dossier_absent/x";
  Verifie( !env->PrintOn( 0, absent.c_str() ) && !env->WriteBest( absent.c_str() ) && !env->WritePop( 0, absent.c_str() ),
           "dossier absent : echec signale" );
  env->fCheckpointFile = absent + "c"; env->fPopSnapshotFile = absent + "p";
  env->WriteCheckpoint();
  Verifie( true, "dossier absent : pas de plantage" );

  delete env;
  for( int i = 0; i < nf; ++i ) remove( fichiers[ i ].c_str() );
  printf( "%d erreurs\n", erreurs );
  return erreurs ? 1 : 0;
}
