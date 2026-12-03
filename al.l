
%option yylineno

%{
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "parser.h"



// #define YY_DECL int alpha_yylex (void* ylval)

extern int yylineno;

typedef struct alpha_token_t {
    unsigned int line_number;
    unsigned int idcounter;
    char* lexeme;
    char* type;
    char* type2;
    char* var;
    struct alpha_token_t* next;
} alpha_token_t;

//struct to represent comments
typedef struct Comment {
    int start_line;
    int end_line;
    struct Comment* next;
} Comment;


void add_token(alpha_token_t* new_token);
void printTokenList(alpha_token_t* head);
alpha_token_t* head = NULL;
alpha_token_t* last = NULL;
Comment* comment_stack = NULL;

int idcounter = 1;
int newline_count = 1;
int inside_comment = 0;
int strcounter = 0;

void push_comment(int start_line) {
    Comment* new_comment = (Comment*)malloc(sizeof(Comment));
    new_comment->start_line = start_line;
    new_comment->end_line = 0;
    new_comment->next = comment_stack;
    comment_stack = new_comment;
}

void pop_comment(int end_line /*void* ylval*/) {
    if (comment_stack != NULL) {
        comment_stack->end_line = end_line;
        
        alpha_token_t* t = malloc(sizeof(alpha_token_t));
        
        t->line_number = comment_stack->start_line;
        t->idcounter   = idcounter++;

        char block[32];
        snprintf(block, sizeof(block), "%d - %d", comment_stack->start_line, comment_stack->end_line);

        t->lexeme = strdup(block);
        t->type   = strdup("COMMENT");
        t->type2  = strdup("BLOCK_COMMENT");
        t->var    = strdup("<-enumerated");

        add_token(t);

        Comment* temp = comment_stack;
        comment_stack = comment_stack->next;
        free(temp);
        if (comment_stack == NULL) {
            inside_comment = 0;
        }
    }
}



void check_unclosed_comments() {
    while (comment_stack != NULL) {
        printf("Warning: Comment starting at line %d is not closed.\n", comment_stack->start_line);
        Comment* temp = comment_stack;
        comment_stack = comment_stack->next;
        free(temp);
    }
}
%}

/* These patterns help recognize different parts of code, like numbers, words, commands, and symbols,
 * making it easier to understand and organize */
DIGIT [0-9]
REAL {DIGIT}+"."{DIGIT}+
LETTER [A-Za-z]
ID {LETTER}([A-Za-z0-9_])*
INT {DIGIT}+
STRING \"([^\"\\]|\\(.|\n))*\"
NEWLINE \n

%%

"if" {if(!inside_comment){
    alpha_token_t* t = malloc(sizeof(alpha_token_t));
    t->line_number = yylineno;
    t->idcounter   = idcounter++;
    t->lexeme      = strdup(yytext);
    t->type        = strdup("KEYWORD");
    t->type2       = strdup("IF");
    t->var         = strdup("<-enumerated");
    add_token(t);
       return IF;
    }}

"else" {if(!inside_comment){
    alpha_token_t* t = malloc(sizeof(alpha_token_t));
    t->line_number = yylineno;
    t->idcounter   = idcounter++;
    t->lexeme      = strdup(yytext);
    t->type        = strdup("KEYWORD");
    t->type2       = strdup("ELSE");
    t->var         = strdup("<-enumerated");
    add_token(t);
       return ELSE;
    }}

"while" {if(!inside_comment){
    alpha_token_t* t = malloc(sizeof(alpha_token_t));
    t->line_number = yylineno;
    t->idcounter   = idcounter++;
    t->lexeme      = strdup(yytext);
    t->type        = strdup("KEYWORD");
    t->type2       = strdup("WHILE");
    t->var         = strdup("<-enumerated");
    add_token(t);
       return WHILE;
    }}
