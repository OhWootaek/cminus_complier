/****************************************************/
/* File: symtab.h                                   */
/* Symbol table interface for the TINY compiler     */
/* (allows only one symbol table)                   */
/* Compiler Construction: Principles and Practice   */
/* Kenneth C. Louden                                */
/****************************************************/

#ifndef _SYMTAB_H_
#define _SYMTAB_H_

#include "globals.h"

/*
 * move LineList and BucketList structs here from symtab.c to use in analyze.c
 */

/* the list of line numbers of the source 
 * code in which a variable is referenced
 */
typedef struct LineListRec
   { int lineno;
     struct LineListRec * next;
   } * LineList;

/* The record in the bucket lists for
 * each variable, including name, 
 * assigned memory location, and
 * the list of line numbers in which
 * it appears in the source code
 */
typedef struct BucketListRec
   { char * name;
     LineList lines;
     int memloc ; /* memory location for variable */

     ExpType type; /* add ExpType for variable type */
     TreeNode* treeNode; /* add AST pointer to check parameter information */

     struct BucketListRec * next;
   } * BucketList;

int addLocation(); /* function to allocate and return memory location */

void* get_current_scope(); /* function to return current scope pointer */
void set_current_scope(void* scope); /* function to set current scope pointer */
void* get_global_scope(); /* function to return global scope pointer */

/* Procedure st_insert inserts line numbers and
 * memory locations into the symbol table
 * loc = memory location is inserted only the
 * first time, otherwise ignored
 */
void st_insert( char * name, int lineno, int loc, TreeNode* t ); /* add pointer to node */

/* Function st_lookup returns the memory 
 * location of a variable or -1 if not found
 */
BucketList st_lookup ( char * name ); /* before returned int, now returns BucketList pointer corresponding to the name */
BucketList check_scope ( char * name ); /* function to search only in the current symbol table */

void insert_scope(BucketList scope); /* function to add a new symbol table to the symbol table stack (add scope) */
void exit_scope(); /* function to remove the topmost symbol table from the symbol table stack (remove scope) */

/* Procedure printSymTab prints a formatted 
 * listing of the symbol table contents 
 * to the listing file
 */
void printSymTab(FILE * listing);

#endif
