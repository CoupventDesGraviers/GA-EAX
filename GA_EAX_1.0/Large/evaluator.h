#ifndef __EVALUATOR__
#define __EVALUATOR__

#include "indi.h"


#include <math.h>
#include <stdio.h>
#include <vector>

/* Matrice d'entiers en un seul bloc contigu, lignes de longueur fixe : m[ i ][ k ] = base[ i*stride + k ].
   S'utilise comme un int** (m[ i ][ k ], m[ i ] pointeur sur la ligne), sans tableau de pointeurs a lire. */
struct TLignes {
  int* base;
  int stride;
  TLignes() : base( NULL ), stride( 0 ) {}
  TLignes( const TLignes& ) = delete;               /* copierait le pointeur : double liberation */
  TLignes& operator = ( const TLignes& ) = delete;
  void Alloc( int n, int s ) { delete [] base; stride = s; base = new int [ (size_t)n * s ]; }
  void Free() { delete [] base; base = NULL; }
  int* operator[]( int i ) const { return base + (size_t)i * stride; }
};

class TEvaluator {
 public:
  TEvaluator();
  ~TEvaluator();
  TEvaluator( const TEvaluator& ) = delete;
  TEvaluator& operator = ( const TEvaluator& ) = delete;
  void SetInstance( const char* filename );
  void BuildNearListNaive();             /* listes de voisins, parcours d'origine O(N^2 fNearNumMax) */
  void BuildNearListGrid();              /* memes listes, par une grille */
  void DoIt( TIndi& indi ) const;
  inline int Direct( int i, int j ) const;   // Large
  void TranceLinkOrder( TIndi& indi ) const;  // Large
  int GetOrd( int a, int b ) const;     // Large

  bool WriteTo( FILE* fp, const TIndi& indi ) const;
  bool ReadFrom( FILE* fp, TIndi& indi ) const;
  long long TourLength( const std::vector<int>& array ) const;

  /* --hilbert (non exact) : villes renumerotees dans l'ordre d'une courbe de Hilbert (villes proches = indices
     proches = memoire proche). Les fichiers (instance, population lue, tours ecrits) gardent la numerotation
     d'origine : conversion dans ReadFrom et WriteTo (fOld[ interne ] = origine, fNew[ origine ] = interne). */
  bool fHilbert;
  std::vector<int> fOld, fNew;
  void RenumberHilbert();

  enum { EUC_2D = 0, CEIL_2D = 1, ATT = 2 };
  int fWeightKind;                       /* EUC_2D, CEIL_2D ou ATT, fixe par SetInstance */
  int fNearNumMax;
  TLignes fNearCity;                     /* [ville][rang] : rang 0 = la ville elle-meme, puis les voisins */
  TLignes fEdgeDisOrder;                 /* [ville][rang] : distance au voisin de ce rang */
  int Ncity;
  double *x;
  double *y;
};


/* En ligne : c'est la fonction la plus appelee (2-opt, recollage d'EAX). */
inline int TEvaluator::Direct( int i, int j ) const
{
  const double dx = x[i]-x[j];
  const double dy = y[i]-y[j];
  if( fWeightKind == EUC_2D )
    return (int)(sqrt(dx*dx+dy*dy)+0.5);
  if( fWeightKind == CEIL_2D )
    return (int)ceil(sqrt(dx*dx+dy*dy));
  const double r = sqrt((dx*dx+dy*dy)/10.0);  // ATT
  const int t = (int)r;
  return (double)t < r ? t+1 : t;
}


#endif