"for" {if(!inside_comment){
    alpha_token_t* t = malloc(sizeof(alpha_token_t));
    t->line_number = yylineno;
    t->idcounter   = idcounter++;
    t->lexeme      = strdup(yytext);
    t->type        = strdup("KEYWORD");
    t->type2       = strdup("FOR");
    t->var         = strdup("<-enumerated");
    add_token(t);
       return FOR;
    }}
"function" {if(!inside_comment){
    alpha_token_t* t = malloc(sizeof(alpha_token_t));
    t->line_number = yylineno;
    t->idcounter   = idcounter++;
    t->lexeme      = strdup(yytext);
    t->type        = strdup("KEYWORD");
    t->type2       = strdup("FUNCTION");
    t->var         = strdup("<-enumerated");
    add_token(t);
       return FUNCTION;
    }}
"return" {if(!inside_comment){
    alpha_token_t* t = malloc(sizeof(alpha_token_t));
    t->line_number = yylineno;
    t->idcounter   = idcounter++;
    t->lexeme      = strdup(yytext);
    t->type        = strdup("KEYWORD");
    t->type2       = strdup("RETURN");
    t->var         = strdup("<-enumerated");
    add_token(t);
       return RETURN;
    }}
"break" {if(!inside_comment){
    alpha_token_t* t = malloc(sizeof(alpha_token_t));
    t->line_number = yylineno;
    t->idcounter   = idcounter++;
    t->lexeme      = strdup(yytext);
    t->type        = strdup("KEYWORD");
    t->type2       = strdup("BREAK");
    t->var         = strdup("<-enumerated");
    add_token(t);
       return BREAK;
    }}
"continue" {if(!inside_comment){
    alpha_token_t* t = malloc(sizeof(alpha_token_t));
    t->line_number = yylineno;
    t->idcounter   = idcounter++;
    t->lexeme      = strdup(yytext);
    t->type        = strdup("KEYWORD");
    t->type2       = strdup("CONTINUE");
    t->var         = strdup("<-enumerated");
    add_token(t);
       return CONTINUE;
    }}

"and" {if(!inside_comment){
    alpha_token_t* t = malloc(sizeof(alpha_token_t));
    t->line_number = yylineno;
    t->idcounter   = idcounter++;
    t->lexeme      = strdup(yytext);
    t->type        = strdup("KEYWORD");
    t->type2       = strdup("AND");
    t->var         = strdup("<-enumerated");
    add_token(t);
       return AND;
    }}
"not" {if(!inside_comment){
    alpha_token_t* t = malloc(sizeof(alpha_token_t));
    t->line_number = yylineno;
    t->idcounter   = idcounter++;
    t->lexeme      = strdup(yytext);
    t->type        = strdup("KEYWORD");
    t->type2       = strdup("NOT");
    t->var         = strdup("<-enumerated");
    add_token(t);
       return NOT;
    }}
"or" {if(!inside_comment){
    alpha_token_t* t = malloc(sizeof(alpha_token_t));
    t->line_number = yylineno;
    t->idcounter   = idcounter++;
    t->lexeme      = strdup(yytext);
    t->type        = strdup("KEYWORD");
    t->type2       = strdup("OR");
    t->var         = strdup("<-enumerated");
    add_token(t);
       return OR;
    }}
"local" {if(!inside_comment){
    alpha_token_t* t = malloc(sizeof(alpha_token_t));
    t->line_number = yylineno;
    t->idcounter   = idcounter++;
    t->lexeme      = strdup(yytext);
    t->type        = strdup("KEYWORD");
    t->type2       = strdup("LOCAL");
    t->var         = strdup("<-enumerated");
    add_token(t);
       return LOCALID;
    }}
"true" {if(!inside_comment){
    alpha_token_t* t = malloc(sizeof(alpha_token_t));
    t->line_number = yylineno;
    t->idcounter   = idcounter++;
    t->lexeme      = strdup(yytext);
    t->type        = strdup("KEYWORD");
    t->type2       = strdup("TRUE");
    t->var         = strdup("<-enumerated");
    add_token(t);
       return TRUE;
    }}
