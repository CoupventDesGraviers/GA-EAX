#ifndef __EVALUATOR__
#define __EVALUATOR__

#ifndef __INDI__
#include "indi.h"
#endif


#include <string.h>
#include <assert.h>
#include <vector>

/* Matrice d'entiers en un seul bloc contigu, lignes de longueur fixe : m[ i ][ k ] = base[ i*stride + k ].
   S'utilise comme un int** (m[ i ][ k ], m[ i ] pointeur sur la ligne), sans tableau de pointeurs a lire. */
struct TLignes {
  int* base;
  int stride;
  TLignes() : base( NULL ), stride( 0 ) {}
  void Alloc( int n, int s ) { delete [] base; stride = s; base = new int [ (size_t)n * s ]; }
  void Free() { delete [] base; base = NULL; }
  int* operator[]( int i ) const { return base + (size_t)i * stride; }
};

class TEvaluator {
 public:
  TEvaluator();
  ~TEvaluator();
  void SetInstance( char filename[] );
  void BuildNearListNaive();             /* listes de voisins, parcours d'origine O(N^2 fNearNumMax) */
  void BuildNearListGrid();              /* memes listes, par une grille */
  void DoIt( TIndi& indi );
  int Direct( int i, int j );           // Large 
  void TranceLinkOrder( TIndi& indi );  // Large
  int GetOrd( int a, int b );           // Large

  void WriteTo( FILE* fp, TIndi& indi );    
  bool ReadFrom( FILE* fp, TIndi& indi );   
  bool CheckValid( int* array, int value ); 

  /* --hilbert (non exact) : villes renumerotees dans l'ordre d'une courbe de Hilbert (villes proches = indices
     proches = memoire proche). Les fichiers (instance, population lue, tours ecrits) gardent la numerotation
     d'origine : conversion dans ReadFrom et WriteTo (fOld[ interne ] = origine, fNew[ origine ] = interne). */
  bool fHilbert;
  std::vector<int> fOld, fNew;
  void RenumberHilbert();

  enum { EUC_2D = 0, CEIL_2D = 1, ATT = 2 };
  char fType[ 80 ];                      // Large 
  int fWeightKind;                       /* EUC_2D, CEIL_2D ou ATT, fixe par SetInstance */
  int fNearNumMax;
  TLignes fNearCity;                     /* [ville][rang] : rang 0 = la ville elle-meme, puis les voisins */
  TLignes fEdgeDisOrder;                 /* [ville][rang] : distance au voisin de ce rang */
  int Ncity;
  double *x;
  double *y;
};
  

#endif



