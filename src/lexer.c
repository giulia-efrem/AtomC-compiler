#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdarg.h>


enum {
    ID,
    // keywords
    BREAK, CHAR, DOUBLE, ELSE, FOR, IF, INT, RETURN, STRUCT, VOID, WHILE,
    // constants
    CT_INT, CT_REAL, CT_CHAR, CT_STRING,
    // delimiters
    COMMA, SEMICOLON, LPAR, RPAR, LBRACKET, RBRACKET, LACC, RACC,
    // operators
    ADD, SUB, MUL, DIV, DOT, AND, OR, NOT, NOTEQ, ASSIGN, EQUAL,
    LESS, LESSEQ, GREATER, GREATEREQ,
    // end
    END
};

// Token name strings (for showTokens)
const char *tkCodeName[] = {
    "ID",
    "BREAK","CHAR","DOUBLE","ELSE","FOR","IF","INT","RETURN","STRUCT","VOID","WHILE",
    "CT_INT","CT_REAL","CT_CHAR","CT_STRING",
    "COMMA","SEMICOLON","LPAR","RPAR","LBRACKET","RBRACKET","LACC","RACC",
    "ADD","SUB","MUL","DIV","DOT","AND","OR","NOT","NOTEQ","ASSIGN","EQUAL",
    "LESS","LESSEQ","GREATER","GREATEREQ",
    "END"
};


typedef struct _Token {
    int code;           // code (name)
    union {
        char *text;     // used for ID, CT_STRING (dynamically allocated)
        long int i;     // used for CT_INT, CT_CHAR
        double r;       // used for CT_REAL
    };
    int line;           // the input file line
    struct _Token *next;// link to the next token
} Token;


Token *tokens = NULL;
Token *lastToken = NULL;
int line = 1;
char *pCrtCh;
char *inBuf;


#define SAFEALLOC(var, Type) if((var=(Type*)malloc(sizeof(Type)))==NULL) err("not enough memory");

void err(const char *fmt, ...) {
    va_list va;
    va_start(va, fmt);
    fprintf(stderr, "error: ");
    vfprintf(stderr, fmt, va);
    fputc('\n', stderr);
    va_end(va);
    exit(-1);
}

void tkerr(const Token *tk, const char *fmt, ...) {
    va_list va;
    va_start(va, fmt);
    fprintf(stderr, "error in line %d: ", tk->line);
    vfprintf(stderr, fmt, va);
    fputc('\n', stderr);
    va_end(va);
    exit(-1);
}

Token *addTk(int code) {
    Token *tk;
    SAFEALLOC(tk, Token)
    tk->code = code;
    tk->line = line;
    tk->next = NULL;
    if (lastToken) {
        lastToken->next = tk;
    } else {
        tokens = tk;
    }
    lastToken = tk;
    return tk;
}

char *createString(const char *pStartCh, const char *pEndCh) {
    int n = pEndCh - pStartCh;
    char *s = (char *)malloc(n + 1);
    if (!s) err("not enough memory");
    memcpy(s, pStartCh, n);
    s[n] = '\0';
    return s;
}

char getEscapeChar(char ch) {
    switch (ch) {
        case 'a':  return '\a';
        case 'b':  return '\b';
        case 'f':  return '\f';
        case 'n':  return '\n';
        case 'r':  return '\r';
        case 't':  return '\t';
        case 'v':  return '\v';
        case '\\': return '\\';
        case '\'': return '\'';
        case '\"': return '\"';
        case '0':  return '\0';
        case '?':  return '\?';
        default:   return ch;
    }
}


