/****************************************************/
/* File: analyze.c                                  */
/* Semantic analyzer implementation                 */
/* for the TINY compiler                            */
/* Compiler Construction: Principles and Practice   */
/* Kenneth C. Louden                                */
/****************************************************/

#include "globals.h"
#include "symtab.h"
#include "analyze.h"
#include "util.h" /* include to use TreeNode */

static ExpType returnType = Void; /* global variable to store the return type of the current function */

/* Procedure traverse is a generic recursive 
 * syntax tree traversal routine:
 * it applies preProc in preorder and postProc 
 * in postorder to tree pointed to by t
 */
static void traverse( TreeNode * t,
               void (* preProc) (TreeNode *),
               void (* postProc) (TreeNode *) )
{ if (t != NULL)
  { preProc(t);
    { int i;
      for (i=0; i < MAXCHILDREN; i++)
        traverse(t->child[i],preProc,postProc);
    }
    postProc(t);
    traverse(t->sibling,preProc,postProc);
  }
}

/* nullProc is a do-nothing procedure to 
 * generate preorder-only or postorder-only
 * traversals from traverse
 */
static void nullProc(TreeNode * t)
{ if (t==NULL) return;
  else return;
}

/* Procedure insertNode inserts 
 * identifiers stored in t into 
 * the symbol table 
 */
static void insertNode( TreeNode * t)
{ if (t == NULL) { fprintf(listing, "Error: t is NULL\n"); return; }
  switch (t->nodekind)
  { case DeclK:
      switch (t->kind.decl)
      { case VarDeclK:
          if (check_scope(t->attr.name) != NULL) { /* already exists */
            BucketList l = check_scope(t->attr.name);
            fprintf(listing, "Error: Symbol \"%s\" is redefined at line %d (already defined at line", t->attr.name, t->lineno);

            LineList lines = l->lines;
            while (lines != NULL) { /* print all line numbers where the symbol is defined */
              fprintf(listing, " %d", lines->lineno);
              lines = lines->next;
            }
            fprintf(listing, ")\n");

            st_insert(t->attr.name,t->lineno,addLocation(),t); /* insert to check all duplicates */
            Error = TRUE;
          } else {
            st_insert(t->attr.name,t->lineno,addLocation(),t); /* insert new symbol */
          }
          if (t->type == Void || t->type == VoidArr) { /* void type variable is not allowed */
            fprintf(listing, "Error: The void-type variable is declared at line %d (name : \"%s\")\n", t->lineno, t->attr.name);
            Error = TRUE;
          }
          break;
        case ParamK:
          if (t->type != Void) {
            if (check_scope(t->attr.name) != NULL) { /* already exists */
              BucketList l = check_scope(t->attr.name);
              fprintf(listing, "Error: Symbol \"%s\" is redefined at line %d (already defined at line", t->attr.name, t->lineno);

              LineList lines = l->lines;
              while (lines != NULL) { /* print all line numbers where the symbol is defined */
                fprintf(listing, " %d", lines->lineno);
                lines = lines->next;
              }
              fprintf(listing, ")\n");

              st_insert(t->attr.name,t->lineno,addLocation(),t); /* insert to check all duplicates */
              Error = TRUE;
            } else {
              st_insert(t->attr.name,t->lineno,addLocation(),t); /* insert new symbol */
            }
          }
          break;
        case FunDeclK:
          if (check_scope(t->attr.name) != NULL) { /* already exists */
            BucketList l = check_scope(t->attr.name);
            fprintf(listing, "Error: Symbol \"%s\" is redefined at line %d (already defined at line", t->attr.name, t->lineno);

            LineList lines = l->lines;
            while (lines != NULL) { /* print all line numbers where the symbol is defined */
              fprintf(listing, " %d", lines->lineno);
              lines = lines->next;
            }
            fprintf(listing, ")\n");

            st_insert(t->attr.name,t->lineno,addLocation(),t); /* insert to check all duplicates */
            Error = TRUE;
          } else {
            st_insert(t->attr.name,t->lineno,addLocation(),t); /* insert new symbol */
          }
          insert_scope(st_lookup(t->attr.name)); /* add new scope if function */
          t->scope = get_current_scope(); /* store function's scope pointer */
          break;
        default:
          break;
      }
      break;
    case StmtK:
      switch (t->kind.stmt)
      { case CompK:
          if (t->isFunct == 0) { /* not a function's Compound Statement */
            insert_scope(NULL); /* add new scope */
            t->scope = get_current_scope(); /* store Compound Statement's scope pointer */
          }
          break;
        default:
          break;
      }
      break;
    case ExpK:
      switch (t->kind.exp)
      { case AssignK:
          break;
        case VarK:
          if (st_lookup(t->attr.name) == NULL) { /* undeclared variable */
            fprintf(listing, "Error: undeclared variable \"%s\" is used at line %d\n", t->attr.name, t->lineno);
            t->type = Undeter;
            st_insert(t->attr.name, t->lineno, addLocation(), t); /* insert as Undetermined if used without declaration */
            Error = TRUE;
          } else {
            st_insert(t->attr.name, t->lineno, addLocation(), NULL); /* add line number for all references */
          }
          break;
        case CallK:
          if (st_lookup(t->attr.name) == NULL) { /* undeclared function */
            fprintf(listing, "Error: undeclared function \"%s\" is called at line %d\n", t->attr.name, t->lineno);
            t->type = Undeter;
            if (t->child[0] != NULL) {
              t->child[0]->type = Undeter;
            }
            st_insert(t->attr.name, t->lineno, addLocation(), t); /* insert as Undetermined if used without declaration */
            Error = TRUE;
          } else {
            st_insert(t->attr.name, t->lineno, addLocation(), NULL); /* add line number for all references */
          }
          break;
        default:
          break;
      }
      break;
    default:
      break;
  }
}

