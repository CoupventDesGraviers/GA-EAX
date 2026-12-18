#ifndef __SORT__
#define __SORT__


extern void InitSort( void );

class TSort {
 public:
  void Index_B( const int* Arg, int numOfArg, int* indexOrderd );   /* indices, valeurs decroissantes */
  void Sort( int* Arg, int numOfArg );                              /* tri croissant */
};

extern TSort* tSort;


#endif
