#ifndef __ENVIRONMENT__
#define __ENVIRONMENT__

#include "indi.h"
#include "evaluator.h"
#include "cross.h"
#include "kopt.h"

#include <string>

class TEnvironment {
public:
  TEnvironment(); 
  ~TEnvironment();
  TEnvironment( const TEnvironment& ) = delete;
  TEnvironment& operator = ( const TEnvironment& ) = delete;
  void Define();                         /* Define the variables */

  void DoIt();                           /* Main procedure of the GA */
  void Init();                           /* Initialization of the GA */
  bool TerminationCondition();           /* Decide whether to proceed to next stage 
					    (or terminate the GA) */
  void SetAverageBest();                 /* Compute average and best tour lengths of the population */
  void InitPop();                        /* Create an initial population */
  void SelectForMating();                /* Determine a set of pairs of parents at each generation */
  void GenerateKids( int s );            /* Generate offspring solutions from a selected pair of  
                                            parents. Selection for survival is also performed here. */
  void GetEdgeFreq();                    /* Compute the frequency of the edges of the population */

  /* Ces trois fonctions rendent false, et le signalent, si le fichier n'a pas pu etre ecrit. */
  bool PrintOn( int n, const char* dstFile );   /* Display and write summary of results */
  bool WriteBest( const char* dstFile );        /* Write the best tour */
  bool WritePop( int n, const char* dstFile );  /* Write the population */
  void ReadPop( const char* fileName );         /* Read an initial population */
  void WriteCheckpoint();                /* --checkpoint-interval : meilleur tour (+ population) */
  void WritePopSnapshot();               /* --pop-snapshot : population complete, ecriture sure */
  bool WriteTmp( const std::string& name, TIndi* tours, int n );   /* n tours dans <name>.tmp */


  TEvaluator* fEvaluator;                /* Distance of the edges */
  TCross* tCross;                        /* Edge assembly crossover */
  TKopt* tKopt;                          /* Local search with the 2-opt neighborhood */
  char *fFileNameTSP;                    /* File name of a TSP instance */
  char *fFileNameInitPop;                /* File name of an initial population */

  int fNumOfPop;                         /* Number of population members (N_pop in the paper) */
  int fNumOfKids;                        /* Number of offspring solutions (N_ch in the paper) */
  bool fHilbert;                         /* --hilbert : renumerotation de Hilbert (non exact) */
  int fG7Min;                            /* --g7 / --g7-min K : graphe G7 (-1 : non) */
  const char* fGraphFile;                /* --graph FICHIER (NULL : non) */
  bool fKoptRapide;                      /* --2opt-rapide : 2-opt initial sans chasse (non exact) */
  bool fStartStage2;                     /* --start-stage2 : commencer au Stage II (Block2) */
  int fMaxGen;                           /* --max-gen : arret apres fMaxGen generations (0 : pas de limite) */
  int fCheckpointIntervalSec;            /* --checkpoint-interval : sauvegarde toutes les S secondes (0 : aucune) */
  std::string fCheckpointFile;           /* <prefixe>_Checkpoint.tour (+ .log) */
  std::string fPopSnapshotFile;          /* <prefixe>_POP_snapshot, ou vide (pas de --pop-snapshot) */
  double fLastCheckpointSecs;
  double fTimeLimitSec;                  /* --time-limit : arret apres ce temps reel par essai, initialisation
                                            comprise (0 : pas de limite) */
  TIndi* tCurPop;                        /* Current population members */
  TIndi tBest;                           /* Best solution in the current population */
  int fCurNumOfGen;                      /* The current number of generations */
  TLignes fEdgeFreq;                     /* The frequency of the edges of the population */
  double fAverageValue;                  /* The average tour lengths of the population */
  int fBestValue;                        /* The tour length of the best tour in the population */
  int fBestIndex;                        /* Index of the best population member */
  int fPrevBestValue;                    /* meilleure longueur de la generation precedente : ce que valait
                                            tBest.fEvaluationValue dans le code d'origine, qui recopiait tBest a
                                            chaque generation (0 avant la premiere, conserve d'un essai a l'autre) */
  int* fIndexForMating;                  /* Mating list (r[] in the paper) */

  int fStagBest;                         /* The number of generations during which no improvement  
                                            is found in the best tour */
  int fFlagC[ 10 ];                      /* Specify configurations of EAX and selection strategy */
  int fStage;                            /* Current stage */
  int fMaxStagBest;                      /* If fStagBest >= fMaxStagBest, proceed to the next stage */
  int fCurNumOfGen1;                     /* Number of generations at which Stage I is terminated (0 before) */

  double fWallStart, fWallInit, fWallEnd;   /* temps reel : debut, fin de l'initialisation, fin de l'essai (secondes) */
};


#endif