static void postInsertNode( TreeNode * t)
{ 
  if (t->nodekind == DeclK && t->kind.decl == FunDeclK) {
    exit_scope(); /* remove scope when function declaration ends */
  }
  else if (t->nodekind == StmtK && t->kind.stmt == CompK) {
    if (t->isFunct == 0) { /* not a function's Compound Statement */
      exit_scope(); /* remove scope when Compound Statement ends */
    }
  }
}

/* Function buildSymtab constructs the symbol 
 * table by preorder traversal of the syntax tree
 */
void buildSymtab(TreeNode * syntaxTree)
{ 
  insert_scope(NULL); /* add global scope */

  TreeNode* built_in_input = newDeclNode(FunDeclK); /* built-in function input */
  built_in_input->attr.name = copyString("input");
  built_in_input->type = Integer;
  TreeNode* input_param = newDeclNode(ParamK); /* built-in function input parameter */
  input_param->type = Void;
  built_in_input->child[0] = input_param; // connect parameter
  st_insert(built_in_input->attr.name,0,addLocation(),built_in_input); /* add built-in function input */

  TreeNode* built_in_output = newDeclNode(FunDeclK); /* built-in function output */
  built_in_output->attr.name = copyString("output");
  built_in_output->type = Void;

  TreeNode* output_param = newDeclNode(ParamK); /* built-in function output parameter */
  output_param->attr.name = copyString("value");
  output_param->type = Integer;
  built_in_output->child[0] = output_param; // connect parameter
  st_insert(built_in_output->attr.name,0,addLocation(),built_in_output); /* add built-in function output */
  insert_scope(st_lookup("output"));
  st_insert("value", 0, addLocation(), output_param); // register value in output scope

  exit_scope(); // exit output scope
  
  traverse(syntaxTree,insertNode,postInsertNode);
  if (TraceAnalyze)
  { 
    printSymTab(listing);
  }
  exit_scope(); /* remove global scope */
}

static void typeError(TreeNode * t, char * message)
{ fprintf(listing,"Type error at line %d: %s\n",t->lineno,message);
  Error = TRUE;
}

/* Procedure checkNode performs
 * type checking at a single tree node
 */
