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

#ifndef YY_YY_PARSE_H_INCLUDED
# define YY_YY_PARSE_H_INCLUDED
/* Debug traces.  */
#ifndef YYDEBUG
# define YYDEBUG 0
#endif
#if YYDEBUG
extern int yydebug;
#endif
/* "%code requires" blocks.  */
#line 39 "parse.y"

#include "starter-db-ast.h"

#line 53 "parse.h"

/* Token kinds.  */
#ifndef YYTOKENTYPE
# define YYTOKENTYPE
  enum yytokentype
  {
    YYEMPTY = -2,
    YYEOF = 0,                     /* "end of file"  */
    YYerror = 256,                 /* error  */
    YYUNDEF = 257,                 /* "invalid token"  */
    T_SET = 258,                   /* T_SET  */
    T_HOST = 259,                  /* T_HOST  */
    T_PORT = 260,                  /* T_PORT  */
    T_USER = 261,                  /* T_USER  */
    T_PASSWORD = 262,              /* T_PASSWORD  */
    T_DATABASE = 263,              /* T_DATABASE  */
    T_FORMAT = 264,                /* T_FORMAT  */
    T_SHOW = 265,                  /* T_SHOW  */
    T_CONNECTION = 266,            /* T_CONNECTION  */
    T_CONNECT = 267,               /* T_CONNECT  */
    T_DISCONNECT = 268,            /* T_DISCONNECT  */
    T_PING = 269,                  /* T_PING  */
    T_LIST = 270,                  /* T_LIST  */
    T_SERVICES = 271,              /* T_SERVICES  */
    T_MATCHING = 272,              /* T_MATCHING  */
    T_STATISTICS = 273,            /* T_STATISTICS  */
    T_OF = 274,                    /* T_OF  */
    T_INPUTS = 275,                /* T_INPUTS  */
    T_OUTPUTS = 276,               /* T_OUTPUTS  */
    T_INPUT = 277,                 /* T_INPUT  */
    T_OUTPUT = 278,                /* T_OUTPUT  */
    T_DESCRIBE = 279,              /* T_DESCRIBE  */
    T_READ = 280,                  /* T_READ  */
    T_SINCE = 281,                 /* T_SINCE  */
    T_UNTIL = 282,                 /* T_UNTIL  */
    T_LAST = 283,                  /* T_LAST  */
    T_LATEST = 284,                /* T_LATEST  */
    T_RELATE = 285,                /* T_RELATE  */
    T_DUMP = 286,                  /* T_DUMP  */
    T_STATS = 287,                 /* T_STATS  */
    T_WITH = 288,                  /* T_WITH  */
    T_LABELS = 289,                /* T_LABELS  */
    T_HISTORY = 290,               /* T_HISTORY  */
    T_HELP = 291,                  /* T_HELP  */
    T_QUIT = 292,                  /* T_QUIT  */
    T_EXIT = 293,                  /* T_EXIT  */
    T_TABLE = 294,                 /* T_TABLE  */
    T_CSV = 295,                   /* T_CSV  */
    T_JSON = 296,                  /* T_JSON  */
    T_XML = 297,                   /* T_XML  */
    T_SEMI = 298,                  /* T_SEMI  */
    T_COMMA = 299,                 /* T_COMMA  */
    T_ERROR = 300,                 /* T_ERROR  */
    T_NUMBER = 301,                /* T_NUMBER  */
    T_STRING = 302,                /* T_STRING  */
    T_REGEX = 303,                 /* T_REGEX  */
    T_IDENT = 304                  /* T_IDENT  */
  };
  typedef enum yytokentype yytoken_kind_t;
#endif
/* Token kinds.  */
#define YYEMPTY -2
#define YYEOF 0
#define YYerror 256
#define YYUNDEF 257
#define T_SET 258
#define T_HOST 259
#define T_PORT 260
#define T_USER 261
#define T_PASSWORD 262
#define T_DATABASE 263
#define T_FORMAT 264
#define T_SHOW 265
#define T_CONNECTION 266
#define T_CONNECT 267
#define T_DISCONNECT 268
#define T_PING 269
#define T_LIST 270
#define T_SERVICES 271
#define T_MATCHING 272
#define T_STATISTICS 273
#define T_OF 274
#define T_INPUTS 275
#define T_OUTPUTS 276
#define T_INPUT 277
#define T_OUTPUT 278
#define T_DESCRIBE 279
#define T_READ 280
#define T_SINCE 281
#define T_UNTIL 282
#define T_LAST 283
#define T_LATEST 284
#define T_RELATE 285
#define T_DUMP 286
#define T_STATS 287
#define T_WITH 288
#define T_LABELS 289
#define T_HISTORY 290
#define T_HELP 291
#define T_QUIT 292
#define T_EXIT 293
#define T_TABLE 294
#define T_CSV 295
#define T_JSON 296
#define T_XML 297
#define T_SEMI 298
#define T_COMMA 299
#define T_ERROR 300
#define T_NUMBER 301
#define T_STRING 302
#define T_REGEX 303
#define T_IDENT 304

/* Value type.  */
#if ! defined YYSTYPE && ! defined YYSTYPE_IS_DECLARED
typedef union { int ival; char *sval; SdbFormat fmt; SdbIoKind iok; SdbDumpTarget dtarget; SdbRelateItem *ritem; } YYSTYPE;
# define YYSTYPE_IS_TRIVIAL 1
# define YYSTYPE_IS_DECLARED 1
#endif


extern YYSTYPE yylval;


int yyparse (void);


#endif /* !YY_YY_PARSE_H_INCLUDED  */
