/****************************************************/
/* File: tiny.y                                     */
/* The TINY Yacc/Bison specification file           */
/* Compiler Construction: Principles and Practice   */
/* Kenneth C. Louden                                */
/****************************************************/
%{
#define YYPARSER /* distinguishes Yacc output from other code files */

#include "globals.h"
#include "util.h"
#include "scan.h"
#include "parse.h"

#define YYSTYPE TreeNode *
static char * savedName; /* for use in assignments */
static int savedLineNo;  /* ditto */
static TreeNode * savedTree; /* stores syntax tree for later return */
static int yylex(void); // added 11/2/11 to ensure no conflict with lex

%}

%token IF ELSE WHILE RETURN INT VOID /* reserved word */
%token ID NUM 
%token LPAREN RPAREN SEMI LBRACE RBRACE LCURLY RCURLY COMMA /* need no precedence/associativity */
%token ERROR 

%right ASSIGN /* right associcative & most lower precedence*/
%nonassoc LT LE GT GE NE EQ /* non associative */
%left PLUS MINUS /* left associative & lower precedence than * or / */
%left TIMES OVER /* left associative & most higher precedence */

%% /* Grammar for CMINUS */

program             : declaration_list
                        { savedTree = $1;} 
                    ; /* entry Grammar for program start */
identifier          : ID 
                        { $$ = newExpNode(VarK);
                          $$->attr.name = copyString(tokenString); 
                        }
                    ; /* make new grammar 'identifier' for saving ID declaration info */
number              : NUM
                        { $$ = newExpNode(ConstK);
                          $$->attr.val = atoi(tokenString);
                        }
                    ; /* make new grammar 'number' for saving const number info */
declaration_list    : declaration_list declaration
                        { YYSTYPE t = $1;
                          if (t != NULL)
                          { while (t->sibling != NULL)
                                t = t->sibling;
                            t->sibling = $2;
                            $$ = $1; }
                            else $$ = $2;
                        } /* concat the "declaration" as the sibling node */
                    | declaration  { $$ = $1; }
                    ;
declaration         : var_declaration { $$ = $1; }
                    | fun_declaration { $$ = $1; }
                    ;
var_declaration     : type_specifier identifier SEMI 
                        { $$ = newDeclNode(VarDeclK);
                          $$->lineno = $2->lineno;
                          $$->attr.name = $2->attr.name;
                          $$->type = $1->type;
                        } /* create newDeclNode with the VarDeclK and set the lineno as identifier->lineno (it can be used in semantic analysis) */
                    | type_specifier identifier LBRACE number RBRACE SEMI
                        { $$ = newDeclNode(VarDeclK);
                          $$->lineno = $2->lineno;
                          $$->attr.name = $2->attr.name;
                          $$->child[0] = $4;
                          if ($1->type == Void) $$->type = VoidArr;
                          else if ($1->type == Integer) $$->type = IntArr;
                        } /* using brace means that it's type is Void/Int Array */
                    ;
type_specifier      : INT
                        { $$ = newExpNode(ConstK);
                          $$->type = Integer;
                        }
                    | VOID
                        { $$ = newExpNode(ConstK);
                          $$->type = Void;
                        }
                    ; /* set the Const type with Integer or Void */
fun_declaration     : type_specifier identifier LPAREN params RPAREN compound_stmt
                        { $$ = newDeclNode(FunDeclK);
                          $$->lineno = $2->lineno;
                          $$->attr.name = $2->attr.name;
                          $$->type = $1->type;
                          $$->child[0] = $4;
                          $$->child[1] = $6;
                          $6->isFunct = 1;
                        }
                    ; /* need to make newDeclNode with FunDeclK and the lineno as identifier->lineno & add paras and compound_stmt to child */
params              : param_list { $$ = $1; }
                    | VOID
                        { $$ = newDeclNode(ParamK);
                          $$->type = Void;
                        }
                    ;