"false" {if(!inside_comment){
    alpha_token_t* t = malloc(sizeof(alpha_token_t));
    t->line_number = yylineno;
    t->idcounter   = idcounter++;
    t->lexeme      = strdup(yytext);
    t->type        = strdup("KEYWORD");
    t->type2       = strdup("FALSE");
    t->var         = strdup("<-enumerated");
    add_token(t);
       return FALSE;
    }}
"nil" {if(!inside_comment){
    alpha_token_t* t = malloc(sizeof(alpha_token_t));
    t->line_number = yylineno;
    t->idcounter   = idcounter++;
    t->lexeme      = strdup(yytext);
    t->type        = strdup("KEYWORD");
    t->type2       = strdup("NIL");
    t->var         = strdup("<-enumerated");
    add_token(t);
       return NIL;
    }}


"==" {if (!inside_comment) {
    alpha_token_t* t = malloc(sizeof(alpha_token_t));
    t->line_number = yylineno;
    t->idcounter   = idcounter++;
    t->lexeme      = strdup(yytext);
    t->type        = strdup("OPERATOR");
    t->type2       = strdup("EQUALOP");
    t->var         = strdup("<-enumerated"); 

    add_token(t);
    
    return EQUALOP;
       
    }}
"!=" {if (!inside_comment) {
    alpha_token_t* t = malloc(sizeof(alpha_token_t));
    t->line_number = yylineno;
    t->idcounter   = idcounter++;
    t->lexeme      = strdup(yytext);
    t->type        = strdup("OPERATOR");
    t->type2       = strdup("UNEQUALOP");
    t->var         = strdup("<-enumerated"); 

    add_token(t);
    
    return UNEQUALOP;
       
    }}

">=" {if (!inside_comment) {
    alpha_token_t* t = malloc(sizeof(alpha_token_t));
    t->line_number = yylineno;
    t->idcounter   = idcounter++;
    t->lexeme      = strdup(yytext);
    t->type        = strdup("OPERATOR");
    t->type2       = strdup("GREATEREQUALOP");
    t->var         = strdup("<-enumerated"); 

    add_token(t);
    
    return GREATEREQUALOP;
       
    }}
"<=" {if (!inside_comment) {
    alpha_token_t* t = malloc(sizeof(alpha_token_t));
    t->line_number = yylineno;
    t->idcounter   = idcounter++;
    t->lexeme      = strdup(yytext);
    t->type        = strdup("OPERATOR");
    t->type2       = strdup("LESSEQUALOP");
    t->var         = strdup("<-enumerated"); 

    add_token(t);
    
    return LESSEQUALOP;
       
    }}
"++" {if (!inside_comment) {
    alpha_token_t* t = malloc(sizeof(alpha_token_t));
    t->line_number = yylineno;
    t->idcounter   = idcounter++;
    t->lexeme      = strdup(yytext);
    t->type        = strdup("OPERATOR");
    t->type2       = strdup("PLUSOP2");
    t->var         = strdup("<-enumerated"); 

    add_token(t);
    
    return PLUSOP2;
       
    }}
"--" {if (!inside_comment) {
    alpha_token_t* t = malloc(sizeof(alpha_token_t));
    t->line_number = yylineno;
    t->idcounter   = idcounter++;
    t->lexeme      = strdup(yytext);
    t->type        = strdup("OPERATOR");
    t->type2       = strdup("MINOP2");
    t->var         = strdup("<-enumerated"); 

    add_token(t);
    
    return MINOP2;
       
    }}
