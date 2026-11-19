/*
 * lab03Test.c
 *
 *  Created on:  Sept 21, 2019
 *      Author: khughes
 */

#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>

#include "lookup.h"
#include "switches.h"

// Callback for your PortK initialization
void main_initswitches( void ) {
  INITSWITCHES();
}

// Callback for your lookup() procedure
uint8_t main_lookup(uint8_t row, uint8_t column, uint8_t size, uint8_t * table) {
#define ADDR table
#define SIZE size
  return LOOKUP();
}

// Prototypes of testing procedures

uint8_t lab03testPortL( const char * errstr[] );
uint8_t lab03testLookup( const char * errstr[] );

void main( void ) {
  // Number of errors detected for PortK initialization
  volatile uint8_t numportLErrors;
  // Description of errors (if any)
  //   <<1:Pin enable incorrect>>
  //   <<2:Pin directions incorrect>>";
  //   <<3:Pin pull-up settings incorrect>>";
  //   <<4:Pin open-drain settings incorrect>>
  const char *portLErrorsDesc[10];

  // Number of errors detected for lookup()
  volatile uint8_t numlookupErrors;
  // Description of errors (if any)
  //   <<1:Table value returned incorrect>>
  //   <<2:Failure in edge test case>>
  const char *lookupErrorsDesc[10];

  numportLErrors = lab03testPortL( portLErrorsDesc );
  numlookupErrors = lab03testlookup( lookupErrorsDesc );

  while ( true ) { }
}