param_list          : param_list COMMA param
                        { YYSTYPE t = $1;
                          if (t != NULL)
                          { while (t->sibling != NULL)
                                t = t->sibling;
                            t->sibling = $3;
                            $$ = $1; }
                            else $$ = $3;
                        } /* concat the param as the sibling node */
                    | param { $$ = $1; }
                    ;
param               : type_specifier identifier
                        { $$ = newDeclNode(ParamK);
                          $$->lineno = $2->lineno;
                          $$->attr.name = $2->attr.name;
                          $$->type = $1->type;
                        } /* make newDeclNode with ParamK & set lineno as identifier->lineno */
                    | type_specifier identifier LBRACE RBRACE
                        { $$ = newDeclNode(ParamK);
                          $$->lineno = $2->lineno;
                          $$->attr.name = $2->attr.name;
                          if ($1->type == Integer) $$->type = IntArr;
                          else if ($1->type == Void) $$->type = VoidArr;
                        }
                    ; /* using brace means that it's type is Void/Int Array */
compound_stmt       : LCURLY local_declarations statement_list RCURLY
                        { $$ = newStmtNode(CompK);
                          $$->child[0] = $2;
                          $$->child[1] = $3;
                        }
                    ; /* make newStmtNode with CompK and add local_declarations and statement_list to child */
local_declarations  : local_declarations var_declaration
                        { YYSTYPE t = $1;
                          if (t != NULL)
                          { while (t->sibling != NULL)
                                t = t->sibling;
                            t->sibling = $2;
                            $$ = $1; }
                            else $$ = $2;
                        } /* concat the "var_declaration" as the sibling node */
                    | { $$ = NULL; }
                    ;
statement_list      : statement_list statement
                        { YYSTYPE t = $1;
                          if (t != NULL)
                          { while (t->sibling != NULL)
                                t = t->sibling;
                            t->sibling = $2;
                            $$ = $1; }
                            else $$ = $2;
                        } /* concat the "statement" as the sibling node */
                    | { $$ = NULL; }
                    ;
statement           : matched_statement { $$ = $1; }
                    | unmatched_statement { $$ = $1; }
                    ;
non_if_statement    : expression_stmt { $$ = $1; }
                    | compound_stmt { $$ = $1; }
                    | iteration_stmt { $$ = $1; }
                    | return_stmt { $$ = $1; }
                    ;
matched_statement   : IF LPAREN expression RPAREN matched_statement ELSE matched_statement
                        { $$ = newStmtNode(IfElseK);
                          $$->child[0] = $3;
                          $$->child[1] = $5;
                          $$->child[2] = $7;
                          $$->lineno = $7->lineno;
                        } /* make newStmtNode with IfElseK and add expression, matched_statement, matched_statement to child */
                    | non_if_statement { $$ = $1; }
                    ;
unmatched_statement : IF LPAREN expression RPAREN statement
                        { $$ = newStmtNode(IfK);
                          $$->child[0] = $3;
                          $$->child[1] = $5;
                          $$->lineno = $5->lineno;
                        } /* make newStmtNode with IfK and add expression and statement as child */
                    | IF LPAREN expression RPAREN matched_statement ELSE unmatched_statement
                        { $$ = newStmtNode(IfElseK);
                            $$->child[0] = $3;
                            $$->child[1] = $5;
                            $$->child[2] = $7;
                            $$->lineno = $7->lineno;
                        } /* make newStmtNode with IfElseK & add expression, matched_statement, unmatched_statement to child */
                    ;
expression_stmt     : expression SEMI { $$ = $1; }
                    | SEMI { $$ = NULL; }
                    ;
iteration_stmt      : WHILE LPAREN expression RPAREN statement
                        { $$ = newStmtNode(IterK);
                          $$->child[0] = $3;
                          $$->child[1] = $5;
                        } /* make newStmtNode with IterK and add expression and statement to child */
                    ;
return_stmt         : RETURN SEMI { $$ = newStmtNode(ReturnK); }
                    | RETURN expression SEMI
                        { $$ = newStmtNode(ReturnK);
                          $$->child[0] = $2;
                        } /* make newStmtNode with ReturnK and add expression to child */
                    ;