"=" {
    if (!inside_comment) {
        fprintf(stderr, "LEX: ASSIGNOP at line %d\n", yylineno);

        alpha_token_t* t = malloc(sizeof(alpha_token_t));
        t->line_number = yylineno;
        t->idcounter   = idcounter++;
        t->lexeme      = strdup(yytext);
        t->type        = strdup("OPERATOR");
        t->type2       = strdup("ASSIGNOP");
        t->var         = strdup("<-enumerated");
        add_token(t);

        return ASSIGNOP;
    }
}
"+" {if (!inside_comment) {
    alpha_token_t* t = malloc(sizeof(alpha_token_t));
    t->line_number = yylineno;
    t->idcounter   = idcounter++;
    t->lexeme      = strdup(yytext);
    t->type        = strdup("OPERATOR");
    t->type2       = strdup("PLUSOP");
    t->var         = strdup("<-enumerated"); 

    add_token(t);
    
    return PLUSOP;
       
    }}
"-" {if (!inside_comment) {
    alpha_token_t* t = malloc(sizeof(alpha_token_t));
    t->line_number = yylineno;
    t->idcounter   = idcounter++;
    t->lexeme      = strdup(yytext);
    t->type        = strdup("OPERATOR");
    t->type2       = strdup("MINOP");
    t->var         = strdup("<-enumerated"); 

    add_token(t);
    
    return MINOP;
       
    }}
"*" {if (!inside_comment) {
    alpha_token_t* t = malloc(sizeof(alpha_token_t));
    t->line_number = yylineno;
    t->idcounter   = idcounter++;
    t->lexeme      = strdup(yytext);
    t->type        = strdup("OPERATOR");
    t->type2       = strdup("MULOP");
    t->var         = strdup("<-enumerated"); 

    add_token(t);
    
    return MULOP;
       
    }}
"/" {if (!inside_comment) {
    alpha_token_t* t = malloc(sizeof(alpha_token_t));
    t->line_number = yylineno;
    t->idcounter   = idcounter++;
    t->lexeme      = strdup(yytext);
    t->type        = strdup("OPERATOR");
    t->type2       = strdup("DIVOP");
    t->var         = strdup("<-enumerated"); 

    add_token(t);
    
    return DIVOP;
       
    }}
"%" {if (!inside_comment) {
    alpha_token_t* t = malloc(sizeof(alpha_token_t));
    t->line_number = yylineno;
    t->idcounter   = idcounter++;
    t->lexeme      = strdup(yytext);
    t->type        = strdup("OPERATOR");
    t->type2       = strdup("MODOP");
    t->var         = strdup("<-enumerated"); 

    add_token(t);
    
    return MODOP;
       
    }}
">" {if (!inside_comment) {
    alpha_token_t* t = malloc(sizeof(alpha_token_t));
    t->line_number = yylineno;
    t->idcounter   = idcounter++;
    t->lexeme      = strdup(yytext);
    t->type        = strdup("OPERATOR");
    t->type2       = strdup("GREATEROP");
    t->var         = strdup("<-enumerated"); 

    add_token(t);
    
    return GREATEROP;
       
    }}
"<" {if (!inside_comment) {
    alpha_token_t* t = malloc(sizeof(alpha_token_t));
    t->line_number = yylineno;
    t->idcounter   = idcounter++;
    t->lexeme      = strdup(yytext);
    t->type        = strdup("OPERATOR");
    t->type2       = strdup("LESSOP");
    t->var         = strdup("<-enumerated"); 

    add_token(t);
    
    return LESSOP;
       
    }}



"::" {if (!inside_comment) {
    alpha_token_t* t = malloc(sizeof(alpha_token_t));
    t->line_number = yylineno;
    t->idcounter   = idcounter++;
    t->lexeme      = strdup(yytext);
    t->type        = strdup("PUNCTUATION");
    t->type2       = strdup("COLON2");
    t->var         = strdup("<-enumerated"); 

    add_token(t);
    
    return COLON2;
       
    }}
