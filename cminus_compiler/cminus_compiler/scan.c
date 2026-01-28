/****************************************************/
/* File: scan.c                                     */
/* The scanner implementation for the TINY compiler */
/* Compiler Construction: Principles and Practice   */
/* Kenneth C. Louden                                */
/****************************************************/

#include "globals.h"
#include "util.h"
#include "scan.h"

/* states in scanner DFA */
typedef enum
   { START,INEQ,INNE,INLT,INGT,INOVER,INCOMMENT,INCOMMENT_,INNUM,INID,DONE } // add some state for designed DFA
   StateType;

/* lexeme of identifier or reserved word */
char tokenString[MAXTOKENLEN+1];

/* BUFLEN = length of the input buffer for
   source code lines */
#define BUFLEN 256

static char lineBuf[BUFLEN]; /* holds the current line */
static int linepos = 0; /* current position in LineBuf */
static int bufsize = 0; /* current size of buffer string */
static int EOF_flag = FALSE; /* corrects ungetNextChar behavior on EOF */

/* getNextChar fetches the next non-blank character
   from lineBuf, reading in a new line if lineBuf is
   exhausted */
static int getNextChar(void)
{ if (!(linepos < bufsize))
  { lineno++;
    if (fgets(lineBuf,BUFLEN-1,source))
    { if (EchoSource) fprintf(listing,"%4d: %s",lineno,lineBuf);
      bufsize = strlen(lineBuf);
      linepos = 0;
      return lineBuf[linepos++];
    }
    else
    { EOF_flag = TRUE;
      return EOF;
    }
  }
  else return lineBuf[linepos++];
}

/* ungetNextChar backtracks one character
   in lineBuf */
static void ungetNextChar(void)
{ if (!EOF_flag) linepos-- ;}

/* lookup table of reserved words */
static struct
    { char* str;
      TokenType tok;
    } reservedWords[MAXRESERVED]
   = {{"if",IF},{"else",ELSE},{"while",WHILE},
      {"return",RETURN},{"int",INT},{"void",VOID}}; // fix to 6 reserved words

/* lookup an identifier to see if it is a reserved word */
/* uses linear search */
static TokenType reservedLookup (char * s)
{ int i;
  for (i=0;i<MAXRESERVED;i++)
    if (!strcmp(s,reservedWords[i].str))
      return reservedWords[i].tok;
  return ID;
}

/****************************************/
/* the primary function of the scanner  */
/****************************************/
/* function getToken returns the 
 * next token in source file
 */
