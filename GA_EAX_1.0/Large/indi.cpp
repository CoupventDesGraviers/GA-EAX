#ifndef __INDI__
#include "indi.h"
#endif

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
  fN = N;
  fLink = new int [ fN ][ 2 ];
  fOrder = new int [ fN ][ 2 ];   // Large
} 


TIndi& TIndi::operator = ( const TIndi& src )
{
  if( this == &src ) return *this;
  fN = src.fN;
  memcpy( fLink, src.fLink, sizeof( int ) * 2 * (size_t)fN );
  memcpy( fOrder, src.fOrder, sizeof( int ) * 2 * (size_t)fN );   // Large
  fEvaluationValue = src.fEvaluationValue;

  return *this;
}

bool TIndi::operator == ( const TIndi& src )
{
  int curr,next,pre;
  int flag_identify;

  if( fN != src.fN )  
    return false;
  if( fEvaluationValue != src.fEvaluationValue )  
    return false;
  
  curr = 0;
  pre = -1;
  for( int i = 0; i < fN; ++i )
  {
    if( fLink[curr][0] == pre ) 
      next = fLink[curr][1];
    else 
      next = fLink[curr][0];
	
    if( src.fLink[curr][0] != next && src.fLink[curr][1] != next ) 
    {
      return false;
    }

    pre = curr;    
    curr = next; 
  }

  return true;
}


