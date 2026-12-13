// Pour tests/memoire.sh : toute memoire obtenue par new / new[] est remplie d'un motif (variable
// MEMOIRE_MOTIF, un octet, 0 par defaut). Un resultat qui depend du motif lit de la memoire jamais ecrite.
#include <new>
#include <stdlib.h>
#include <string.h>
static int Motif()
{
  static int m = -1;
  if( m < 0 ){ const char* c = getenv( "MEMOIRE_MOTIF" ); m = c ? (int)( strtol( c, 0, 0 ) & 0xFF ) : 0; }
  return m;
}
void* operator new( size_t n ) { void* p = malloc( n ? n : 1 ); if( !p ) throw std::bad_alloc(); memset( p, Motif(), n ); return p; }
void* operator new[]( size_t n ) { return operator new( n ); }
void operator delete( void* p ) noexcept { free( p ); }
void operator delete[]( void* p ) noexcept { free( p ); }
void operator delete( void* p, size_t ) noexcept { free( p ); }
void operator delete[]( void* p, size_t ) noexcept { free( p ); }
