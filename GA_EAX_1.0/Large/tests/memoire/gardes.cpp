// Pour tests/robustesse.sh (Windows) : chaque bloc de new / new[] touche une page interdite. GARDE=fin : juste apres
// le bloc ; GARDE=debut : juste avant. Toute lecture ou ecriture hors du bloc de ce cote, ou apres liberation, arrete
// le programme (code 77). GARDE=temoin : lecture hors bloc volontaire, pour verifier que la garde fonctionne.
#include <windows.h>
#include <new>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool Debut()
{
  static int m = -1;
  if( m < 0 ){ const char* c = getenv( "GARDE" ); m = ( c != NULL && strcmp( c, "debut" ) == 0 ) ? 1 : 0; }
  return m == 1;
}

static LONG WINAPI Faute( EXCEPTION_POINTERS* e )
{
  if( e->ExceptionRecord->ExceptionCode != EXCEPTION_ACCESS_VIOLATION ) return EXCEPTION_CONTINUE_SEARCH;
  fprintf( stderr, "ACCES HORS BLOC\n" );
  fflush( stderr );
  ExitProcess( 77 );
}

static void* Alloue( size_t n )
{
  const size_t page = 4096, utile = n == 0 ? page : ( n + page - 1 ) / page * page;
  char* p = (char*)VirtualAlloc( NULL, utile + 2 * page, MEM_RESERVE, PAGE_NOACCESS );
  if( p == NULL || VirtualAlloc( p + page, utile, MEM_COMMIT, PAGE_READWRITE ) == NULL ) return NULL;
  return Debut() ? p + page : p + page + utile - n;
}

static void Libere( void* q )
{
  if( q == NULL ) return;
  MEMORY_BASIC_INFORMATION b;
  VirtualQuery( (char*)q - 1, &b, sizeof( b ) );   /* q - 1 : un bloc vide (n = 0) pointe sur la page interdite */
  VirtualFree( b.AllocationBase, 0, MEM_RELEASE );
}

void* operator new( size_t n ) { void* p = Alloue( n ); if( p == NULL ) throw std::bad_alloc(); return p; }
void* operator new[]( size_t n ) { return operator new( n ); }
void* operator new( size_t n, const std::nothrow_t& ) noexcept { return Alloue( n ); }
void* operator new[]( size_t n, const std::nothrow_t& ) noexcept { return Alloue( n ); }
void operator delete( void* p ) noexcept { Libere( p ); }
void operator delete[]( void* p ) noexcept { Libere( p ); }
void operator delete( void* p, size_t ) noexcept { Libere( p ); }
void operator delete[]( void* p, size_t ) noexcept { Libere( p ); }
void operator delete( void* p, const std::nothrow_t& ) noexcept { Libere( p ); }
void operator delete[]( void* p, const std::nothrow_t& ) noexcept { Libere( p ); }

static int Installe()
{
  AddVectoredExceptionHandler( 1, Faute );
  const char* c = getenv( "GARDE" );
  if( c != NULL && strcmp( c, "temoin" ) == 0 ){
    volatile int* t = new int [ 10 ];
    exit( t[ 10 ] == 0 ? 0 : 1 );
  }
  return 0;
}
static int gInstalle = Installe();
