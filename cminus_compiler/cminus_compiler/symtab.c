/****************************************************/
/* File: symtab.c                                   */
/* Symbol table implementation for the TINY compiler*/
/* (allows only one symbol table)                   */
/* Symbol table is implemented as a chained         */
/* hash table                                       */
/* Compiler Construction: Principles and Practice   */
/* Kenneth C. Louden                                */
/****************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "symtab.h"

/* SIZE is the size of the hash table */
#define SIZE 211

/* SHIFT is the power of two used as multiplier
   in hash function  */
#define SHIFT 4

/* the hash function */
static int hash ( char * key )
{ int temp = 0;
  int i = 0;
  while (key[i] != '\0')
  { temp = ((temp << SHIFT) + key[i]) % SIZE;
    ++i;
  }
  return temp;
}

/* Scope list structure: use linked list of hash tables */
typedef struct ScopeListRec {
  char * name;            /* scope name (e.g., function name) */ 
  int level;            /* nesting level */
  struct ScopeListRec * parent; /* pointer to parent scope */
  struct ScopeListRec * next; /* pointer to next scope */
  BucketList hashTable[SIZE]; /* hash table dedicated to this scope */
  int loc_count;       /* memory location counter allocated in this scope */
} * ScopeList;

static ScopeList currentScope = NULL; /* current scope pointer */
static ScopeList scopeListHead = NULL; /* head pointer of scope list */
static ScopeList scopeListTail = NULL; /* tail pointer of scope list */

int addLocation() {
    if (currentScope != NULL) {
        return currentScope->loc_count++;
    }
    return 0;
}

void insert_scope(BucketList scope) {
  ScopeList add_scope = (ScopeList) malloc(sizeof(struct ScopeListRec));
  
  if (scope != NULL) add_scope->name = scope->name; /* if scope is not NULL, use its name */
  else if (currentScope == NULL) add_scope->name = "global"; /* if the current scope is NULL, this is the global scope */
  else add_scope->name = currentScope->name; /* inherit the current scope name */

  add_scope->level = (currentScope == NULL) ? 0 : currentScope->level + 1;
  add_scope->parent = currentScope;
  add_scope->next = NULL;
  add_scope->loc_count = 0;

  for (int i = 0; i < SIZE; ++i) {
    add_scope->hashTable[i] = NULL; /* initialize hash table entries to NULL */
  }
  currentScope = add_scope;
  if (scopeListHead == NULL) { /* if the scope list is empty, set head and tail to the new scope */
    scopeListHead = add_scope;
    scopeListTail = add_scope;
  } else { /* append to the end of the scope list */
    scopeListTail->next = add_scope;
    scopeListTail = add_scope;
  }
}

void exit_scope() {
  if (currentScope != NULL) {
    currentScope = currentScope->parent; /* move to parent scope */
  }
}

/* Procedure st_insert inserts line numbers and
 * memory locations into the symbol table
 * loc = memory location is inserted only the
 * first time, otherwise ignored
 */
void st_insert( char * name, int lineno, int loc, TreeNode* t )
{ int h = hash(name);

  ScopeList scope = currentScope;
  BucketList l = NULL;

  /* t == NULL means this is not a declaration but a usage, check if the symbol exists by going up the parent scopes */
  if (t == NULL) {
    while (scope != NULL) {
      l =  scope->hashTable[h];
      while ((l != NULL) && (strcmp(name,l->name) != 0))
        l = l->next;
      if (l != NULL) break; /* return BucketList pointer corresponding to the name */
      scope = scope->parent;
    }
    /* if not found, handle undeclared error */
    if (l == NULL) scope = currentScope; /* return to current scope */
  } else {
    l = scope->hashTable[h];
    while (l != NULL && strcmp(name, l->name) != 0) {
      l = l->next;
    }
  }

  if (l == NULL) /* variable not yet in table */
  { l = (BucketList) malloc(sizeof(struct BucketListRec));
    l->name = name;
    l->lines = (LineList) malloc(sizeof(struct LineListRec));
    l->lines->lineno = lineno;
    l->memloc = loc;
    l->lines->next = NULL;
    l->type = (t != NULL) ? t->type : Undeter; /* store variable type */
    l->treeNode = t; /* store AST node pointer for the variable */
    l->next = scope->hashTable[h]; /* changed to scope->hashTable[h] */
    scope->hashTable[h] = l; } /* changed to scope->hashTable[h] */
  else /* found in table, so just add line number */
  { LineList t_line = l->lines;
    while (t_line->next != NULL) t_line = t_line->next;
    t_line->next = (LineList) malloc(sizeof(struct LineListRec));
    t_line->next->lineno = lineno;
    t_line->next->next = NULL;
  }
} /* st_insert */

