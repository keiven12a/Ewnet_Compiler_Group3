/* A Bison parser, made by GNU Bison 3.8.2.  */

/* Bison interface for Yacc-like parsers in C

   Copyright (C) 1984, 1989-1990, 2000-2015, 2018-2021 Free Software Foundation,
   Inc.

   This program is free software: you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation, either version 3 of the License, or
   (at your option) any later version.

   This program is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU General Public License for more details.

   You should have received a copy of the GNU General Public License
   along with this program.  If not, see <https://www.gnu.org/licenses/>.  */

/* As a special exception, you may create a larger work that contains
   part or all of the Bison parser skeleton and distribute that work
   under terms of your choice, so long as that work isn't itself a
   parser generator using the skeleton or a modified version thereof
   as a parser skeleton.  Alternatively, if you modify or redistribute
   the parser skeleton itself, you may (at your option) remove this
   special exception, which will cause the skeleton and the resulting
   Bison output files to be licensed under the GNU General Public
   License without this special exception.

   This special exception was added by the Free Software Foundation in
   version 2.2 of Bison.  */

/* DO NOT RELY ON FEATURES THAT ARE NOT DOCUMENTED in the manual,
   especially those whose name start with YY_ or yy_.  They are
   private implementation details that can be changed or removed.  */

#ifndef YY_YY_EWNET_PARSER_TAB_H_INCLUDED
# define YY_YY_EWNET_PARSER_TAB_H_INCLUDED
/* Debug traces.  */
#ifndef YYDEBUG
# define YYDEBUG 0
#endif
#if YYDEBUG
extern int yydebug;
#endif
/* "%code requires" blocks.  */
#line 1 "Ewnet_parser.y"

    struct AstNode;
    struct AstList;

#line 54 "Ewnet_parser.tab.h"

/* Token kinds.  */
#ifndef YYTOKENTYPE
# define YYTOKENTYPE
  enum yytokentype
  {
    YYEMPTY = -2,
    YYEOF = 0,                     /* "end of file"  */
    YYerror = 256,                 /* error  */
    YYUNDEF = 257,                 /* "invalid token"  */
    KW_EWNET = 258,                /* KW_EWNET  */
    KW_OPEN = 259,                 /* KW_OPEN  */
    KW_SEAL = 260,                 /* KW_SEAL  */
    KW_CLAIM = 261,                /* KW_CLAIM  */
    KW_WHOLE = 262,                /* KW_WHOLE  */
    KW_DECI = 263,                 /* KW_DECI  */
    KW_TEXT = 264,                 /* KW_TEXT  */
    KW_TRUTH = 265,                /* KW_TRUTH  */
    KW_VERIFY = 266,               /* KW_VERIFY  */
    KW_OTHERWISE = 267,            /* KW_OTHERWISE  */
    KW_HOLD = 268,                 /* KW_HOLD  */
    KW_HEAR = 269,                 /* KW_HEAR  */
    KW_SPEAK = 270,                /* KW_SPEAK  */
    KW_FACT = 271,                 /* KW_FACT  */
    KW_MYTH = 272,                 /* KW_MYTH  */
    ID = 273,                      /* ID  */
    TEXT_LIT = 274,                /* TEXT_LIT  */
    INT_LIT = 275,                 /* INT_LIT  */
    DECI_LIT = 276,                /* DECI_LIT  */
    ASSIGN = 277,                  /* ASSIGN  */
    PLUS = 278,                    /* PLUS  */
    MINUS = 279,                   /* MINUS  */
    STAR = 280,                    /* STAR  */
    SLASH = 281,                   /* SLASH  */
    MOD = 282,                     /* MOD  */
    EQ = 283,                      /* EQ  */
    NEQ = 284,                     /* NEQ  */
    LE = 285,                      /* LE  */
    GE = 286,                      /* GE  */
    LT = 287,                      /* LT  */
    GT = 288,                      /* GT  */
    AND = 289,                     /* AND  */
    OR = 290,                      /* OR  */
    NOT = 291,                     /* NOT  */
    COLON = 292,                   /* COLON  */
    DOT = 293,                     /* DOT  */
    COMMA = 294,                   /* COMMA  */
    LPAREN = 295,                  /* LPAREN  */
    RPAREN = 296,                  /* RPAREN  */
    LBRACK = 297,                  /* LBRACK  */
    RBRACK = 298,                  /* RBRACK  */
    UMINUS = 299                   /* UMINUS  */
  };
  typedef enum yytokentype yytoken_kind_t;
#endif

/* Value type.  */
#if ! defined YYSTYPE && ! defined YYSTYPE_IS_DECLARED
union YYSTYPE
{
#line 769 "Ewnet_parser.y"

    long long       ival;
    double          dval;
    char           *sval;
    int             tval;
    struct AstNode *node;
    struct AstList *list;

#line 124 "Ewnet_parser.tab.h"

};
typedef union YYSTYPE YYSTYPE;
# define YYSTYPE_IS_TRIVIAL 1
# define YYSTYPE_IS_DECLARED 1
#endif


extern YYSTYPE yylval;


int yyparse (void);


#endif /* !YY_YY_EWNET_PARSER_TAB_H_INCLUDED  */
