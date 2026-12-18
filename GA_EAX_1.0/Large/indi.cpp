#ifndef __INDI__
#include "indi.h"
#endif

#include <assert.h>
#include <string.h>


TIndi::TIndi()
{                
  fN = 0;
  fLink = NULL;
  fOrder = NULL;           // Large
  fEvaluationValue = 0;
}


TIndi::~TIndi()
{
  delete[] fLink;
  delete[] fOrder;
}


void TIndi::Define( int N )
{
  delete[] fLink;
  delete[] fOrder;
  fN = N;
  fLink = new int [ fN ][ 2 ];
  fOrder = new int [ fN ][ 2 ];   // Large
} 


TIndi& TIndi::operator = ( const TIndi& src )
{
  if( this == &src ) return *this;
  assert( fN == src.fN );
  memcpy( fLink, src.fLink, sizeof( int ) * 2 * (size_t)fN );
  memcpy( fOrder, src.fOrder, sizeof( int ) * 2 * (size_t)fN );   // Large
  fEvaluationValue = src.fEvaluationValue;

  return *this;
}
