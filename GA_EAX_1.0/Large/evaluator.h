#ifndef __EVALUATOR__
#define __EVALUATOR__

#ifndef __INDI__
#include "indi.h"
#endif


#include <string.h>
#include <assert.h>

class TEvaluator {
 public:
  TEvaluator();
  ~TEvaluator();
  void SetInstance( char filename[] );
  void DoIt( TIndi& indi );
  int Direct( int i, int j );           // Large 
  void TranceLinkOrder( TIndi& indi );  // Large
  int GetOrd( int a, int b );           // Large

  void WriteTo( FILE* fp, TIndi& indi );    
  bool ReadFrom( FILE* fp, TIndi& indi );   
  bool CheckValid( int* array, int value ); 

  enum { EUC_2D = 0, CEIL_2D = 1, ATT = 2 };
  char fType[ 80 ];                      // Large 
  int fWeightKind;                       /* EUC_2D, CEIL_2D ou ATT, fixe par SetInstance */
  int fNearNumMax;
  int **fNearCity;
  int **fEdgeDisOrder;                   // Large
  int Ncity;
  double *x;
  double *y;
};
  

#endif