expression          : var ASSIGN expression
                        { $$ = newExpNode(AssignK);
                          $$->child[0] = $1;
                          $$->child[1] = $3;
                          $$->lineno = $1->lineno;
                        } /* make newExpNode with AssignK and add var and expression to child */
                    | simple_expression { $$ = $1; }
                    ;
var                 : identifier { $$ = $1; }
                    | identifier LBRACE expression RBRACE
                        { $$ = $1;
                          $$->child[0] = $3;
                        } /* add expression as child to identifier for array variable */
                    ;
simple_expression   : additive_expression relop additive_expression
                        { $$ = $2;
                          $$->child[0] = $1;
                          $$->child[1] = $3;
                          $$->lineno = $1->lineno;
                        } /* make relop node and add two additive_expression as child */
                    | additive_expression { $$ = $1; }
                    ;
relop               : LE { $$ = newExpNode(OpK); $$->attr.op = LE; }
                    | LT { $$ = newExpNode(OpK); $$->attr.op = LT; }
                    | GT { $$ = newExpNode(OpK); $$->attr.op = GT; }
                    | GE { $$ = newExpNode(OpK); $$->attr.op = GE; }
                    | EQ { $$ = newExpNode(OpK); $$->attr.op = EQ; }
                    | NE { $$ = newExpNode(OpK); $$->attr.op = NE; } 
                    ; /* create newExpNode with OpK and set the attr.op corresponding to the correct operator */
additive_expression : additive_expression addop term 
                        { $$ = $2;
                          $$->child[0] = $1;
                          $$->child[1] = $3;
                          $$->lineno = $1->lineno;
                        } /* make addop node and add two term as child */
                    | term { $$ = $1; }
                    ;
addop               : PLUS { $$ = newExpNode(OpK); $$->attr.op = PLUS; }
                    | MINUS { $$ = newExpNode(OpK); $$->attr.op = MINUS; }
                    ; /* create newExpNode with OpK and set the attr.op corresponding to the correct operator */
term                : term mulop factor
                        { $$ = $2;
                          $$->child[0] = $1;
                          $$->child[1] = $3;
                          $$->lineno = $1->lineno;
                        } /* make mulop node and add two factor as child */
                    | factor { $$ = $1; }
                    ;
mulop               : TIMES { $$ = newExpNode(OpK); $$->attr.op = TIMES; }
                    | OVER { $$ = newExpNode(OpK); $$->attr.op = OVER; }
                    ; /* create newExpNode with OpK and set the attr.op corresponding to the correct operator */
factor              : LPAREN expression RPAREN { $$ = $2; }
                    | var { $$ = $1; }
                    | call { $$ = $1; }
                    | number { $$ = $1; }
                    ;
call                : identifier LPAREN args RPAREN
                        { $$ = newExpNode(CallK);
                          $$->attr.name = $1->attr.name;
                          $$->lineno = $1->lineno;
                          $$->child[0] = $3;
                        } /* make newExpNode with CallK & set the attr.name as identifier->attr.name & add args to child */
                    ;
args                : arg_list { $$ = $1; }
                    | { $$ = NULL; }
                    ;
arg_list            : arg_list COMMA expression
                        { YYSTYPE t = $1;
                          if (t != NULL)
                          { while (t->sibling != NULL)
                                t = t->sibling;
                            t->sibling = $3;
                            $$ = $1; }
                            else $$ = $3;
                        } /* concat the "expression" as the sibling node */
                    | expression { $$ = $1; }
                    ;


%%

int yyerror(char * message)
{ fprintf(listing,"Syntax error at line %d: %s\n",lineno,message);
  fprintf(listing,"Current token: ");
  printToken(yychar,tokenString);
  Error = TRUE;
  return 0;
}

/* yylex calls getToken to make Yacc/Bison output
 * compatible with ealier versions of the TINY scanner
 */
static int yylex(void)
{ return getToken(); }

TreeNode * parse(void)
{ yyparse();
  return savedTree;
}

