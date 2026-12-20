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

  /* Graphe G7 (--g7, non exact) : (u,v) est candidate si v est parmi les 7 plus proches voisins de u (ex-aequo de
     la 7e distance compris) et u parmi ceux de v. Range en rangs des listes fNearCity : fG7Rank[ fG7Start[ u ] + q ],
     rangs croissants (donc distances croissantes). --g7-min K : les villes de moins de K voisins G7 sont completees
     par leurs plus proches voisins hors G7 (sans cela, usa13509 a 28 villes isolees). */
  void BuildG7( int minDeg );
  /* --graph FICHIER (non exact) : graphe des candidats lu (format Concorde "n m" puis "u v poids", villes 0..n-1
     en numerotation d'origine) au lieu de G7, range de la meme facon. Un bout hors des 100 plus proches voisins de
     l'autre n'a pas de rang : pas candidat pour lui (et compte). minDeg comme --g7-min. */
  void LoadGraph( const char* path, int minDeg );
  int AddG7( std::vector<int>& r, int minDeg );

  /* --hilbert (non exact) : villes renumerotees dans l'ordre d'une courbe de Hilbert (villes proches = indices
     proches = memoire proche). Les fichiers (instance, population lue, tours ecrits) gardent la numerotation
     d'origine : conversion dans ReadFrom et WriteTo (fOld[ interne ] = origine, fNew[ origine ] = interne). */
  bool fHilbert;
  std::vector<int> fOld, fNew;
  void RenumberHilbert();
  bool fG7;
  std::vector<int> fG7Start, fG7Rank;
  inline int G7Count( int u ) const { return fG7Start[ u+1 ] - fG7Start[ u ]; }
  inline const int* G7Ranks( int u ) const { return &fG7Rank[ fG7Start[ u ] ]; }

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
