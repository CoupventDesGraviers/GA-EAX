#ifndef __INDI__
#define __INDI__


class TIndi {
public:
  TIndi();
  ~TIndi();
  TIndi( const TIndi& src ) = delete;     /* copierait les pointeurs : double liberation */
  void Define( int N );
  TIndi& operator = ( const TIndi& src );   /* les deux deja definis, avec le meme N */

  int fN;
  int (*fLink)[ 2 ];    /* fLink[ v ][ 0..1 ] : les deux voisins de v dans le tour (un seul bloc de N x 2) */
  int (*fOrder)[ 2 ];   /* fOrder[ v ][ j ] : rang de fLink[ v ][ j ] dans la liste de voisins de v, -1 si absent */
  int fEvaluationValue;
};


#endif

