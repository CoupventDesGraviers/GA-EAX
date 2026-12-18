#ifndef __KOPT__
#define __KOPT__
#include <vector>

#include "indi.h"
#include "evaluator.h"


class TKopt {
public:
  TKopt( const TEvaluator* evaluator );   /* instance deja lue, graphe G7 compris s'il y en a un */
  TKopt( const TKopt& ) = delete;
  TKopt& operator = ( const TKopt& ) = delete;
  ~TKopt();
  void SetInvNearList();
  void TransIndiToTree( TIndi& indi );
  void TransTreeToIndi( TIndi& indi );

  void DoIt( TIndi& tIndi );             /* Apply a local search with the 2-opt neighborhood */
  bool FindExchange();              /* premier echange ameliorant partant de fT[1] */
  void Sub();
  void SubRapide();                 /* --2opt-rapide : meme voisinage, sans la chasse des villes actives */
  void ReactivateAndEnqueue();
  bool fRapide;                  /* false : Sub() de Nagata (defaut) */
  int GetNext( int t );
  int GetPrev( int t );
  void IncrementImp();              /* applique l'echange fT[1..4], fFlagRev */
  void CombineSeg( int segL, int segS );

  void CheckDetail();               /* controles de la structure : tests/unitaires/segments_2opt.cpp */
  void CheckValid();

  int Turn( int orient );

  void MakeRandSol( TIndi& indi );      /* Set a random tour */

  const TEvaluator* eval;

private:
  int fN;

  int fFixNumOfSeg;
  int fNumOfSeg;   
  int (*fLink)[ 2 ];     
  int *fSegCity;   
  int *fOrdCity;   

  int *fOrdSeg;    
  int *fOrient;    
  int (*fLinkSeg)[ 2 ];  
  int *fSizeSeg;   
  int (*fCitySeg)[ 2 ];  

  int fT[ 5 ];
  int fFlagRev;  

  int *fActiveV;
  std::vector<int> fPosAct;
  std::vector<int> fQueue;
  std::vector<int> fInvNearList;   /* listes inverses a plat (voir SetInvNearList) */
  std::vector<int> fInvStart;
  int *fNumOfINL;     
  
  int *fArray;
  int *fGene;
  int *fB;
};

#endif

