#ifndef __RAND__
#define __RAND__

/* Rand() : le rand() de la bibliotheque C de Windows (msvcrt/UCRT : x <- 214013 x + 2531011, bits 16 a 30),
   meme suite pour une meme graine (srand), mais en ligne : l'appel a la DLL coute ~35 ns, contre ~2 ns.
   C'est le rand() que voit le code de Nagata compile sous MinGW (la reference des tests de trajectoire). */
extern unsigned int gRandState;
static inline int Rand() { gRandState = gRandState * 214013u + 2531011u; return (int)( ( gRandState >> 16 ) & 0x7fff ); }

/* RandMod( n ) : entier dans [0, n). Par defaut Rand() % n, comme Nagata : avec 15 bits, pour n > 32768 seules les
   valeurs < 32768 sortent (villes de depart de la marche des cycles AB, tours aleatoires du 2-opt, etc. : un tiers
   des villes de pla33810, la moitie de mona-lisa100K jamais tirees en premier). --rand30 (gRand30) : deux tirages
   (30 bits) quand n > 32768. Pour n <= 32768, meme tirage dans les deux cas. */
extern bool gRand30;
static inline int Rand30Mod( int n )      /* toujours deux tirages */
{
  const unsigned int haut = (unsigned int)Rand() << 15;
  return (int)( ( haut | (unsigned int)Rand() ) % (unsigned int)n );
}
static inline int RandMod( int n )
{
  return ( gRand30 && n > 32768 ) ? Rand30Mod( n ) : Rand() % n;
}

extern void InitURandom( int seed );

class TRandom {
 public:
  int Integer( int minNumber, int maxNumber );         /* entier dans [minNumber, maxNumber] */
  void Permutation( int *array, int numOfElement );    /* permutation aleatoire de 0, ..., numOfElement-1 */
};

extern TRandom* tRand;


#endif