".." {if(!inside_comment) {
    alpha_token_t* t = malloc(sizeof(alpha_token_t));
    t->line_number = yylineno;
    t->idcounter   = idcounter++;
    t->lexeme      = strdup(yytext);
    t->type        = strdup("PUNCTUATION");
    t->type2       = strdup("DOT2");
    t->var         = strdup("<-enumerated"); 

    add_token(t);
    
    return DOT2;
       
    }}
"{" {if (!inside_comment) {
    alpha_token_t* t = malloc(sizeof(alpha_token_t));
    t->line_number = yylineno;
    t->idcounter   = idcounter++;
    t->lexeme      = strdup(yytext);
    t->type        = strdup("PUNCTUATION");
    t->type2       = strdup("LEFT_BRACE");
    t->var         = strdup("<-enumerated"); 

    add_token(t);
    
    return CURLYOPEN;
       
    }}
"}" {if (!inside_comment) {
    alpha_token_t* t = malloc(sizeof(alpha_token_t));
    t->line_number = yylineno;
    t->idcounter   = idcounter++;
    t->lexeme      = strdup(yytext);
    t->type        = strdup("PUNCTUATION");
    t->type2       = strdup("RIGHT_BRACE");
    t->var         = strdup("<-enumerated");
    add_token(t);
    return CURLYCLOSE;
       
    }}
"[" {if (!inside_comment) {
    alpha_token_t* t = malloc(sizeof(alpha_token_t));
    t->line_number = yylineno;
    t->idcounter   = idcounter++;
    t->lexeme      = strdup(yytext);
    t->type        = strdup("PUNCTUATION");
    t->type2       = strdup("LEFT_BRACKET");
    t->var         = strdup("<-enumerated"); 

    add_token(t);
    
    return BRACKETOPEN;
       
    }}
"]" {if (!inside_comment) {
    alpha_token_t* t = malloc(sizeof(alpha_token_t));
    t->line_number = yylineno;
    t->idcounter   = idcounter++;
    t->lexeme      = strdup(yytext);
    t->type        = strdup("PUNCTUATION");
    t->type2       = strdup("RIGHT_BRACKET");
    t->var         = strdup("<-enumerated"); 

    add_token(t);
    
    return BRACKETCLOSE;
       
    }}
"(" {if (!inside_comment) {
    alpha_token_t* t = malloc(sizeof(alpha_token_t));
    t->line_number = yylineno;
    t->idcounter   = idcounter++;
    t->lexeme      = strdup(yytext);
    t->type        = strdup("PUNCTUATION");
    t->type2       = strdup("LEFT_PAR");
    t->var         = strdup("<-enumerated"); 

    add_token(t);
    
    return PAROPEN;
       
    }}
")" {if (!inside_comment) {
    alpha_token_t* t = malloc(sizeof(alpha_token_t));
    t->line_number = yylineno;
    t->idcounter   = idcounter++;
    t->lexeme      = strdup(yytext);
    t->type        = strdup("PUNCTUATION");
    t->type2       = strdup("RIGHT_PAR");
    t->var         = strdup("<-enumerated"); 

    add_token(t);
    
    return PARCLOSE;
       
    }}
";" {if (!inside_comment) {
    alpha_token_t* t = malloc(sizeof(alpha_token_t));
    t->line_number = yylineno;
    t->idcounter   = idcounter++;
    t->lexeme      = strdup(yytext);
    t->type        = strdup("PUNCTUATION");
    t->type2       = strdup("SEMICOLON");
    t->var         = strdup("<-enumerated"); 

    add_token(t);
    
    return SEMICOLON;
       
    }}
"," {if (!inside_comment) {
    alpha_token_t* t = malloc(sizeof(alpha_token_t));
    t->line_number = yylineno;
    t->idcounter   = idcounter++;
    t->lexeme      = strdup(yytext);
    t->type        = strdup("PUNCTUATION");
    t->type2       = strdup("COMMA");
    t->var         = strdup("<-enumerated"); 

    add_token(t);
    
    return COMMA;
       
    }}