/* Function st_lookup returns the memory 
 * location of a variable or -1 if not found
 */
BucketList st_lookup ( char * name )
{ int h = hash(name);
  ScopeList scope = currentScope;

  while (scope != NULL) {
    BucketList l =  scope->hashTable[h];
    while ((l != NULL) && (strcmp(name,l->name) != 0))
      l = l->next;
    if (l != NULL) return l; /* return BucketList pointer corresponding to the name */
    scope = scope->parent;
  }
  return NULL;
}

BucketList check_scope ( char * name )
{ int h = hash(name);
  ScopeList scope = currentScope;

  BucketList l =  scope->hashTable[h];
  while ((l != NULL) && (strcmp(name,l->name) != 0))
    l = l->next;
  return l; /* return BucketList pointer corresponding to the name in the current scope only */
}

/* Procedure printSymTab prints a formatted 
 * listing of the symbol table contents 
 * to the listing file
 */
void printSymTab(FILE * listing)
{ ScopeList scope = scopeListHead;
  int i;
  fprintf(listing,"\n\n< Symbol Table >\n");
  fprintf(listing," Symbol Name   Symbol Kind   Symbol Type    Scope Name   Location  Line Numbers\n");
  fprintf(listing,"-------------  -----------  -------------  ------------  --------  ------------\n");
  while (scope != NULL) {
    for (i=0;i<SIZE;++i) {
      if (scope->hashTable[i] != NULL) {
        BucketList l = scope->hashTable[i];
        while (l != NULL) {
          LineList t = l->lines;
          fprintf(listing,"%-15s",l->name);
          /* print symbol kind */
          if (l->treeNode != NULL) {
            if (l->treeNode->nodekind == DeclK) {
              switch (l->treeNode->kind.decl) {
                case ParamK:
                case VarDeclK:
                  fprintf(listing,"Variable     ");
                  break;
                case FunDeclK:
                  fprintf(listing,"Function     ");
                  break;
                default:
                  fprintf(listing,"Unknown      ");
                  break;
              }
            } else if (l->treeNode->nodekind == ExpK) {
              switch (l->treeNode->kind.exp) {
                case VarK:
                  fprintf(listing,"Variable     ");
                  break;
                case CallK:
                  fprintf(listing,"Function     ");
                  break;
                default:
                  fprintf(listing,"Unknown      ");
                  break;
              }
            }
          }
          /* print symbol type */
          if (l->type == Void) fprintf(listing,"void           ");
          else if (l->type == Integer) fprintf(listing,"int            ");
          else if (l->type == IntArr) fprintf(listing,"int[]          ");
          else if (l->type == VoidArr) fprintf(listing,"void[]         ");
          else fprintf(listing,"undetermined   ");
          /* print scope name */
          fprintf(listing,"%-14s",scope->name);
          /* print memory location */
          fprintf(listing,"%-9d",l->memloc);
          /* print line numbers */
          while (t != NULL) { 
            fprintf(listing,"%4d ",t->lineno);
            t = t->next;
          }
          fprintf(listing,"\n");
          l = l->next;
        }
      }
    }
    scope = scope->next;
  }
  /* print functions informations */
  fprintf(listing,"\n\n");
  fprintf(listing,"< Functions >\n");
  fprintf(listing,"Function Name   Return Type   Parameter Name  Parameter Type\n");
  fprintf(listing,"-------------  -------------  --------------  --------------\n");
  ScopeList globalScope = currentScope;
  scope = scopeListHead;

  while (scope != NULL) {
    for (i=0; i<SIZE; ++i) {
      if (scope->hashTable[i] != NULL) {
        BucketList l = scope->hashTable[i];
        while (l != NULL) {
          /* 정상적으로 선언된 함수 (FunDeclK) */
          if (l->treeNode != NULL && l->treeNode->nodekind == DeclK && l->treeNode->kind.decl == FunDeclK) {
            fprintf(listing,"%-15s",l->name);
            /* print return type */
            if (l->type == Void) fprintf(listing,"void          ");
            else if (l->type == Integer) fprintf(listing,"int           ");
            else if (l->type == IntArr) fprintf(listing,"int[]         ");
            else if (l->type == VoidArr) fprintf(listing,"void[]        ");
            else fprintf(listing,"undetermined  ");
            /* print parameters */
            TreeNode* params = l->treeNode->child[0]; /* first child of function declaration node is the parameter list */
            int first_param = 1;
            if (params == NULL || (params->nodekind == DeclK && params->kind.decl == ParamK && params->type == Void)) {
              if (params != NULL && params->type == Void) {
                fprintf(listing,"                 void        \n");
              } else {
                fprintf(listing,"\n");
              }
            } else {
              while (params != NULL) {
                if (first_param) fprintf(listing,"\n");
                fprintf(listing,"-              -              %-16s", params->attr.name);
                if (params->type == Integer) fprintf(listing,"int         \n");
                else if (params->type == IntArr) fprintf(listing,"int[]       \n");
                else if (params->type == VoidArr) fprintf(listing,"void[]      \n");
                else fprintf(listing,"undetermined\n");
                first_param = 0;
                params = params->sibling;
              }
            }
          }
          /* print undeclared and called functions (CallK + Undetermined) */
          else if (l->treeNode != NULL && l->treeNode->nodekind == ExpK && l->treeNode->kind.exp == CallK) {
            fprintf(listing,"%-15sundetermined                   undetermined\n",l->name);
          }          
          l = l->next;
        }
      }
    }
    scope = scope->next; /* move to the next scope */
  }
  /* print global symbols */
  fprintf(listing,"\n");
  fprintf(listing,"\n");
  fprintf(listing,"< Global Symbols >\n");
  fprintf(listing," Symbol Name   Symbol Kind   Symbol Type\n");
  fprintf(listing,"-------------  -----------  -------------\n");
  if (globalScope != NULL) {
    for (i=0;i<SIZE;++i) {
      if (globalScope->hashTable[i] != NULL) {
        BucketList l = globalScope->hashTable[i];
        while (l != NULL) {
          fprintf(listing,"%-15s",l->name);
          /* print symbol kind */
          if (l->treeNode != NULL) {
            if (l->treeNode->nodekind == DeclK) {
              switch (l->treeNode->kind.decl) {
                case ParamK:
                case VarDeclK:
                  fprintf(listing,"Variable     ");
                  break;
                case FunDeclK:
                  fprintf(listing,"Function     ");
                  break;
                default:
                  fprintf(listing,"Unknown      ");
                  break;
              }
            }
          }
          /* print symbol type */
          if (l->type == Void) fprintf(listing,"void         \n");
          else if (l->type == Integer) fprintf(listing,"int          \n");
          else if (l->type == IntArr) fprintf(listing,"int[]        \n");
          else if (l->type == VoidArr) fprintf(listing,"void[]       \n");
          else fprintf(listing,"undetermined \n");
          l = l->next;
        }
      }
    }
  }
  /* print scopes */
  fprintf(listing,"\n\n");
  fprintf(listing,"< Scopes >\n");
  fprintf(listing," Scope Name   Nested Level   Symbol Name   Symbol Type\n");
  fprintf(listing,"------------  ------------  -------------  -----------\n");
  scope = scopeListHead;
  while (scope != NULL) {
    if (scope->parent != NULL){ /* not print global scope */
      int printed = 0;
      for (i=0;i<SIZE;++i) {
        if (scope->hashTable[i] != NULL) {
          BucketList l = scope->hashTable[i];
          while (l != NULL) {
            fprintf(listing,"%-14s",scope->name);
            fprintf(listing,"%-14d",scope->level);
            fprintf(listing,"%-15s",l->name);
            /* print symbol type */
            if (l->type == Void) fprintf(listing,"void       \n");
            else if (l->type == Integer) fprintf(listing,"int        \n");
            else if (l->type == IntArr) fprintf(listing,"int[]      \n");
            else if (l->type == VoidArr) fprintf(listing,"void[]     \n");
            else fprintf(listing,"undetermined\n");
            l = l->next;
            printed = 1;
          }
        }
      }
      if (printed) fprintf(listing,"\n");
    }
    
    scope = scope->next;
  }
} /* printSymTab */

void* get_current_scope() { 
    return (void*)currentScope;
}

void set_current_scope(void* scope) {
    currentScope = (ScopeList)scope;
}

void* get_global_scope() {
    return (void*)scopeListHead;
}