TokenType getToken(void)
{  /* index for storing into tokenString */
   int tokenStringIndex = 0;
   /* holds current token to be returned */
   TokenType currentToken;
   /* current state - always begins at START */
   StateType state = START;
   /* flag to indicate save to tokenString */
   int save;
   while (state != DONE)
   { int c = getNextChar();
     save = TRUE;
     switch (state)
     { case START:
         if (isdigit(c))
           state = INNUM; // if the character is a digit, go to INNUM state
         else if (isalpha(c))
           state = INID; // if the character is a letter, go to INID state
         else if (c == '=')
           state = INEQ; // if the character is '=', go to INEQ state which checks if the next character is also '='(EQ). if not, return ASSIGN token
         else if (c == '!')
           state = INNE; // if the character is '!', go to INNE state which checks if the next character is '='(NE). if not, return ERROR token
         else if (c == '<')
           state = INLT; // if the character is '<', go to INLT state which checks if the next character is '='(LE). if not, return LT token
         else if (c == '>')
           state = INGT; // if the character is '>', go to INGT state which checks if the next character is '='(GE). if not, return GT token
         else if (c == '/')
         {
           save = FALSE;
           state = INOVER; // if the character is '/', go to INOVER state which checks if the next character is also '*'(COMMENT). if not, return OVER token
         }
         else if ((c == ' ') || (c == '\t') || (c == '\n'))
           save = FALSE; // if the character is a whitespace, ignore it
         else
         { state = DONE; // if the character is a special symbol, return the corresponding token
           switch (c)
           { case EOF:
               save = FALSE;
               currentToken = ENDFILE;
               break;
             case '+':
               currentToken = PLUS;
               break;
             case '-':
               currentToken = MINUS;
               break;
             case '*':
               currentToken = TIMES;
               break;
             case ';':
               currentToken = SEMI;
               break;
             case ',':
               currentToken = COMMA;
               break;
             case '(':
               currentToken = LPAREN;
               break;
             case ')':
               currentToken = RPAREN;
               break;
             case '[':
               currentToken = LBRACE;
               break;
             case ']':
               currentToken = RBRACE;
               break;
             case '{':
               currentToken = LCURLY;
               break;
             case '}':
               currentToken = RCURLY;
               break;
             default:
               currentToken = ERROR;
               break;
           }
         }
         break;
       case INEQ: // check for EQ or ASSIGN
         state = DONE;
         if (c == '=') // if the next character is '=', return EQ token
           currentToken = EQ;
         else // if the next character is not '=', return ASSIGN token and backup the character
         {
           ungetNextChar();
           save = FALSE;
           currentToken = ASSIGN;
         }
         break;
       case INNE: // check for NE or ERROR
         state = DONE;
         if (c == '=') // if the next character is '=', return NE token
           currentToken = NE;
         else // if the next character is not '=', return ERROR token and backup the character
         {
           ungetNextChar();
           save = FALSE;
           currentToken = ERROR;
         }
         break;
       case INLT: // check for LE or LT
         state = DONE;
         if (c == '=')
           currentToken = LE; // if the next character is '=', return LE token
         else // if the next character is not '=', return LT token and backup the character
         {
           ungetNextChar();
           save = FALSE;
           currentToken = LT;
         }
         break;
       case INGT: // check for GE or GT
         state = DONE;
         if (c == '=')
           currentToken = GE; // if the next character is '=', return GE token
         else // if the next character is not '=', return GT token and backup the character
         {
           ungetNextChar();
           save = FALSE;
           currentToken = GT;
         }
         break;
       case INOVER: // check for COMMENT or OVER
         save = FALSE;
         if (c == '*') // if the next character is '*', go to INCOMMENT
           state = INCOMMENT;
         else // if the next character is not '*', return OVER token and backup the character
         {
           state = DONE;
           ungetNextChar();
           currentToken = OVER;
         }
         break;
       case INCOMMENT:
         save = FALSE;
         if (c == EOF)
         { state = DONE;
           currentToken = ENDFILE; // fix to return ENDFILE if EOF before closing comment
         }
         else if (c == '*') state = INCOMMENT_; // if the character is '*', go to INCOMMENT_ to check if the next character is '/'(end of comment)
         break;
       case INCOMMENT_:
         save = FALSE;
         if (c == EOF)
         {
           state = DONE;
           currentToken = ENDFILE; // fix to return ENDFILE if EOF before closing comment
         }
         else if (c == '/') state = START; // if the character is '/', go back to START state (end of comment)
         else state = INCOMMENT; // if the character is not '/', go back to INCOMMENT state (it is not finished yet)
         break;
       case INNUM:
         if (!isdigit(c)) // nothing to change
         { /* backup in the input */
           ungetNextChar();
           save = FALSE;
           state = DONE;
           currentToken = NUM;
         }
         break;
       case INID:
         if (!isalpha(c) && !isdigit(c)) // it is still ID if the character is a letter or a digit
         { /* backup in the input */
           ungetNextChar();
           save = FALSE;
           state = DONE;
           currentToken = ID;
         }
         break;
       case DONE:
       default: /* should never happen */
         fprintf(listing,"Scanner Bug: state= %d\n",state);
         state = DONE;
         currentToken = ERROR;
         break;
     }
     if ((save) && (tokenStringIndex <= MAXTOKENLEN))
       tokenString[tokenStringIndex++] = (char) c;
     if (state == DONE)
     { tokenString[tokenStringIndex] = '\0';
       if (currentToken == ID)
         currentToken = reservedLookup(tokenString);
     }
   }
   if (TraceScan) {
     fprintf(listing,"\t%d: ",lineno);
     printToken(currentToken,tokenString);
   }
   return currentToken;
} /* end getToken */

