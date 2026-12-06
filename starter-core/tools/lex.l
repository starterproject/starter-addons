%{
/*
 * starter-db — lexer
 *
 * Copyright (C) 2026 Christian Brunello <brncrs@gmail.com>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif
#include <stdlib.h>
#include <string.h>
#include <glib.h>
#include "starter-db-ast.h"
#include "parse.h"

static char *
sdb_unquote (const char *text)
{
  size_t n = strlen (text);
  char *out;
  size_t i, j;

  if (n < 2)
    return g_strdup (text);
  out = g_malloc (n);
  j = 0;
  for (i = 1; i + 1 < n; i++)
    {
      if (text[i] == '\\' && i + 1 < n - 1)
	{
	  i++;
	  out[j++] = text[i];
	}
      else
	out[j++] = text[i];
    }
  out[j] = '\0';
  return out;
}
%}

%option noyywrap nounput noinput case-insensitive

%%

[ \t\r\n]+		;
"--".*			;

"SET"			return T_SET;
"HOST"			return T_HOST;
"PORT"			return T_PORT;
"USER"			return T_USER;
"PASSWORD"		return T_PASSWORD;
"DATABASE"		return T_DATABASE;
"FORMAT"		return T_FORMAT;
"SHOW"			return T_SHOW;
"CONNECTION"		return T_CONNECTION;
"CONNECT"		return T_CONNECT;
"DISCONNECT"		return T_DISCONNECT;
"PING"			return T_PING;
"LIST"			return T_LIST;
"SERVICES"		return T_SERVICES;
"MATCHING"		return T_MATCHING;
"STATISTICS"		return T_STATISTICS;
"OF"			return T_OF;
"INPUTS"		return T_INPUTS;
"OUTPUTS"		return T_OUTPUTS;
"INPUT"			return T_INPUT;
"OUTPUT"		return T_OUTPUT;
"DESCRIBE"		return T_DESCRIBE;
"READ"			return T_READ;
"SINCE"			return T_SINCE;
"UNTIL"			return T_UNTIL;
"LAST"			return T_LAST;
"LATEST"		return T_LATEST;
"RELATE"		return T_RELATE;
"DUMP"			return T_DUMP;
"STATS"			return T_STATS;
"WITH"			return T_WITH;
"LABELS"		return T_LABELS;
"HISTORY"		return T_HISTORY;
"HELP"			return T_HELP;
"QUIT"			return T_QUIT;
"EXIT"			return T_EXIT;
"TABLE"			return T_TABLE;
"CSV"			return T_CSV;
"JSON"			return T_JSON;
"XML"			return T_XML;

";"			return T_SEMI;
","			return T_COMMA;

[0-9]+			{
			  yylval.ival = atoi (yytext);
			  return T_NUMBER;
			}

\"([^\\"]|\\.)*\"	{
			  yylval.sval = sdb_unquote (yytext);
			  return T_STRING;
			}

'([^\\']|\\.)*'		{
			  yylval.sval = sdb_unquote (yytext);
			  return T_STRING;
			}

\/([^\\\/]|\\.)*\/	{
			  /* /regex/ -> strip slashes */
			  size_t n = strlen (yytext);
			  char *s = g_strndup (yytext + 1, n >= 2 ? n - 2 : 0);
			  yylval.sval = s;
			  return T_REGEX;
			}

[A-Za-z_][A-Za-z0-9_]*	{
			  yylval.sval = g_strdup (yytext);
			  return T_IDENT;
			}

.			{
			  return T_ERROR;
			}

%%
