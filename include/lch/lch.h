#ifndef LCH_H
#define LCH_H

#include <forth/forth.h>

/*
 * lch_load_binary
 *  Loads a binary file into the execution context.
 */
void lch_load_binary(void);

/*
 * lch_load_forth
 *  Parses, compiles and loads to the execution context a Forth source.
 */
void lch_load_forth(void);

/*
 * lch_load_core
 *  Loads the FORTH CORE module.
 *
 * Parameters:
 *  - forth - the FORTH context.
 */
void lch_load_core(forth_Context* forth);

/*
 * lch_load_tools
 *  Loads the FORTH TOOLS module.
 *
 * Parameters:
 *  - forth - the FORTH context.
 */
void lch_load_tools(forth_Context* forth);

#endif //LCH_H