":" {if (!inside_comment) {
    alpha_token_t* t = malloc(sizeof(alpha_token_t));
    t->line_number = yylineno;
    t->idcounter   = idcounter++;
    t->lexeme      = strdup(yytext);
    t->type        = strdup("PUNCTUATION");
    t->type2       = strdup("COLON");
    t->var         = strdup("<-enumerated"); 

    add_token(t);
    
    return COLON;
       
    }}
"." {if (!inside_comment) {
    alpha_token_t* t = malloc(sizeof(alpha_token_t));
    t->line_number = yylineno;
    t->idcounter   = idcounter++;
    t->lexeme      = strdup(yytext);
    t->type        = strdup("PUNCTUATION");
    t->type2       = strdup("DOT");
    t->var         = strdup("<-enumerated"); 

    add_token(t);
    
    return DOT;
       
    }}



{ID} {if (!inside_comment) {
    alpha_token_t* t = malloc(sizeof(alpha_token_t));
    t->line_number = yylineno;
    t->idcounter   = idcounter++;
    t->lexeme      = strdup(yytext);
    t->type        = strdup("ID");
    t->type2       = strdup("IDENTIFIER");
    t->var         = strdup("<-char*"); 

    add_token(t);
    yylval.stringValue = strdup(yytext);
    return ID;
       
    }}



{INT}            { if (!inside_comment) {
    
                    alpha_token_t* t = malloc(sizeof(alpha_token_t));
                    t->line_number = yylineno;
                    t->idcounter   = idcounter++;
                    t->lexeme      = strdup(yytext);
                    t->type        = strdup("INT");
                    t->type2       = strdup(yytext);
                    t->var         = strdup("<-integer"); 

                    add_token(t);
                    yylval.intValue = atoi(yytext);
                    return INT;
                       
                    }
                }

{REAL}  {if (!inside_comment) {
                    alpha_token_t* t = malloc(sizeof(alpha_token_t));
                    t->line_number = yylineno;
                    t->idcounter   = idcounter++;
                    t->lexeme      = strdup(yytext);
                    t->type        = strdup("REAL");
                    t->type2       = strdup(yytext);
                    t->var         = strdup("<-real"); 

                    add_token(t);
                    yylval.doubleValue = atof(yytext);
                    return REAL;
                       
                    }
                }


"//".*           { if (!inside_comment) {
                    alpha_token_t* t = malloc(sizeof(alpha_token_t)); 

                    t->line_number = yylineno;
                    t->idcounter   = idcounter++;
                    t->lexeme      = strdup("");
                    t->type        = strdup("COMMENT");
                    t->type2       = strdup("LINE_COMMENT");
                    t->var         = strdup("<-enumerated");

                    add_token(t);

                   // return 1;
                    
                    }
                }
"/*"             { 
                    if (!inside_comment) {
                        inside_comment = 1;
                        push_comment(yylineno);
                    } else {
                        push_comment(yylineno);
                    }
                 }
"*/"             { 
                    if (inside_comment) {
                        pop_comment(yylineno /* ylval*/);
                       // return 1;
                    }
                 }

{NEWLINE}        {
                   if (strcounter % 2 != 0) {
                       fprintf(stderr, "Warning: Unclosed string starting at line %d\n", yylineno);
                   }
                   strcounter = 0;
                   newline_count++;
                 }