int getNextToken() {
    int state = 0;
    char ch;
    const char *pStartCh;
    Token *tk;
    char cVal;                      // for CT_CHAR value
    static char strBuf[10000];      // buffer for CT_STRING content
    int strLen = 0;

    while (1) {
        ch = *pCrtCh;
        switch (state) {

        // STATE 0: START
        case 0:
            if (isalpha(ch) || ch == '_') {             // 0 -> 1 (a-zA-Z_)
                pStartCh = pCrtCh;
                pCrtCh++;
                state = 1;
            } else if (ch >= '1' && ch <= '9') {        // 0 -> 3 (1-9)
                pStartCh = pCrtCh;
                pCrtCh++;
                state = 3;
            } else if (ch == '0') {                     // 0 -> 5 (0)
                pStartCh = pCrtCh;
                pCrtCh++;
                state = 5;
            } else if (ch == '\'') {                    // 0 -> 15 (')
                pCrtCh++;
                state = 15;
            } else if (ch == '"') {                     // 0 -> 18 (")
                pCrtCh++;
                strLen = 0;
                state = 18;
            } else if (ch == '+') {                     // 0 -> 20 (+)
                pCrtCh++;
                state = 20;
            } else if (ch == '-') {                     // 0 -> 21 (-)
                pCrtCh++;
                state = 21;
            } else if (ch == '*') {                     // 0 -> 22 (*)
                pCrtCh++;
                state = 22;
            } else if (ch == '/') {                     // 0 -> 23 (/) with comment check
                pCrtCh++;
                if (*pCrtCh == '/') {
                    // skip until end of line
                    while (*pCrtCh != '\n' && *pCrtCh != '\0') pCrtCh++;
                    
                } else {
                    state = 23;
                }
            } else if (ch == '.') {                     // 0 -> 24 (.)
                pCrtCh++;
                state = 24;
            } else if (ch == '&') {                     // 0 -> 25 (&)
                pCrtCh++;
                state = 25;
            } else if (ch == '|') {                     // 0 -> 27 (|)
                pCrtCh++;
                state = 27;
            } else if (ch == '!') {                     // 0 -> 29 (!)
                pCrtCh++;
                state = 29;
            } else if (ch == '=') {                     // 0 -> 32 (=)
                pCrtCh++;
                state = 32;
            } else if (ch == '<') {                     // 0 -> 35 (<)
                pCrtCh++;
                state = 35;
            } else if (ch == '>') {                     // 0 -> 38 (>)
                pCrtCh++;
                state = 38;
            }
            // single-character delimiters
            else if (ch == ',')  { pCrtCh++; addTk(COMMA);     return COMMA;     }
            else if (ch == ';')  { pCrtCh++; addTk(SEMICOLON); return SEMICOLON; }
            else if (ch == '(')  { pCrtCh++; addTk(LPAR);      return LPAR;      }
            else if (ch == ')')  { pCrtCh++; addTk(RPAR);      return RPAR;      }
            else if (ch == '[')  { pCrtCh++; addTk(LBRACKET);  return LBRACKET;  }
            else if (ch == ']')  { pCrtCh++; addTk(RBRACKET);  return RBRACKET;  }
            else if (ch == '{')  { pCrtCh++; addTk(LACC);      return LACC;      }
            else if (ch == '}')  { pCrtCh++; addTk(RACC);      return RACC;      }
            // whitespace
            else if (ch == ' ' || ch == '\r' || ch == '\t') {
                pCrtCh++;   // consume and stay in state 0
            } else if (ch == '\n') {
                line++;
                pCrtCh++;
            }
            // end of file
            else if (ch == 0) {
                addTk(END);
                return END;
            } else {
                tkerr(addTk(END), "invalid character: %c (ASCII %d)", ch, ch);
            }
            break;

        // STATES 1-2: IDENTIFIER / KEYWORDS 
        case 1:     // 1 -> 1 (a-zA-Z0-9_),  1 -> 2 (else)
            if (isalnum(ch) || ch == '_') {
                pCrtCh++;
            } else {
                state = 2;
            }
            break;

        case 2: {   // final state
            int nCh = pCrtCh - pStartCh;
            if      (nCh==5 && !memcmp(pStartCh,"break",5))  tk = addTk(BREAK);
            else if (nCh==4 && !memcmp(pStartCh,"char",4))   tk = addTk(CHAR);
            else if (nCh==6 && !memcmp(pStartCh,"double",6)) tk = addTk(DOUBLE);
            else if (nCh==4 && !memcmp(pStartCh,"else",4))   tk = addTk(ELSE);
            else if (nCh==3 && !memcmp(pStartCh,"for",3))    tk = addTk(FOR);
            else if (nCh==2 && !memcmp(pStartCh,"if",2))     tk = addTk(IF);
            else if (nCh==3 && !memcmp(pStartCh,"int",3))    tk = addTk(INT);
            else if (nCh==6 && !memcmp(pStartCh,"return",6)) tk = addTk(RETURN);
            else if (nCh==6 && !memcmp(pStartCh,"struct",6)) tk = addTk(STRUCT);
            else if (nCh==4 && !memcmp(pStartCh,"void",4))   tk = addTk(VOID);
            else if (nCh==5 && !memcmp(pStartCh,"while",5))  tk = addTk(WHILE);
            else {
                tk = addTk(ID);
                tk->text = createString(pStartCh, pCrtCh);
            }
            return tk->code;
        }

        //  STATES 3-7: CT_INT (decimal, octal, hex)
        case 3:     // decimal: 3 -> 3 (0-9), 3 -> 9 (.), 3 -> 11 (eE), 3 -> 4 (else)
            if (ch >= '0' && ch <= '9') {
                pCrtCh++;
            } else if (ch == '.') {
                pCrtCh++;
                state = 9;
            } else if (ch == 'e' || ch == 'E') {
                pCrtCh++;
                state = 11;
            } else {
                state = 4;
            }
            break;

        case 4: {   // final state: CT_INT
            tk = addTk(CT_INT);
            if (pStartCh[0] == '0') {
                if (pCrtCh - pStartCh > 1 && (pStartCh[1] == 'x' || pStartCh[1] == 'X'))
                    tk->i = strtol(pStartCh, NULL, 16);
                else
                    tk->i = strtol(pStartCh, NULL, 8);
            } else {
                tk->i = strtol(pStartCh, NULL, 10);
            }
            return CT_INT;
        }

        case 5:  // after '0': 5->5 (0-7), 5->6 (x), 5->9 (.), 5->11 (eE), 5->4 (else), ERR on 8-9
            if (ch >= '0' && ch <= '7') {
                pCrtCh++;
            } else if (ch == 'x' || ch == 'X') {
                pCrtCh++;
                state = 6;
            } else if (ch == '.') {
                pCrtCh++;
                state = 9;
            } else if (ch == 'e' || ch == 'E') {
                pCrtCh++;
                state = 11;
            } else if (ch == '8' || ch == '9') {
                tkerr(addTk(END), "invalid octal digit: %c", ch);
            } else {
                state = 4;
            }
            break;

        case 6:  // after 0x: 6 -> 7 (0-9a-fA-F), ERR otherwise
            if (isxdigit(ch)) {
                pCrtCh++;
                state = 7;
            } else {
                tkerr(addTk(END), "invalid hex number");
            }
            break;

        case 7: // hex digits: 7 -> 7 (0-9a-fA-F), 7 -> 4 (else)
            if (isxdigit(ch)) {
                pCrtCh++;
            } else {
                state = 4;
            }
            break;

        // STATES 9-14: CT_REAL
        case 9:     // after '.': 9 -> 10 (0-9), ERR otherwise
            if (ch >= '0' && ch <= '9') {
                pCrtCh++;
                state = 10;
            } else {
                tkerr(addTk(END), "expected digit after decimal point");
            }
            break;

        case 10:    // fractional digits: 10->10 (0-9), 10->11 (eE), 10->14 (else)
            if (ch >= '0' && ch <= '9') {
                pCrtCh++;
            } else if (ch == 'e' || ch == 'E') {
                pCrtCh++;
                state = 11;
            } else {
                state = 14;
            }
            break;

        case 11:    // after 'e'/'E': 11->13 (0-9), 11->12 (+-), ERR otherwise
            if (ch >= '0' && ch <= '9') {
                pCrtCh++;
                state = 13;
            } else if (ch == '+' || ch == '-') {
                pCrtCh++;
                state = 12;
            } else {
                tkerr(addTk(END), "expected digit or sign after exponent");
            }
            break;

        case 12:    // after exponent sign: 12->13 (0-9), ERR otherwise
            if (ch >= '0' && ch <= '9') {
                pCrtCh++;
                state = 13;
            } else {
                tkerr(addTk(END), "expected digit after exponent sign");
            }
            break;

        case 13:    // exponent digits: 13->13 (0-9), 13->14 (else)
            if (ch >= '0' && ch <= '9') {
                pCrtCh++;
            } else {
                state = 14;
            }
            break;

        case 14: {  // final state: CT_REAL
            tk = addTk(CT_REAL);
            tk->r = strtod(pStartCh, NULL);
            return CT_REAL;
        }

        // STATES 15-17: CT_CHAR 
        case 15:    // after opening ': 15->16 (^')
            if (ch == '\\') {           // escape sequence
                pCrtCh++;
                ch = *pCrtCh;
                if (ch == 0) tkerr(addTk(END), "unexpected end in char literal");
                cVal = getEscapeChar(ch);
                pCrtCh++;
                state = 16;
            } else if (ch != '\'' && ch != '\n' && ch != 0) {
                cVal = ch;
                pCrtCh++;
                state = 16;
            } else {
                tkerr(addTk(END), "invalid char constant");
            }
            break;

        case 16:    // character read, expect closing ': 16->17 (')
            if (ch == '\'') {
                pCrtCh++;
                state = 17;
            } else {
                tkerr(addTk(END), "missing closing single quote");
            }
            break;

        case 17: {  // final state: CT_CHAR
            tk = addTk(CT_CHAR);
            tk->i = cVal;
            return CT_CHAR;
        }

        // STATES 18-19: CT_STRING 
        case 18:    // inside string: 18->18 (^"), 18->19 (")
            if (ch == '\\') {           // escape sequence
                pCrtCh++;
                ch = *pCrtCh;
                if (ch == 0) tkerr(addTk(END), "unexpected end in string");
                if (ch == '\n') line++;
                strBuf[strLen++] = getEscapeChar(ch);
                pCrtCh++;
            } else if (ch == '"') {
                pCrtCh++;
                state = 19;
            } else if (ch == '\n' || ch == 0) {
                tkerr(addTk(END), "unterminated string literal");
            } else {
                strBuf[strLen++] = ch;
                pCrtCh++;
            }
            break;

        case 19: {  // final state: CT_STRING
            strBuf[strLen] = '\0';
            tk = addTk(CT_STRING);
            tk->text = (char *)malloc(strLen + 1);
            if (!tk->text) err("not enough memory");
            memcpy(tk->text, strBuf, strLen + 1);
            return CT_STRING;
        }

        //  STATES 20-24: single-char operators 
        case 20: addTk(ADD); return ADD;    // +
        case 21: addTk(SUB); return SUB;    // -
        case 22: addTk(MUL); return MUL;    // *
        case 23: addTk(DIV); return DIV;    // /
        case 24: addTk(DOT); return DOT;    // .

        // STATES 25-26: AND (&&)
        case 25:    // after '&': 25->26 (&)
            if (ch == '&') {
                pCrtCh++;
                state = 26;
            } else {
                tkerr(addTk(END), "expected '&' after '&'");
            }
            break;
        case 26: addTk(AND); return AND;

        // STATES 27-28: OR (||)
        case 27:    // after '|': 27->28 (|)
            if (ch == '|') {
                pCrtCh++;
                state = 28;
            } else {
                tkerr(addTk(END), "expected '|' after '|'");
            }
            break;
        case 28: addTk(OR); return OR;

        //  STATES 29-31: NOT (!) / NOTEQ (!=) 
        case 29:    // after '!': 29->31 (=), 29->30 (else)
            if (ch == '=') {
                pCrtCh++;
                state = 31;
            } else {
                state = 30;
            }
            break;
        case 30: addTk(NOT);   return NOT;
        case 31: addTk(NOTEQ); return NOTEQ;

        // -------- STATES 32-34: ASSIGN (=) / EQUAL (==) --------
        case 32:    // after '=': 32->34 (=), 32->33 (else)
            if (ch == '=') {
                pCrtCh++;
                state = 34;
            } else {
                state = 33;
            }
            break;
        case 33: addTk(ASSIGN); return ASSIGN;
        case 34: addTk(EQUAL);  return EQUAL;

        // -------- STATES 35-37: LESS (<) / LESSEQ (<=) --------
        case 35:    // after '<': 35->37 (=), 35->36 (else)
            if (ch == '=') {
                pCrtCh++;
                state = 37;
            } else {
                state = 36;
            }
            break;
        case 36: addTk(LESS);   return LESS;
        case 37: addTk(LESSEQ); return LESSEQ;

        // STATES 38-40: GREATER (>) / GREATEREQ (>=)
        case 38:    // after '>': 38->40 (=), 38->39 (else)
            if (ch == '=') {
                pCrtCh++;
                state = 40;
            } else {
                state = 39;
            }
            break;
        case 39: addTk(GREATER);   return GREATER;
        case 40: addTk(GREATEREQ); return GREATEREQ;

        default:
            tkerr(addTk(END), "undefined state: %d", state);
        }
    }
}