static void checkNode(TreeNode * t)
{ switch (t->nodekind)
  { case ExpK:
      switch (t->kind.exp)
      { case OpK:
          if (t->child[0]->type != Integer || t->child[1]->type != Integer) {
            int printf_flag = 1;
            /* if one side is Void, meaning an error has already occurred, and the other side is Integer, meaning it is normal, prevent duplicate error messages */
            if (t->child[0]->type == Void && t->child[1]->type == Integer) {
              printf_flag = 0;
            } else if (t->child[0]->type == Integer && t->child[1]->type == Void) {
              printf_flag = 0;
            } else if (t->child[0]->type == Void && t->child[1]->type == Void) {
              printf_flag = 0;
            }
            if (printf_flag) { /* print error message */
              fprintf(listing, "Error: invalid operation at line %d\n", t->lineno);
            }
            t->type = Void;
          } else { /* if operation is valid set type*/
            if ((t->attr.op == EQ) || (t->attr.op == LT) || (t->attr.op == LE) || (t->attr.op == GT) || (t->attr.op == GE) || (t->attr.op == NE)) {
              t->type = Bool;
            } else {
              t->type = Integer;
            }
          }
          
          break;
        case ConstK:
          t->type = Integer;
          break;
        case VarK:
          {
            BucketList l = st_lookup(t->attr.name);
            if (l != NULL) {
              ExpType varType = l->type;
              if (t->child[0] != NULL) { /* if there is an array index */
                if (t->child[0]->type != Integer) { /* array index must be integer */
                  fprintf(listing, "Error: Invalid array indexing at line %d (name : \"%s\"). indices should be integer\n", t->lineno, t->attr.name);
                }
                if (varType == IntArr) {
                  t->type = Integer;
                } else if (varType == Integer) { /* indexing can only allowed for int[] variables */
                  fprintf(listing, "Error: Invalid array indexing at line %d (name : \"%s\"). indexing can only allowed for int[] variables\n", t->lineno, t->attr.name);
                  t->type = Integer; /* set variable type for error recovery */
                } else { /* indexing can only allowed for int[] variables */
                  fprintf(listing, "Error: Invalid array indexing at line %d (name : \"%s\"). indexing can only allowed for int[] variables\n", t->lineno, t->attr.name);
                  t->type = varType; /* set variable type for error recovery */
                }
              } else { /* if there is no array index */
                t->type = varType;
              }
            } else {
              t->type = Void; /* set variable type for error recovery */
            }
            break;
          }
        case CallK:
          { BucketList l = st_lookup(t->attr.name);
            if (l != NULL) {
              t->type = l->type;
              if (t->type == Undeter) { /* if function is used without declaration */
                fprintf(listing, "Error: Invalid function call at line %d (name : \"%s\")\n", t->lineno, t->attr.name);
                break;
              }

              TreeNode* param = NULL; /* declared function's parameter information */
              if (l->treeNode != NULL) {
                param = l->treeNode->child[0]; /* the first child of the function declaration node is the parameter list */
              }
              TreeNode* arg = t->child[0]; /* the first child of the function call node is the argument list */ 
              int type_mismatch_flag = 0;
              while (param != NULL && arg != NULL) { /* check if parameter types match */
                if (param->type != arg->type) {
                  fprintf(listing, "Error: Invalid function call at line %d (name : \"%s\")\n", t->lineno, t->attr.name);
                  type_mismatch_flag = 1;
                  break;
                }
                param = param->sibling;
                arg = arg->sibling;
              }

              if (type_mismatch_flag) { /* if parameter types do not match */
                break; /* skip extra checks */
              }
              int isVoid = 0;
              if (l->treeNode != NULL && l->treeNode->child[0] != NULL && l->treeNode->child[0]->type == Void) { // if function is void, no parameters is valid 
                isVoid = 1;
              }
              if (!isVoid && (param != NULL || arg != NULL)) { /* parameter count mismatch */
                fprintf(listing, "Error: Invalid function call at line %d (name : \"%s\")\n", t->lineno, t->attr.name);
              } else if (isVoid && arg != NULL) { /* void function but has arguments */
                fprintf(listing, "Error: Invalid function call at line %d (name : \"%s\")\n", t->lineno, t->attr.name);
              }
            } else {
              fprintf(listing, "Error: undeclared function \"%s\" is called at line %d\n", t->attr.name, t->lineno);
              t->type = Void; /* set variable type for error recovery */
            }
          }
          break;
        case AssignK: 
          if (t->child[0]->type != Integer || (t->child[1]->type != Integer && t->child[1]->type != Bool)) { /* if left side is not integer or right side is not integer or bool */
            fprintf(listing, "Error: invalid assignment at line %d\n", t->lineno);
          }
          t->type = t->child[0]->type;
          break;
        default:
          break;
      }
      break;
    case StmtK:
      switch (t->kind.stmt)
      { case IfK:
        case IfElseK:
        case IterK:
          if (t->child[0]->type != Integer && t->child[0]->type != Bool) { /* if condition is not integer or bool */
            fprintf(listing, "Error: invalid condition at line %d\n", t->lineno);
          }
          break;
        case ReturnK:
          { TreeNode* returnExp = t->child[0]; /* return expression */
            if (returnType == Void) { /* function return type is void */
              if (returnExp != NULL) { /* but return has expression */
                fprintf(listing, "Error: Invalid return at line %d\n", t->lineno);
              }
            } else { /* function return type is int or int[] or void[] */
              if (returnExp == NULL || returnExp->type != returnType) {
                fprintf(listing, "Error: Invalid return at line %d\n", t->lineno);
              }
            }
          }
          break;
        default:
          break;
      }
      break;
    default:
      break;
  }
  if (t->scope != NULL) {
    exit_scope(); /* if node has a scope, exit it */
  }
}

static void preCheckNode(TreeNode * t)
{
  if (t->nodekind == DeclK && t->kind.decl == FunDeclK) {
    returnType = t->type; /* store current function return type */
  }
  if (t->scope != NULL) {
    set_current_scope(t->scope); /* set current node's scope */
  }
}

/* Procedure typeCheck performs type checking 
 * by a postorder syntax tree traversal
 */
void typeCheck(TreeNode * syntaxTree)
{ set_current_scope(get_global_scope()); /* set to global scope before starting */
  traverse(syntaxTree,preCheckNode,checkNode);
  set_current_scope(NULL); /* reset current scope pointer after finishing */
}