{STRING}         {
                    if (!inside_comment) {
                        int len = strlen(yytext);
                        char *raw_string = malloc(len - 1);
                        if(!raw_string) {
                            fprintf(stderr, "Memory allocation failed\n");
                            exit(1);
                        }
                        strncpy(raw_string, yytext + 1, len - 2);
                        raw_string[len - 2] = '\0';
                        // Count newlines within the string
                        char* newline_ptr = yytext;
                        // while ((newline_ptr = strchr(newline_ptr, '\n')) != NULL) {
                        //     newline_count++;
                        //     newline_ptr++;
                        // }

                        // Duplicate the string to work on it
                        char* escaped_string = malloc(strlen(raw_string) + 1);
                        if(!escaped_string) {
                            fprintf(stderr, "Memory allocation failed\n");
                            exit(1);
                        }
                        char* p = escaped_string;
                        char* q = raw_string;
                        
                        
                        while (*q != '\0') {
                            // Checking for escape characters
                            if (*q == '\\') {
                                switch (*(q + 1)) {
                                    // Replace with newline or TAB etc
                                    case 'n': *p++ = '\n'; break;
                                    case 't': *p++ = '\t'; break;
                                    case '\\': *p++ = '\\'; break;
                                    case '"':  *p++ = '"';  break;
                                    
                                
                                    
                                    // Non-escape characters
                                    default:  fprintf(stderr, "Warning: invalid escape at line %d\n", yylineno);
                                    *p++ = '\\';
                                    *p++ = *(q + 1); 
                                    break;
                                }
                                // Move after the escape character
                                q += 2;
                            } else {
                                // Just copy the normal character
                                *p++ = *q++;
                            }
                        }
                        // Null-terminate the escaped string
                        *p = '\0';

                        // Add the string token
                       alpha_token_t* t = malloc(sizeof(alpha_token_t));

                        t->line_number = yylineno;
                        t->idcounter   = idcounter++;
                        t->lexeme      = strdup(escaped_string);
                        t->type        = strdup("STRING");
                        t->type2       = strdup(escaped_string);
                        t->var         = strdup("<-char*");

                        add_token(t);
                        
                        yylval.stringValue = strdup(escaped_string);

                        free(raw_string);
                        free(escaped_string);
                        return STRING;
                            
                        }
                     }


\"               { 
                    if (!inside_comment) {
                        if (strcounter % 2 == 0) {
                            // Even number of quotes means it's the start of a new string
                            strcounter++;
                        } else {
                            // Odd number of quotes means it's the end of the string
                            strcounter--;
                        }
                    }
                 }


[ \t\r]+  { /* ignore */ }


.                { if (inside_comment == 0) fprintf(stderr, "Warning: Unrecognized character '%s' at line %d\n", yytext, yylineno); }

%%

int yywrap() {
    check_unclosed_comments();
    return 1;
}

/* int main(int argc, char *argv[]) {
    if (argc != 2) {
        printf("Usage: %s <input_file>\n", argv[0]);
        return 1;
    }

    FILE *input_file = fopen(argv[1], "r");
    if (!input_file) {
        perror("Error opening input file");
        return 1;
    }

    yyin = input_file;
    alpha_token_t* token = (alpha_token_t*) malloc(sizeof(alpha_token_t));
    while (alpha_yylex(token)!=0) {
        token = (alpha_token_t*) malloc(sizeof(alpha_token_t));
    }
    free(token);
    printTokenList(head);
    fclose(input_file);

    return 0;
} */

void add_token(alpha_token_t* new_token) {
   new_token->next = NULL;
   if (head == NULL) {
      head = new_token;
      last = new_token;
   } else {
      last->next = new_token;
      last = new_token;
   }
}


void printTokenList( alpha_token_t* head) {
    alpha_token_t* token = head;
    while (token != NULL) {
        if(strcmp(token->type, "COMMENT") == 0)
            fprintf(stderr, "%d: #%d  \"%s\" %s %s %s \n", token->line_number, token->idcounter, token->lexeme, token->type, token->type2, token->var);
        else if(strcmp(token->type, "STRING") == 0)
            fprintf(stderr, "%d: #%d  %s %s %s %s \n", token->line_number, token->idcounter, token->lexeme, token->type, token->type2, token->var);
        else 
            fprintf(stderr, "%d: #%d \"%s\" %s %s %s \n", token->line_number, token->idcounter, token->lexeme, token->type, token->type2, token->var);
        
        token = token->next;
    }
}