void tokenize() {
    while (getNextToken() != END) {}
}


void showTokens() {
    Token *tk = tokens;
    while (tk) {
        printf("%d\t%s", tk->line, tkCodeName[tk->code]);
        if (tk->code == ID)
            printf(":%s", tk->text);
        else if (tk->code == CT_INT)
            printf(":%ld", tk->i);
        else if (tk->code == CT_REAL)
            printf(":%g", tk->r);
        else if (tk->code == CT_CHAR)
            printf(":%ld", tk->i);
        else if (tk->code == CT_STRING)
            printf(":%s", tk->text);
        printf("\n");
        tk = tk->next;
    }
}


void done() {
    Token *tk = tokens;
    while (tk) {
        Token *next = tk->next;
        if (tk->code == ID || tk->code == CT_STRING)
            free(tk->text);
        free(tk);
        tk = next;
    }
    tokens = NULL;
    lastToken = NULL;
    free(inBuf);
    inBuf = NULL;
}


int main(int argc, char *argv[]) {
    if (argc < 2) {
        printf("Usage: %s <input_file>\n", argv[0]);
        return -1;
    }

    // Read input file into memory
    FILE *f = fopen(argv[1], "rb");
    if (!f) err("cannot open file: %s", argv[1]);
    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    fseek(f, 0, SEEK_SET);
    inBuf = (char *)malloc(size + 1);
    if (!inBuf) err("not enough memory for input file");
    fread(inBuf, 1, size, f);
    inBuf[size] = '\0';     // append string terminator
    fclose(f);

    pCrtCh = inBuf;         // set pointer to beginning

    tokenize();              // run lexical analysis
    showTokens();            // display results
    done();                  // free memory

    return 0;
}