/* A Bison parser, made by GNU Bison 3.8.2.  */

/* Bison implementation for Yacc-like parsers in C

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

/* C LALR(1) parser skeleton written by Richard Stallman, by
   simplifying the original so-called "semantic" parser.  */

/* DO NOT RELY ON FEATURES THAT ARE NOT DOCUMENTED in the manual,
   especially those whose name start with YY_ or yy_.  They are
   private implementation details that can be changed or removed.  */

/* All symbols defined below should begin with yy or YY, to avoid
   infringing on user name space.  This should be done even for local
   variables, as they might otherwise be expanded by user macros.
   There are some unavoidable exceptions within include files to
   define necessary library symbols; they are noted "INFRINGES ON
   USER NAME SPACE" below.  */

/* Identify Bison output, and Bison version.  */
#define YYBISON 30802

/* Bison version string.  */
#define YYBISON_VERSION "3.8.2"

/* Skeleton name.  */
#define YYSKELETON_NAME "yacc.c"

/* Pure parsers.  */
#define YYPURE 0

/* Push parsers.  */
#define YYPUSH 0

/* Pull parsers.  */
#define YYPULL 1




/* First part of user prologue.  */
#line 6 "Ewnet_parser.y"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern int yylex(void);
extern int yylineno;
extern char *yytext;
extern FILE *yyin;
extern int ewnet_lex_errors;

static int ewnet_syntax_errors = 0;
static int ewnet_runtime_errors = 0;

void yyerror(const char *msg);

/* ---- Value & Type System ---- */

typedef enum {
    TYPE_WHOLE = 1,
    TYPE_DECI,
    TYPE_TEXT,
    TYPE_TRUTH
} EwnetType;

typedef struct {
    EwnetType type;
    long long ival;
    double    dval;
    char     *sval;
    int       bval;
} Value;

static char *ew_strdup(const char *s) {
    size_t len = strlen(s);
    char *copy = (char *)malloc(len + 1);
    if (!copy) {
        fprintf(stderr, "Fatal Error: out of memory\n");
        exit(1);
    }
    memcpy(copy, s, len + 1);
    return copy;
}

static const char *type_name(EwnetType t) {
    switch (t) {
        case TYPE_WHOLE: return "whole";
        case TYPE_DECI:  return "deci";
        case TYPE_TEXT:  return "text";
        case TYPE_TRUTH: return "truth";
        default:         return "unknown";
    }
}

static Value val_whole(long long v) {
    Value r = { TYPE_WHOLE, v, 0.0, NULL, 0 };
    return r;
}

static Value val_deci(double v) {
    Value r = { TYPE_DECI, 0, v, NULL, 0 };
    return r;
}

static Value val_text_own(char *s) {
    Value r = { TYPE_TEXT, 0, 0.0, s ? s : ew_strdup(""), 0 };
    return r;
}

static Value val_truth(int b) {
    Value r = { TYPE_TRUTH, 0, 0.0, NULL, b ? 1 : 0 };
    return r;
}

static Value val_default(EwnetType t) {
    switch (t) {
        case TYPE_WHOLE: return val_whole(0);
        case TYPE_DECI:  return val_deci(0.0);
        case TYPE_TEXT:  return val_text_own(ew_strdup(""));
        case TYPE_TRUTH: return val_truth(0);
        default:         return val_whole(0);
    }
}

static Value val_clone(const Value *v) {
    if (v->type == TYPE_TEXT) {
        return val_text_own(ew_strdup(v->sval ? v->sval : ""));
    }
    return *v;
}

static void val_free(Value *v) {
    if (v && v->type == TYPE_TEXT && v->sval) {
        free(v->sval);
        v->sval = NULL;
    }
}

/* ---- Scoped Symbol Table ---- */

typedef struct Symbol {
    char       *name;
    EwnetType   type;
    int         is_array;
    long long   array_len;
    Value       scalar;
    Value      *elements;
    struct Symbol *next;
} Symbol;

typedef struct Scope {
    Symbol       *symbols;
    struct Scope *parent;
} Scope;

static Scope *scope_push(Scope *parent) {
    Scope *s = (Scope *)calloc(1, sizeof(Scope));
    if (!s) {
        fprintf(stderr, "Fatal Error: out of memory\n");
        exit(1);
    }
    s->parent = parent;
    return s;
}

static void scope_pop(Scope *s) {
    if (!s) return;
    Symbol *sym = s->symbols;
    while (sym) {
        Symbol *next = sym->next;
        free(sym->name);
        if (sym->is_array && sym->elements) {
            for (long long i = 0; i < sym->array_len; i++) {
                val_free(&sym->elements[i]);
            }
            free(sym->elements);
        } else {
            val_free(&sym->scalar);
        }
        free(sym);
        sym = next;
    }
    free(s);
}

static Symbol *sym_lookup_current(Scope *s, const char *name) {
    for (Symbol *sym = s->symbols; sym; sym = sym->next) {
        if (strcmp(sym->name, name) == 0) return sym;
    }
    return NULL;
}

static Symbol *sym_lookup(Scope *s, const char *name) {
    for (Scope *cur = s; cur; cur = cur->parent) {
        Symbol *found = sym_lookup_current(cur, name);
        if (found) return found;
    }
    return NULL;
}

static void report_sem_error(int line, const char *msg, const char *detail) {
    ewnet_runtime_errors++;
    if (detail) {
        fprintf(stderr, "Semantic/Runtime Error (line %d): %s '%s'\n", line, msg, detail);
    } else {
        fprintf(stderr, "Semantic/Runtime Error (line %d): %s\n", line, msg);
    }
}

static Symbol *sym_define(Scope *s, const char *name, EwnetType type,
                          int is_array, long long array_len, int line) {
    if (sym_lookup_current(s, name)) {
        report_sem_error(line, "redeclaration of identifier", name);
        return NULL;
    }
    if (is_array && array_len <= 0) {
        report_sem_error(line, "array size must be a positive integer for", name);
        return NULL;
    }
    Symbol *sym = (Symbol *)calloc(1, sizeof(Symbol));
    if (!sym) {
        fprintf(stderr, "Fatal Error: out of memory\n");
        exit(1);
    }
    sym->name = ew_strdup(name);
    sym->type = type;
    sym->is_array = is_array;
    sym->array_len = array_len;
    if (is_array) {
        sym->elements = (Value *)malloc(sizeof(Value) * (size_t)array_len);
        if (!sym->elements) {
            fprintf(stderr, "Fatal Error: out of memory\n");
            exit(1);
        }
        for (long long i = 0; i < array_len; i++) {
            sym->elements[i] = val_default(type);
        }
    } else {
        sym->scalar = val_default(type);
    }
    sym->next = s->symbols;
    s->symbols = sym;
    return sym;
}

/* ---- Abstract Syntax Tree (AST) ---- */

typedef enum {
    NODE_PROGRAM,
    NODE_BLOCK,
    NODE_DECL,
    NODE_DECL_ARRAY,
    NODE_ASSIGN,
    NODE_IF,
    NODE_WHILE,
    NODE_HEAR,
    NODE_SPEAK,
    NODE_LVALUE,
    NODE_INT,
    NODE_DECI,
    NODE_TEXT,
    NODE_TRUTH,
    NODE_UNARY,
    NODE_BINARY
} NodeKind;

typedef enum {
    OP_NONE = 0,
    OP_NEG,
    OP_NOT,
    OP_PLUS,
    OP_MINUS,
    OP_STAR,
    OP_SLASH,
    OP_MOD,
    OP_EQ,
    OP_NEQ,
    OP_LT,
    OP_GT,
    OP_LE,
    OP_GE,
    OP_AND,
    OP_OR
} OpKind;

typedef struct AstList {
    struct AstNode *head;
    struct AstNode *tail;
} AstList;

typedef struct AstNode {
    NodeKind  kind;
    int       line;
    OpKind    op;
    EwnetType dtype;
    char     *name;
    long long ival;
    double    dval;
    int       bval;
    struct AstNode *a;
    struct AstNode *b;
    struct AstNode *c;
    struct AstList *items;
    struct AstNode *next;
} AstNode;

static AstNode *root_program = NULL;

static AstNode *ast_new(NodeKind kind, int line) {
    AstNode *n = (AstNode *)calloc(1, sizeof(AstNode));
    if (!n) {
        fprintf(stderr, "Fatal Error: out of memory\n");
        exit(1);
    }
    n->kind = kind;
    n->line = line;
    return n;
}

static AstList *ast_list_new(void) {
    AstList *l = (AstList *)calloc(1, sizeof(AstList));
    if (!l) {
        fprintf(stderr, "Fatal Error: out of memory\n");
        exit(1);
    }
    return l;
}

static AstList *ast_list_append(AstList *l, AstNode *item) {
    if (!l) l = ast_list_new();
    if (!item) return l;
    item->next = NULL;
    if (!l->head) {
        l->head = l->tail = item;
    } else {
        l->tail->next = item;
        l->tail = item;
    }
    return l;
}

static void ast_free(AstNode *n);

static void ast_list_free(AstList *l) {
    if (!l) return;
    AstNode *cur = l->head;
    while (cur) {
        AstNode *next = cur->next;
        ast_free(cur);
        cur = next;
    }
    free(l);
}

static void ast_free(AstNode *n) {
    if (!n) return;
    free(n->name);
    ast_free(n->a);
    ast_free(n->b);
    ast_free(n->c);
    ast_list_free(n->items);
    free(n);
}

/* ---- Evaluator / Interpreter ---- */

static Value eval_expr(AstNode *n, Scope *scope, int *ok);

static int is_numeric(EwnetType t) {
    return t == TYPE_WHOLE || t == TYPE_DECI;
}

static double as_double(const Value *v) {
    return (v->type == TYPE_DECI) ? v->dval : (double)v->ival;
}

static int assign_value(Value *dest, EwnetType target_type, const Value *src, int line) {
    if (target_type == src->type) {
        Value copy = val_clone(src);
        val_free(dest);
        *dest = copy;
        return 1;
    }
    /* Implicit whole -> deci widening per Ewnet_spec.md */
    if (target_type == TYPE_DECI && src->type == TYPE_WHOLE) {
        val_free(dest);
        *dest = val_deci((double)src->ival);
        return 1;
    }
    fprintf(stderr,
            "Semantic/Runtime Error (line %d): cannot assign '%s' value to '%s'\n",
            line, type_name(src->type), type_name(target_type));
    ewnet_runtime_errors++;
    return 0;
}

static Value *resolve_lvalue_slot(AstNode *lv, Scope *scope, EwnetType *out_type, int *ok) {
    Symbol *sym = sym_lookup(scope, lv->name);
    if (!sym) {
        report_sem_error(lv->line, "undeclared identifier", lv->name);
        *ok = 0;
        return NULL;
    }
    if (lv->a != NULL) {
        if (!sym->is_array) {
            report_sem_error(lv->line, "cannot index non-array variable", lv->name);
            *ok = 0;
            return NULL;
        }
        Value idx = eval_expr(lv->a, scope, ok);
        if (!*ok) { val_free(&idx); return NULL; }
        if (idx.type != TYPE_WHOLE) {
            report_sem_error(lv->line, "array index must be 'whole' for", lv->name);
            val_free(&idx);
            *ok = 0;
            return NULL;
        }
        if (idx.ival < 0 || idx.ival >= sym->array_len) {
            fprintf(stderr,
                    "Semantic/Runtime Error (line %d): index %lld out of bounds for '%s' (size %lld)\n",
                    lv->line, idx.ival, lv->name, sym->array_len);
            ewnet_runtime_errors++;
            val_free(&idx);
            *ok = 0;
            return NULL;
        }
        *out_type = sym->type;
        return &sym->elements[idx.ival];
    }
    if (sym->is_array) {
        report_sem_error(lv->line, "array requires an index", lv->name);
        *ok = 0;
        return NULL;
    }
    *out_type = sym->type;
    return &sym->scalar;
}

static Value eval_expr(AstNode *n, Scope *scope, int *ok) {
    if (!n || !*ok) {
        return val_whole(0);
    }

    switch (n->kind) {
        case NODE_INT:   return val_whole(n->ival);
        case NODE_DECI:  return val_deci(n->dval);
        case NODE_TEXT:  return val_text_own(ew_strdup(n->name ? n->name : ""));
        case NODE_TRUTH: return val_truth(n->bval);

        case NODE_LVALUE: {
            EwnetType t = TYPE_WHOLE;
            Value *slot = resolve_lvalue_slot(n, scope, &t, ok);
            if (!*ok || !slot) return val_whole(0);
            return val_clone(slot);
        }

        case NODE_UNARY: {
            Value v = eval_expr(n->a, scope, ok);
            if (!*ok) { val_free(&v); return val_whole(0); }
            if (n->op == OP_NOT) {
                if (v.type != TYPE_TRUTH) {
                    report_sem_error(n->line, "operator '!' requires 'truth' operand", NULL);
                    val_free(&v);
                    *ok = 0;
                    return val_whole(0);
                }
                int res = !v.bval;
                val_free(&v);
                return val_truth(res);
            }
            if (n->op == OP_NEG) {
                if (v.type == TYPE_WHOLE) return val_whole(-v.ival);
                if (v.type == TYPE_DECI)  return val_deci(-v.dval);
                report_sem_error(n->line, "unary '-' requires numeric operand", NULL);
                val_free(&v);
                *ok = 0;
                return val_whole(0);
            }
            val_free(&v);
            return val_whole(0);
        }

        case NODE_BINARY: {
            /* Short-circuit logical operators */
            if (n->op == OP_AND || n->op == OP_OR) {
                Value lv = eval_expr(n->a, scope, ok);
                if (!*ok) { val_free(&lv); return val_whole(0); }
                if (lv.type != TYPE_TRUTH) {
                    report_sem_error(n->line, "logical operator requires 'truth' operand", NULL);
                    val_free(&lv);
                    *ok = 0;
                    return val_whole(0);
                }
                if (n->op == OP_AND && !lv.bval) return val_truth(0);
                if (n->op == OP_OR  &&  lv.bval) return val_truth(1);

                Value rv = eval_expr(n->b, scope, ok);
                if (!*ok) { val_free(&rv); return val_whole(0); }
                if (rv.type != TYPE_TRUTH) {
                    report_sem_error(n->line, "logical operator requires 'truth' operand", NULL);
                    val_free(&rv);
                    *ok = 0;
                    return val_whole(0);
                }
                return val_truth(rv.bval);
            }

            Value lv = eval_expr(n->a, scope, ok);
            if (!*ok) { val_free(&lv); return val_whole(0); }
            Value rv = eval_expr(n->b, scope, ok);
            if (!*ok) { val_free(&lv); val_free(&rv); return val_whole(0); }

            /* Arithmetic operators */
            if (n->op == OP_PLUS || n->op == OP_MINUS || n->op == OP_STAR || n->op == OP_SLASH) {
                if (!is_numeric(lv.type) || !is_numeric(rv.type)) {
                    report_sem_error(n->line, "arithmetic operator requires numeric operands", NULL);
                    val_free(&lv); val_free(&rv); *ok = 0;
                    return val_whole(0);
                }
                int both_whole = (lv.type == TYPE_WHOLE && rv.type == TYPE_WHOLE);
                if (n->op == OP_SLASH) {
                    if (as_double(&rv) == 0.0) {
                        report_sem_error(n->line, "division by zero", NULL);
                        *ok = 0;
                        return val_whole(0);
                    }
                    if (both_whole) return val_whole(lv.ival / rv.ival);
                    return val_deci(as_double(&lv) / as_double(&rv));
                }
                if (both_whole) {
                    if (n->op == OP_PLUS)  return val_whole(lv.ival + rv.ival);
                    if (n->op == OP_MINUS) return val_whole(lv.ival - rv.ival);
                    return val_whole(lv.ival * rv.ival);
                } else {
                    double a = as_double(&lv), b = as_double(&rv);
                    if (n->op == OP_PLUS)  return val_deci(a + b);
                    if (n->op == OP_MINUS) return val_deci(a - b);
                    return val_deci(a * b);
                }
            }

            if (n->op == OP_MOD) {
                if (lv.type != TYPE_WHOLE || rv.type != TYPE_WHOLE) {
                    report_sem_error(n->line, "operator '%' requires 'whole' operands", NULL);
                    val_free(&lv); val_free(&rv); *ok = 0;
                    return val_whole(0);
                }
                if (rv.ival == 0) {
                    report_sem_error(n->line, "modulo by zero", NULL);
                    *ok = 0;
                    return val_whole(0);
                }
                return val_whole(lv.ival % rv.ival);
            }

            /* Equality operators */
            if (n->op == OP_EQ || n->op == OP_NEQ) {
                int eq = 0;
                if (is_numeric(lv.type) && is_numeric(rv.type)) {
                    if (lv.type == TYPE_WHOLE && rv.type == TYPE_WHOLE) {
                        eq = (lv.ival == rv.ival);
                    } else {
                        eq = (fabs(as_double(&lv) - as_double(&rv)) < 1e-12);
                    }
                } else if (lv.type == TYPE_TEXT && rv.type == TYPE_TEXT) {
                    eq = (strcmp(lv.sval, rv.sval) == 0);
                } else if (lv.type == TYPE_TRUTH && rv.type == TYPE_TRUTH) {
                    eq = (lv.bval == rv.bval);
                } else {
                    report_sem_error(n->line, "incompatible types for equality comparison", NULL);
                    val_free(&lv); val_free(&rv); *ok = 0;
                    return val_whole(0);
                }
                val_free(&lv); val_free(&rv);
                return val_truth(n->op == OP_EQ ? eq : !eq);
            }

            /* Ordering relational operators */
            if (n->op == OP_LT || n->op == OP_GT || n->op == OP_LE || n->op == OP_GE) {
                if (!is_numeric(lv.type) || !is_numeric(rv.type)) {
                    report_sem_error(n->line, "relational operator requires numeric operands", NULL);
                    val_free(&lv); val_free(&rv); *ok = 0;
                    return val_whole(0);
                }
                double a = as_double(&lv), b = as_double(&rv);
                if (n->op == OP_LT) return val_truth(a <  b);
                if (n->op == OP_GT) return val_truth(a >  b);
                if (n->op == OP_LE) return val_truth(a <= b);
                return val_truth(a >= b);
            }

            val_free(&lv); val_free(&rv);
            return val_whole(0);
        }

        default:
            return val_whole(0);
    }
}

static void print_value(const Value *v) {
    switch (v->type) {
        case TYPE_WHOLE: printf("%lld", v->ival); break;
        case TYPE_DECI:  printf("%g", v->dval); break;
        case TYPE_TEXT:  printf("%s", v->sval ? v->sval : ""); break;
        case TYPE_TRUTH: printf("%s", v->bval ? "fact" : "myth"); break;
    }
}

static int read_value(Value *dest, EwnetType target_type, int line) {
    if (target_type == TYPE_WHOLE) {
        long long x = 0;
        if (scanf("%lld", &x) != 1) {
            report_sem_error(line, "failed to read 'whole' input", NULL);
            return 0;
        }
        *dest = val_whole(x);
        return 1;
    }
    if (target_type == TYPE_DECI) {
        double x = 0.0;
        if (scanf("%lf", &x) != 1) {
            report_sem_error(line, "failed to read 'deci' input", NULL);
            return 0;
        }
        *dest = val_deci(x);
        return 1;
    }
    if (target_type == TYPE_TEXT) {
        char buf[1024];
        if (scanf("%1023s", buf) != 1) {
            report_sem_error(line, "failed to read 'text' input", NULL);
            return 0;
        }
        val_free(dest);
        *dest = val_text_own(ew_strdup(buf));
        return 1;
    }
    if (target_type == TYPE_TRUTH) {
        char buf[64];
        if (scanf("%63s", buf) != 1) {
            report_sem_error(line, "failed to read 'truth' input", NULL);
            return 0;
        }
        if (strcmp(buf, "fact") == 0 || strcmp(buf, "true") == 0 || strcmp(buf, "1") == 0) {
            *dest = val_truth(1);
            return 1;
        }
        if (strcmp(buf, "myth") == 0 || strcmp(buf, "false") == 0 || strcmp(buf, "0") == 0) {
            *dest = val_truth(0);
            return 1;
        }
        report_sem_error(line, "invalid 'truth' input (expected fact/myth)", buf);
        return 0;
    }
    return 0;
}

static void exec_stmt(AstNode *n, Scope *scope, int *ok) {
    if (!n || !*ok) return;

    switch (n->kind) {
        case NODE_BLOCK: {
            Scope *inner = scope_push(scope);
            if (n->items) {
                for (AstNode *s = n->items->head; s && *ok; s = s->next) {
                    exec_stmt(s, inner, ok);
                }
            }
            scope_pop(inner);
            break;
        }

        case NODE_DECL: {
            Symbol *sym = sym_define(scope, n->name, n->dtype, 0, 0, n->line);
            if (!sym) { *ok = 0; break; }
            if (n->a) {
                Value v = eval_expr(n->a, scope, ok);
                if (*ok) {
                    if (!assign_value(&sym->scalar, sym->type, &v, n->line)) {
                        *ok = 0;
                    }
                }
                val_free(&v);
            }
            break;
        }

        case NODE_DECL_ARRAY: {
            Symbol *sym = sym_define(scope, n->name, n->dtype, 1, n->ival, n->line);
            if (!sym) { *ok = 0; }
            break;
        }

        case NODE_ASSIGN: {
            EwnetType target_type = TYPE_WHOLE;
            Value *slot = resolve_lvalue_slot(n->a, scope, &target_type, ok);
            if (!*ok || !slot) break;
            Value v = eval_expr(n->b, scope, ok);
            if (*ok) {
                if (!assign_value(slot, target_type, &v, n->line)) {
                    *ok = 0;
                }
            }
            val_free(&v);
            break;
        }

        case NODE_IF: {
            Value cond = eval_expr(n->a, scope, ok);
            if (!*ok) { val_free(&cond); break; }
            if (cond.type != TYPE_TRUTH) {
                report_sem_error(n->line, "'verify' condition must be of type 'truth'", NULL);
                val_free(&cond);
                *ok = 0;
                break;
            }
            int branch = cond.bval;
            val_free(&cond);
            if (branch) {
                exec_stmt(n->b, scope, ok);
            } else if (n->c) {
                exec_stmt(n->c, scope, ok);
            }
            break;
        }

        case NODE_WHILE: {
            for (;;) {
                Value cond = eval_expr(n->a, scope, ok);
                if (!*ok) { val_free(&cond); break; }
                if (cond.type != TYPE_TRUTH) {
                    report_sem_error(n->line, "'hold' condition must be of type 'truth'", NULL);
                    val_free(&cond);
                    *ok = 0;
                    break;
                }
                int keep = cond.bval;
                val_free(&cond);
                if (!keep) break;
                exec_stmt(n->b, scope, ok);
                if (!*ok) break;
            }
            break;
        }

        case NODE_HEAR: {
            EwnetType target_type = TYPE_WHOLE;
            Value *slot = resolve_lvalue_slot(n->a, scope, &target_type, ok);
            if (!*ok || !slot) break;
            if (!read_value(slot, target_type, n->line)) {
                *ok = 0;
            }
            break;
        }

        case NODE_SPEAK: {
            int first = 1;
            if (n->items) {
                for (AstNode *e = n->items->head; e && *ok; e = e->next) {
                    Value v = eval_expr(e, scope, ok);
                    if (!*ok) { val_free(&v); break; }
                    if (!first) putchar(' ');
                    print_value(&v);
                    first = 0;
                    val_free(&v);
                }
            }
            if (*ok) putchar('\n');
            break;
        }

        default:
            break;
    }
}

static int exec_program(AstNode *prog) {
    if (!prog || prog->kind != NODE_PROGRAM) return 1;
    int ok = 1;
    Scope *global = scope_push(NULL);
    exec_stmt(prog->a, global, &ok);
    scope_pop(global);
    return ok ? 0 : 1;
}

static AstNode *make_bin(OpKind op, AstNode *a, AstNode *b, int line) {
    AstNode *n = ast_new(NODE_BINARY, line);
    n->op = op;
    n->a = a;
    n->b = b;
    return n;
}

static AstNode *make_un(OpKind op, AstNode *a, int line) {
    AstNode *n = ast_new(NODE_UNARY, line);
    n->op = op;
    n->a = a;
    return n;
}

#line 834 "Ewnet_parser.tab.c"

# ifndef YY_CAST
#  ifdef __cplusplus
#   define YY_CAST(Type, Val) static_cast<Type> (Val)
#   define YY_REINTERPRET_CAST(Type, Val) reinterpret_cast<Type> (Val)
#  else
#   define YY_CAST(Type, Val) ((Type) (Val))
#   define YY_REINTERPRET_CAST(Type, Val) ((Type) (Val))
#  endif
# endif
# ifndef YY_NULLPTR
#  if defined __cplusplus
#   if 201103L <= __cplusplus
#    define YY_NULLPTR nullptr
#   else
#    define YY_NULLPTR 0
#   endif
#  else
#   define YY_NULLPTR ((void*)0)
#  endif
# endif

#include "Ewnet_parser.tab.h"
/* Symbol kind.  */
enum yysymbol_kind_t
{
  YYSYMBOL_YYEMPTY = -2,
  YYSYMBOL_YYEOF = 0,                      /* "end of file"  */
  YYSYMBOL_YYerror = 1,                    /* error  */
  YYSYMBOL_YYUNDEF = 2,                    /* "invalid token"  */
  YYSYMBOL_KW_EWNET = 3,                   /* KW_EWNET  */
  YYSYMBOL_KW_OPEN = 4,                    /* KW_OPEN  */
  YYSYMBOL_KW_SEAL = 5,                    /* KW_SEAL  */
  YYSYMBOL_KW_CLAIM = 6,                   /* KW_CLAIM  */
  YYSYMBOL_KW_WHOLE = 7,                   /* KW_WHOLE  */
  YYSYMBOL_KW_DECI = 8,                    /* KW_DECI  */
  YYSYMBOL_KW_TEXT = 9,                    /* KW_TEXT  */
  YYSYMBOL_KW_TRUTH = 10,                  /* KW_TRUTH  */
  YYSYMBOL_KW_VERIFY = 11,                 /* KW_VERIFY  */
  YYSYMBOL_KW_OTHERWISE = 12,              /* KW_OTHERWISE  */
  YYSYMBOL_KW_HOLD = 13,                   /* KW_HOLD  */
  YYSYMBOL_KW_HEAR = 14,                   /* KW_HEAR  */
  YYSYMBOL_KW_SPEAK = 15,                  /* KW_SPEAK  */
  YYSYMBOL_KW_FACT = 16,                   /* KW_FACT  */
  YYSYMBOL_KW_MYTH = 17,                   /* KW_MYTH  */
  YYSYMBOL_ID = 18,                        /* ID  */
  YYSYMBOL_TEXT_LIT = 19,                  /* TEXT_LIT  */
  YYSYMBOL_INT_LIT = 20,                   /* INT_LIT  */
  YYSYMBOL_DECI_LIT = 21,                  /* DECI_LIT  */
  YYSYMBOL_ASSIGN = 22,                    /* ASSIGN  */
  YYSYMBOL_PLUS = 23,                      /* PLUS  */
  YYSYMBOL_MINUS = 24,                     /* MINUS  */
  YYSYMBOL_STAR = 25,                      /* STAR  */
  YYSYMBOL_SLASH = 26,                     /* SLASH  */
  YYSYMBOL_MOD = 27,                       /* MOD  */
  YYSYMBOL_EQ = 28,                        /* EQ  */
  YYSYMBOL_NEQ = 29,                       /* NEQ  */
  YYSYMBOL_LE = 30,                        /* LE  */
  YYSYMBOL_GE = 31,                        /* GE  */
  YYSYMBOL_LT = 32,                        /* LT  */
  YYSYMBOL_GT = 33,                        /* GT  */
  YYSYMBOL_AND = 34,                       /* AND  */
  YYSYMBOL_OR = 35,                        /* OR  */
  YYSYMBOL_NOT = 36,                       /* NOT  */
  YYSYMBOL_COLON = 37,                     /* COLON  */
  YYSYMBOL_DOT = 38,                       /* DOT  */
  YYSYMBOL_COMMA = 39,                     /* COMMA  */
  YYSYMBOL_LPAREN = 40,                    /* LPAREN  */
  YYSYMBOL_RPAREN = 41,                    /* RPAREN  */
  YYSYMBOL_LBRACK = 42,                    /* LBRACK  */
  YYSYMBOL_RBRACK = 43,                    /* RBRACK  */
  YYSYMBOL_UMINUS = 44,                    /* UMINUS  */
  YYSYMBOL_YYACCEPT = 45,                  /* $accept  */
  YYSYMBOL_program = 46,                   /* program  */
  YYSYMBOL_block = 47,                     /* block  */
  YYSYMBOL_stmt_list = 48,                 /* stmt_list  */
  YYSYMBOL_stmt = 49,                      /* stmt  */
  YYSYMBOL_decl_stmt = 50,                 /* decl_stmt  */
  YYSYMBOL_type = 51,                      /* type  */
  YYSYMBOL_assign_stmt = 52,               /* assign_stmt  */
  YYSYMBOL_lvalue = 53,                    /* lvalue  */
  YYSYMBOL_if_stmt = 54,                   /* if_stmt  */
  YYSYMBOL_else_opt = 55,                  /* else_opt  */
  YYSYMBOL_while_stmt = 56,                /* while_stmt  */
  YYSYMBOL_io_stmt = 57,                   /* io_stmt  */
  YYSYMBOL_expr_list = 58,                 /* expr_list  */
  YYSYMBOL_expr = 59                       /* expr  */
};
typedef enum yysymbol_kind_t yysymbol_kind_t;




#ifdef short
# undef short
#endif

/* On compilers that do not define __PTRDIFF_MAX__ etc., make sure
   <limits.h> and (if available) <stdint.h> are included
   so that the code can choose integer types of a good width.  */

#ifndef __PTRDIFF_MAX__
# include <limits.h> /* INFRINGES ON USER NAME SPACE */
# if defined __STDC_VERSION__ && 199901 <= __STDC_VERSION__
#  include <stdint.h> /* INFRINGES ON USER NAME SPACE */
#  define YY_STDINT_H
# endif
#endif

/* Narrow types that promote to a signed type and that can represent a
   signed or unsigned integer of at least N bits.  In tables they can
   save space and decrease cache pressure.  Promoting to a signed type
   helps avoid bugs in integer arithmetic.  */

#ifdef __INT_LEAST8_MAX__
typedef __INT_LEAST8_TYPE__ yytype_int8;
#elif defined YY_STDINT_H
typedef int_least8_t yytype_int8;
#else
typedef signed char yytype_int8;
#endif

#ifdef __INT_LEAST16_MAX__
typedef __INT_LEAST16_TYPE__ yytype_int16;
#elif defined YY_STDINT_H
typedef int_least16_t yytype_int16;
#else
typedef short yytype_int16;
#endif

/* Work around bug in HP-UX 11.23, which defines these macros
   incorrectly for preprocessor constants.  This workaround can likely
   be removed in 2023, as HPE has promised support for HP-UX 11.23
   (aka HP-UX 11i v2) only through the end of 2022; see Table 2 of
   <https://h20195.www2.hpe.com/V2/getpdf.aspx/4AA4-7673ENW.pdf>.  */
#ifdef __hpux
# undef UINT_LEAST8_MAX
# undef UINT_LEAST16_MAX
# define UINT_LEAST8_MAX 255
# define UINT_LEAST16_MAX 65535
#endif

#if defined __UINT_LEAST8_MAX__ && __UINT_LEAST8_MAX__ <= __INT_MAX__
typedef __UINT_LEAST8_TYPE__ yytype_uint8;
#elif (!defined __UINT_LEAST8_MAX__ && defined YY_STDINT_H \
       && UINT_LEAST8_MAX <= INT_MAX)
typedef uint_least8_t yytype_uint8;
#elif !defined __UINT_LEAST8_MAX__ && UCHAR_MAX <= INT_MAX
typedef unsigned char yytype_uint8;
#else
typedef short yytype_uint8;
#endif

#if defined __UINT_LEAST16_MAX__ && __UINT_LEAST16_MAX__ <= __INT_MAX__
typedef __UINT_LEAST16_TYPE__ yytype_uint16;
#elif (!defined __UINT_LEAST16_MAX__ && defined YY_STDINT_H \
       && UINT_LEAST16_MAX <= INT_MAX)
typedef uint_least16_t yytype_uint16;
#elif !defined __UINT_LEAST16_MAX__ && USHRT_MAX <= INT_MAX
typedef unsigned short yytype_uint16;
#else
typedef int yytype_uint16;
#endif

#ifndef YYPTRDIFF_T
# if defined __PTRDIFF_TYPE__ && defined __PTRDIFF_MAX__
#  define YYPTRDIFF_T __PTRDIFF_TYPE__
#  define YYPTRDIFF_MAXIMUM __PTRDIFF_MAX__
# elif defined PTRDIFF_MAX
#  ifndef ptrdiff_t
#   include <stddef.h> /* INFRINGES ON USER NAME SPACE */
#  endif
#  define YYPTRDIFF_T ptrdiff_t
#  define YYPTRDIFF_MAXIMUM PTRDIFF_MAX
# elif defined _MSC_VER
   /* MSVC defines neither __PTRDIFF_MAX__ nor PTRDIFF_MAX -- the latter lives
      in <stdint.h>, which is included above only for C99 and later, and MSVC
      reports __STDC_VERSION__ only under /std:c11 or later.  ptrdiff_t is 64
      bits on 64-bit Windows, so the 'long' fallback below would truncate it
      and every x64 build would warn C4244.  <stddef.h> is enough here;
      reaching for <stdint.h> instead would redefine the integer limits a
      generated flex scanner declares when both files meet in one translation
      unit.  */
#  ifndef ptrdiff_t
#   include <stddef.h> /* INFRINGES ON USER NAME SPACE */
#  endif
#  define YYPTRDIFF_T ptrdiff_t
#  ifdef _WIN64
#   define YYPTRDIFF_MAXIMUM LLONG_MAX
#  else
#   define YYPTRDIFF_MAXIMUM INT_MAX
#  endif
# else
#  define YYPTRDIFF_T long
#  define YYPTRDIFF_MAXIMUM LONG_MAX
# endif
#endif

#ifndef YYSIZE_T
# ifdef __SIZE_TYPE__
#  define YYSIZE_T __SIZE_TYPE__
# elif defined size_t
#  define YYSIZE_T size_t
# elif defined __STDC_VERSION__ && 199901 <= __STDC_VERSION__
#  include <stddef.h> /* INFRINGES ON USER NAME SPACE */
#  define YYSIZE_T size_t
# else
#  define YYSIZE_T unsigned
# endif
#endif

#define YYSIZE_MAXIMUM                                  \
  YY_CAST (YYPTRDIFF_T,                                 \
           (YYPTRDIFF_MAXIMUM < YY_CAST (YYSIZE_T, -1)  \
            ? YYPTRDIFF_MAXIMUM                         \
            : YY_CAST (YYSIZE_T, -1)))

#define YYSIZEOF(X) YY_CAST (YYPTRDIFF_T, sizeof (X))


/* Stored state numbers (used for stacks). */
typedef yytype_int8 yy_state_t;

/* State numbers in computations.  */
typedef int yy_state_fast_t;

#ifndef YY_
# if defined YYENABLE_NLS && YYENABLE_NLS
#  if ENABLE_NLS
#   include <libintl.h> /* INFRINGES ON USER NAME SPACE */
#   define YY_(Msgid) dgettext ("bison-runtime", Msgid)
#  endif
# endif
# ifndef YY_
#  define YY_(Msgid) Msgid
# endif
#endif


#ifndef YY_ATTRIBUTE_PURE
# if defined __GNUC__ && 2 < __GNUC__ + (96 <= __GNUC_MINOR__)
#  define YY_ATTRIBUTE_PURE __attribute__ ((__pure__))
# else
#  define YY_ATTRIBUTE_PURE
# endif
#endif

#ifndef YY_ATTRIBUTE_UNUSED
# if defined __GNUC__ && 2 < __GNUC__ + (7 <= __GNUC_MINOR__)
#  define YY_ATTRIBUTE_UNUSED __attribute__ ((__unused__))
# else
#  define YY_ATTRIBUTE_UNUSED
# endif
#endif

/* Suppress unused-variable warnings by "using" E.  */
#if ! defined lint || defined __GNUC__
# define YY_USE(E) ((void) (E))
#else
# define YY_USE(E) /* empty */
#endif

/* Suppress an incorrect diagnostic about yylval being uninitialized.  */
#if defined __GNUC__ && ! defined __ICC && 406 <= __GNUC__ * 100 + __GNUC_MINOR__
# if __GNUC__ * 100 + __GNUC_MINOR__ < 407
#  define YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN                           \
    _Pragma ("GCC diagnostic push")                                     \
    _Pragma ("GCC diagnostic ignored \"-Wuninitialized\"")
# else
#  define YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN                           \
    _Pragma ("GCC diagnostic push")                                     \
    _Pragma ("GCC diagnostic ignored \"-Wuninitialized\"")              \
    _Pragma ("GCC diagnostic ignored \"-Wmaybe-uninitialized\"")
# endif
# define YY_IGNORE_MAYBE_UNINITIALIZED_END      \
    _Pragma ("GCC diagnostic pop")
#else
# define YY_INITIAL_VALUE(Value) Value
#endif
#ifndef YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
# define YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
# define YY_IGNORE_MAYBE_UNINITIALIZED_END
#endif
#ifndef YY_INITIAL_VALUE
# define YY_INITIAL_VALUE(Value) /* Nothing. */
#endif

#if defined __cplusplus && defined __GNUC__ && ! defined __ICC && 6 <= __GNUC__
# define YY_IGNORE_USELESS_CAST_BEGIN                          \
    _Pragma ("GCC diagnostic push")                            \
    _Pragma ("GCC diagnostic ignored \"-Wuseless-cast\"")
# define YY_IGNORE_USELESS_CAST_END            \
    _Pragma ("GCC diagnostic pop")
#endif
#ifndef YY_IGNORE_USELESS_CAST_BEGIN
# define YY_IGNORE_USELESS_CAST_BEGIN
# define YY_IGNORE_USELESS_CAST_END
#endif


#define YY_ASSERT(E) ((void) (0 && (E)))

#if !defined yyoverflow

/* The parser invokes alloca or malloc; define the necessary symbols.  */

# ifdef YYSTACK_USE_ALLOCA
#  if YYSTACK_USE_ALLOCA
#   ifdef __GNUC__
#    define YYSTACK_ALLOC __builtin_alloca
#   elif defined __BUILTIN_VA_ARG_INCR
#    include <alloca.h> /* INFRINGES ON USER NAME SPACE */
#   elif defined _AIX
#    define YYSTACK_ALLOC __alloca
#   elif defined _MSC_VER
#    include <malloc.h> /* INFRINGES ON USER NAME SPACE */
#    define alloca _alloca
#   else
#    define YYSTACK_ALLOC alloca
#    if ! defined _ALLOCA_H && ! defined EXIT_SUCCESS
#     include <stdlib.h> /* INFRINGES ON USER NAME SPACE */
      /* Use EXIT_SUCCESS as a witness for stdlib.h.  */
#     ifndef EXIT_SUCCESS
#      define EXIT_SUCCESS 0
#     endif
#    endif
#   endif
#  endif
# endif

# ifdef YYSTACK_ALLOC
   /* Pacify GCC's 'empty if-body' warning.  */
#  define YYSTACK_FREE(Ptr) do { /* empty */; } while (0)
#  ifndef YYSTACK_ALLOC_MAXIMUM
    /* The OS might guarantee only one guard page at the bottom of the stack,
       and a page size can be as small as 4096 bytes.  So we cannot safely
       invoke alloca (N) if N exceeds 4096.  Use a slightly smaller number
       to allow for a few compiler-allocated temporary stack slots.  */
#   define YYSTACK_ALLOC_MAXIMUM 4032 /* reasonable circa 2006 */
#  endif
# else
#  define YYSTACK_ALLOC YYMALLOC
#  define YYSTACK_FREE YYFREE
#  ifndef YYSTACK_ALLOC_MAXIMUM
#   define YYSTACK_ALLOC_MAXIMUM YYSIZE_MAXIMUM
#  endif
#  if (defined __cplusplus && ! defined EXIT_SUCCESS \
       && ! ((defined YYMALLOC || defined malloc) \
             && (defined YYFREE || defined free)))
#   include <stdlib.h> /* INFRINGES ON USER NAME SPACE */
#   ifndef EXIT_SUCCESS
#    define EXIT_SUCCESS 0
#   endif
#  endif
#  ifndef YYMALLOC
#   define YYMALLOC malloc
#   if ! defined malloc && ! defined EXIT_SUCCESS
void *malloc (YYSIZE_T); /* INFRINGES ON USER NAME SPACE */
#   endif
#  endif
#  ifndef YYFREE
#   define YYFREE free
#   if ! defined free && ! defined EXIT_SUCCESS
void free (void *); /* INFRINGES ON USER NAME SPACE */
#   endif
#  endif
# endif
#endif /* !defined yyoverflow */

#if (! defined yyoverflow \
     && (! defined __cplusplus \
         || (defined YYSTYPE_IS_TRIVIAL && YYSTYPE_IS_TRIVIAL)))

/* A type that is properly aligned for any stack member.  */
union yyalloc
{
  yy_state_t yyss_alloc;
  YYSTYPE yyvs_alloc;
};

/* The size of the maximum gap between one aligned stack and the next.  */
# define YYSTACK_GAP_MAXIMUM (YYSIZEOF (union yyalloc) - 1)

/* The size of an array large to enough to hold all stacks, each with
   N elements.  */
# define YYSTACK_BYTES(N) \
     ((N) * (YYSIZEOF (yy_state_t) + YYSIZEOF (YYSTYPE)) \
      + YYSTACK_GAP_MAXIMUM)

# define YYCOPY_NEEDED 1

/* Relocate STACK from its old location to the new one.  The
   local variables YYSIZE and YYSTACKSIZE give the old and new number of
   elements in the stack, and YYPTR gives the new location of the
   stack.  Advance YYPTR to a properly aligned location for the next
   stack.  */
# define YYSTACK_RELOCATE(Stack_alloc, Stack)                           \
    do                                                                  \
      {                                                                 \
        YYPTRDIFF_T yynewbytes;                                         \
        YYCOPY (&yyptr->Stack_alloc, Stack, yysize);                    \
        Stack = &yyptr->Stack_alloc;                                    \
        yynewbytes = yystacksize * YYSIZEOF (*Stack) + YYSTACK_GAP_MAXIMUM; \
        yyptr += yynewbytes / YYSIZEOF (*yyptr);                        \
      }                                                                 \
    while (0)

#endif

#if defined YYCOPY_NEEDED && YYCOPY_NEEDED
/* Copy COUNT objects from SRC to DST.  The source and destination do
   not overlap.  */
# ifndef YYCOPY
#  if defined __GNUC__ && 1 < __GNUC__
#   define YYCOPY(Dst, Src, Count) \
      __builtin_memcpy (Dst, Src, YY_CAST (YYSIZE_T, (Count)) * sizeof (*(Src)))
#  else
#   define YYCOPY(Dst, Src, Count)              \
      do                                        \
        {                                       \
          YYPTRDIFF_T yyi;                      \
          for (yyi = 0; yyi < (Count); yyi++)   \
            (Dst)[yyi] = (Src)[yyi];            \
        }                                       \
      while (0)
#  endif
# endif
#endif /* !YYCOPY_NEEDED */

/* YYFINAL -- State number of the termination state.  */
#define YYFINAL  4
/* YYLAST -- Last index in YYTABLE.  */
#define YYLAST   257

/* YYNTOKENS -- Number of terminals.  */
#define YYNTOKENS  45
/* YYNNTS -- Number of nonterminals.  */
#define YYNNTS  15
/* YYNRULES -- Number of rules.  */
#define YYNRULES  54
/* YYNSTATES -- Number of states.  */
#define YYNSTATES  110

/* YYMAXUTOK -- Last valid token kind.  */
#define YYMAXUTOK   299


/* YYTRANSLATE(TOKEN-NUM) -- Symbol number corresponding to TOKEN-NUM
   as returned by yylex, with out-of-bounds checking.  */
#define YYTRANSLATE(YYX)                                \
  (0 <= (YYX) && (YYX) <= YYMAXUTOK                     \
   ? YY_CAST (yysymbol_kind_t, yytranslate[YYX])        \
   : YYSYMBOL_YYUNDEF)

/* YYTRANSLATE[TOKEN-NUM] -- Symbol number corresponding to TOKEN-NUM
   as returned by yylex.  */
static const yytype_int8 yytranslate[] =
{
       0,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     1,     2,     3,     4,
       5,     6,     7,     8,     9,    10,    11,    12,    13,    14,
      15,    16,    17,    18,    19,    20,    21,    22,    23,    24,
      25,    26,    27,    28,    29,    30,    31,    32,    33,    34,
      35,    36,    37,    38,    39,    40,    41,    42,    43,    44
};

#if YYDEBUG
/* YYRLINE[YYN] -- Source line where rule number YYN was defined.  */
static const yytype_int16 yyrline[] =
{
       0,   822,   822,   833,   842,   847,   853,   854,   855,   856,
     857,   858,   859,   867,   874,   882,   893,   894,   895,   896,
     900,   910,   916,   926,   934,   944,   945,   949,   956,   965,
     971,   980,   984,   992,   993,   994,   995,   996,   997,   998,
     999,  1000,  1001,  1002,  1003,  1004,  1005,  1006,  1007,  1013,
    1019,  1025,  1031,  1037,  1038
};
#endif

/** Accessing symbol of state STATE.  */
#define YY_ACCESSING_SYMBOL(State) YY_CAST (yysymbol_kind_t, yystos[State])

#if YYDEBUG || 0
/* The user-facing name of the symbol whose (internal) number is
   YYSYMBOL.  No bounds checking.  */
static const char *yysymbol_name (yysymbol_kind_t yysymbol) YY_ATTRIBUTE_UNUSED;

/* YYTNAME[SYMBOL-NUM] -- String name of the symbol SYMBOL-NUM.
   First, the terminals, then, starting at YYNTOKENS, nonterminals.  */
static const char *const yytname[] =
{
  "\"end of file\"", "error", "\"invalid token\"", "KW_EWNET", "KW_OPEN",
  "KW_SEAL", "KW_CLAIM", "KW_WHOLE", "KW_DECI", "KW_TEXT", "KW_TRUTH",
  "KW_VERIFY", "KW_OTHERWISE", "KW_HOLD", "KW_HEAR", "KW_SPEAK", "KW_FACT",
  "KW_MYTH", "ID", "TEXT_LIT", "INT_LIT", "DECI_LIT", "ASSIGN", "PLUS",
  "MINUS", "STAR", "SLASH", "MOD", "EQ", "NEQ", "LE", "GE", "LT", "GT",
  "AND", "OR", "NOT", "COLON", "DOT", "COMMA", "LPAREN", "RPAREN",
  "LBRACK", "RBRACK", "UMINUS", "$accept", "program", "block", "stmt_list",
  "stmt", "decl_stmt", "type", "assign_stmt", "lvalue", "if_stmt",
  "else_opt", "while_stmt", "io_stmt", "expr_list", "expr", YY_NULLPTR
};

static const char *
yysymbol_name (yysymbol_kind_t yysymbol)
{
  return yytname[yysymbol];
}
#endif

#define YYPACT_NINF (-34)

#define yypact_value_is_default(Yyn) \
  ((Yyn) == YYPACT_NINF)

#define YYTABLE_NINF (-1)

#define yytable_value_is_error(Yyn) \
  0

/* YYPACT[STATE-NUM] -- Index in YYTABLE of the portion describing
   STATE-NUM.  */
static const yytype_int16 yypact[] =
{
       5,    -9,    18,    15,   -34,   -34,   -34,   160,   -17,   -34,
       4,   -15,   -14,     9,    66,   -19,   -34,   -34,   -34,   -34,
      42,   -34,   -34,   -34,   -34,    43,    41,    55,    40,   -34,
     -34,   -34,   -34,   -34,    66,    66,    66,   -34,   -33,   188,
      66,    66,   113,    47,    84,    48,   103,   -34,   -34,   -34,
     122,   -34,    66,    66,    66,    66,    66,    66,    66,    66,
      66,    66,    66,    66,    66,    66,    20,   156,   -34,   -34,
     -34,   -34,   -18,    15,    15,    15,    15,   -34,   188,   -12,
     -12,   -34,   -34,   -34,   224,   224,    74,    74,    74,    74,
     213,   201,   -34,   -34,    66,   -34,    72,    81,    81,   -34,
     -34,   172,    51,    15,   -34,   -34,   -34,    65,   -34,   -34
};

/* YYDEFACT[STATE-NUM] -- Default reduction number in state STATE-NUM.
   Performed when YYTABLE does not specify something else to do.  Zero
   means the default is an error.  */
static const yytype_int8 yydefact[] =
{
       0,     0,     0,     0,     1,     5,     2,     0,     0,     3,
       0,     0,     0,     0,     0,    21,    11,     4,     6,     7,
       0,     8,     9,    10,    12,     0,     0,     0,     0,    51,
      52,    50,    48,    49,     0,     0,     0,    53,     0,    32,
       0,     0,     0,     0,     0,     0,     0,    29,    47,    46,
       0,    30,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,    16,    17,
      18,    19,     0,     0,     0,     0,     0,    54,    31,    41,
      42,    43,    44,    45,    35,    36,    39,    40,    37,    38,
      34,    33,    22,    20,     0,    13,     0,    26,    26,    28,
      27,     0,     0,     0,    24,    23,    14,     0,    25,    15
};

/* YYPGOTO[NTERM-NUM].  */
static const yytype_int8 yypgoto[] =
{
     -34,   -34,    -7,   -34,   -34,   -34,   -34,   -34,    -6,   -34,
       6,   -34,   -34,   -34,   -24
};

/* YYDEFGOTO[NTERM-NUM].  */
static const yytype_int8 yydefgoto[] =
{
       0,     2,     6,     7,    17,    18,    72,    19,    37,    21,
     104,    22,    23,    38,    39
};

/* YYTABLE[YYPACT[STATE-NUM]] -- What to do in state STATE-NUM.  If
   positive, shift that token.  If negative, reduce the rule whose
   number is the opposite.  If YYTABLE_NINF, syntax error.  */
static const yytype_int8 yytable[] =
{
      16,    20,    44,    46,    94,    51,    52,    28,     1,     3,
      48,    49,    50,    55,    56,    57,    66,    67,     4,     5,
      95,    24,    25,    40,    96,    26,    27,    15,    78,    79,
      80,    81,    82,    83,    84,    85,    86,    87,    88,    89,
      90,    91,    43,    53,    54,    55,    56,    57,    58,    59,
      60,    61,    62,    63,    64,    65,    45,    29,    30,    15,
      31,    32,    33,    92,    41,    34,    97,    98,    99,   100,
     101,    29,    30,    15,    31,    32,    33,    35,    47,    34,
      42,    36,    29,    30,    15,    31,    32,    33,    73,    75,
      34,    35,   102,   103,   107,    36,   108,    53,    54,    55,
      56,    57,    35,   109,   105,     0,    36,    53,    54,    55,
      56,    57,    58,    59,    60,    61,    62,    63,    64,    65,
      68,    69,    70,    71,     0,    74,    53,    54,    55,    56,
      57,    58,    59,    60,    61,    62,    63,    64,    65,     0,
       0,     0,     0,     0,    76,    53,    54,    55,    56,    57,
      58,    59,    60,    61,    62,    63,    64,    65,     0,     0,
       0,     8,     0,    77,     5,     9,    10,     0,     0,     0,
       0,    11,     0,    12,    13,    14,     0,     0,    15,    53,
      54,    55,    56,    57,    58,    59,    60,    61,    62,    63,
      64,    65,     0,     0,    93,    53,    54,    55,    56,    57,
      58,    59,    60,    61,    62,    63,    64,    65,     0,     0,
     106,    53,    54,    55,    56,    57,    58,    59,    60,    61,
      62,    63,    64,    65,    53,    54,    55,    56,    57,    58,
      59,    60,    61,    62,    63,    64,    53,    54,    55,    56,
      57,    58,    59,    60,    61,    62,    63,    53,    54,    55,
      56,    57,     0,     0,    60,    61,    62,    63
};

static const yytype_int8 yycheck[] =
{
       7,     7,    26,    27,    22,    38,    39,    13,     3,    18,
      34,    35,    36,    25,    26,    27,    40,    41,     0,     4,
      38,    38,    18,    42,    42,    40,    40,    18,    52,    53,
      54,    55,    56,    57,    58,    59,    60,    61,    62,    63,
      64,    65,     1,    23,    24,    25,    26,    27,    28,    29,
      30,    31,    32,    33,    34,    35,     1,    16,    17,    18,
      19,    20,    21,    43,    22,    24,    73,    74,    75,    76,
      94,    16,    17,    18,    19,    20,    21,    36,    38,    24,
      37,    40,    16,    17,    18,    19,    20,    21,    41,    41,
      24,    36,    20,    12,    43,    40,   103,    23,    24,    25,
      26,    27,    36,    38,    98,    -1,    40,    23,    24,    25,
      26,    27,    28,    29,    30,    31,    32,    33,    34,    35,
       7,     8,     9,    10,    -1,    41,    23,    24,    25,    26,
      27,    28,    29,    30,    31,    32,    33,    34,    35,    -1,
      -1,    -1,    -1,    -1,    41,    23,    24,    25,    26,    27,
      28,    29,    30,    31,    32,    33,    34,    35,    -1,    -1,
      -1,     1,    -1,    41,     4,     5,     6,    -1,    -1,    -1,
      -1,    11,    -1,    13,    14,    15,    -1,    -1,    18,    23,
      24,    25,    26,    27,    28,    29,    30,    31,    32,    33,
      34,    35,    -1,    -1,    38,    23,    24,    25,    26,    27,
      28,    29,    30,    31,    32,    33,    34,    35,    -1,    -1,
      38,    23,    24,    25,    26,    27,    28,    29,    30,    31,
      32,    33,    34,    35,    23,    24,    25,    26,    27,    28,
      29,    30,    31,    32,    33,    34,    23,    24,    25,    26,
      27,    28,    29,    30,    31,    32,    33,    23,    24,    25,
      26,    27,    -1,    -1,    30,    31,    32,    33
};

/* YYSTOS[STATE-NUM] -- The symbol kind of the accessing symbol of
   state STATE-NUM.  */
static const yytype_int8 yystos[] =
{
       0,     3,    46,    18,     0,     4,    47,    48,     1,     5,
       6,    11,    13,    14,    15,    18,    47,    49,    50,    52,
      53,    54,    56,    57,    38,    18,    40,    40,    53,    16,
      17,    19,    20,    21,    24,    36,    40,    53,    58,    59,
      42,    22,    37,     1,    59,     1,    59,    38,    59,    59,
      59,    38,    39,    23,    24,    25,    26,    27,    28,    29,
      30,    31,    32,    33,    34,    35,    59,    59,     7,     8,
       9,    10,    51,    41,    41,    41,    41,    41,    59,    59,
      59,    59,    59,    59,    59,    59,    59,    59,    59,    59,
      59,    59,    43,    38,    22,    38,    42,    47,    47,    47,
      47,    59,    20,    12,    55,    55,    38,    43,    47,    38
};

/* YYR1[RULE-NUM] -- Symbol kind of the left-hand side of rule RULE-NUM.  */
static const yytype_int8 yyr1[] =
{
       0,    45,    46,    47,    48,    48,    49,    49,    49,    49,
      49,    49,    49,    50,    50,    50,    51,    51,    51,    51,
      52,    53,    53,    54,    54,    55,    55,    56,    56,    57,
      57,    58,    58,    59,    59,    59,    59,    59,    59,    59,
      59,    59,    59,    59,    59,    59,    59,    59,    59,    59,
      59,    59,    59,    59,    59
};

/* YYR2[RULE-NUM] -- Number of symbols on the right-hand side of rule RULE-NUM.  */
static const yytype_int8 yyr2[] =
{
       0,     2,     3,     3,     2,     0,     1,     1,     1,     1,
       1,     1,     2,     5,     7,     8,     1,     1,     1,     1,
       4,     1,     4,     6,     6,     2,     0,     5,     5,     3,
       3,     3,     1,     3,     3,     3,     3,     3,     3,     3,
       3,     3,     3,     3,     3,     3,     2,     2,     1,     1,
       1,     1,     1,     1,     3
};


enum { YYENOMEM = -2 };

#define yyerrok         (yyerrstatus = 0)
#define yyclearin       (yychar = YYEMPTY)

#define YYACCEPT        goto yyacceptlab
#define YYABORT         goto yyabortlab
#define YYERROR         goto yyerrorlab
#define YYNOMEM         goto yyexhaustedlab


#define YYRECOVERING()  (!!yyerrstatus)

#define YYBACKUP(Token, Value)                                    \
  do                                                              \
    if (yychar == YYEMPTY)                                        \
      {                                                           \
        yychar = (Token);                                         \
        yylval = (Value);                                         \
        YYPOPSTACK (yylen);                                       \
        yystate = *yyssp;                                         \
        goto yybackup;                                            \
      }                                                           \
    else                                                          \
      {                                                           \
        yyerror (YY_("syntax error: cannot back up")); \
        YYERROR;                                                  \
      }                                                           \
  while (0)

/* Backward compatibility with an undocumented macro.
   Use YYerror or YYUNDEF. */
#define YYERRCODE YYUNDEF


/* Enable debugging if requested.  */
#if YYDEBUG

# ifndef YYFPRINTF
#  include <stdio.h> /* INFRINGES ON USER NAME SPACE */
#  define YYFPRINTF fprintf
# endif

# define YYDPRINTF(Args)                        \
do {                                            \
  if (yydebug)                                  \
    YYFPRINTF Args;                             \
} while (0)




# define YY_SYMBOL_PRINT(Title, Kind, Value, Location)                    \
do {                                                                      \
  if (yydebug)                                                            \
    {                                                                     \
      YYFPRINTF (stderr, "%s ", Title);                                   \
      yy_symbol_print (stderr,                                            \
                  Kind, Value); \
      YYFPRINTF (stderr, "\n");                                           \
    }                                                                     \
} while (0)


/*-----------------------------------.
| Print this symbol's value on YYO.  |
`-----------------------------------*/

static void
yy_symbol_value_print (FILE *yyo,
                       yysymbol_kind_t yykind, YYSTYPE const * const yyvaluep)
{
  FILE *yyoutput = yyo;
  YY_USE (yyoutput);
  if (!yyvaluep)
    return;
  YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
  YY_USE (yykind);
  YY_IGNORE_MAYBE_UNINITIALIZED_END
}


/*---------------------------.
| Print this symbol on YYO.  |
`---------------------------*/

static void
yy_symbol_print (FILE *yyo,
                 yysymbol_kind_t yykind, YYSTYPE const * const yyvaluep)
{
  YYFPRINTF (yyo, "%s %s (",
             yykind < YYNTOKENS ? "token" : "nterm", yysymbol_name (yykind));

  yy_symbol_value_print (yyo, yykind, yyvaluep);
  YYFPRINTF (yyo, ")");
}

/*------------------------------------------------------------------.
| yy_stack_print -- Print the state stack from its BOTTOM up to its |
| TOP (included).                                                   |
`------------------------------------------------------------------*/

static void
yy_stack_print (yy_state_t *yybottom, yy_state_t *yytop)
{
  YYFPRINTF (stderr, "Stack now");
  for (; yybottom <= yytop; yybottom++)
    {
      int yybot = *yybottom;
      YYFPRINTF (stderr, " %d", yybot);
    }
  YYFPRINTF (stderr, "\n");
}

# define YY_STACK_PRINT(Bottom, Top)                            \
do {                                                            \
  if (yydebug)                                                  \
    yy_stack_print ((Bottom), (Top));                           \
} while (0)


/*------------------------------------------------.
| Report that the YYRULE is going to be reduced.  |
`------------------------------------------------*/

static void
yy_reduce_print (yy_state_t *yyssp, YYSTYPE *yyvsp,
                 int yyrule)
{
  int yylno = yyrline[yyrule];
  int yynrhs = yyr2[yyrule];
  int yyi;
  YYFPRINTF (stderr, "Reducing stack by rule %d (line %d):\n",
             yyrule - 1, yylno);
  /* The symbols being reduced.  */
  for (yyi = 0; yyi < yynrhs; yyi++)
    {
      YYFPRINTF (stderr, "   $%d = ", yyi + 1);
      yy_symbol_print (stderr,
                       YY_ACCESSING_SYMBOL (+yyssp[yyi + 1 - yynrhs]),
                       &yyvsp[(yyi + 1) - (yynrhs)]);
      YYFPRINTF (stderr, "\n");
    }
}

# define YY_REDUCE_PRINT(Rule)          \
do {                                    \
  if (yydebug)                          \
    yy_reduce_print (yyssp, yyvsp, Rule); \
} while (0)

/* Nonzero means print parse trace.  It is left uninitialized so that
   multiple parsers can coexist.  */
int yydebug;
#else /* !YYDEBUG */
# define YYDPRINTF(Args) ((void) 0)
# define YY_SYMBOL_PRINT(Title, Kind, Value, Location)
# define YY_STACK_PRINT(Bottom, Top)
# define YY_REDUCE_PRINT(Rule)
#endif /* !YYDEBUG */


/* YYINITDEPTH -- initial size of the parser's stacks.  */
#ifndef YYINITDEPTH
# define YYINITDEPTH 200
#endif

/* YYMAXDEPTH -- maximum size the stacks can grow to (effective only
   if the built-in stack extension method is used).

   Do not make this value too large; the results are undefined if
   YYSTACK_ALLOC_MAXIMUM < YYSTACK_BYTES (YYMAXDEPTH)
   evaluated with infinite-precision integer arithmetic.  */

#ifndef YYMAXDEPTH
# define YYMAXDEPTH 10000
#endif






/*-----------------------------------------------.
| Release the memory associated to this symbol.  |
`-----------------------------------------------*/

static void
yydestruct (const char *yymsg,
            yysymbol_kind_t yykind, YYSTYPE *yyvaluep)
{
  YY_USE (yyvaluep);
  if (!yymsg)
    yymsg = "Deleting";
  YY_SYMBOL_PRINT (yymsg, yykind, yyvaluep, yylocationp);

  YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
  switch (yykind)
    {
    case YYSYMBOL_ID: /* ID  */
#line 813 "Ewnet_parser.y"
            { free(((*yyvaluep).sval)); }
#line 1732 "Ewnet_parser.tab.c"
        break;

    case YYSYMBOL_TEXT_LIT: /* TEXT_LIT  */
#line 813 "Ewnet_parser.y"
            { free(((*yyvaluep).sval)); }
#line 1738 "Ewnet_parser.tab.c"
        break;

    case YYSYMBOL_block: /* block  */
#line 814 "Ewnet_parser.y"
            { ast_free(((*yyvaluep).node)); }
#line 1744 "Ewnet_parser.tab.c"
        break;

    case YYSYMBOL_stmt_list: /* stmt_list  */
#line 815 "Ewnet_parser.y"
            { ast_list_free(((*yyvaluep).list)); }
#line 1750 "Ewnet_parser.tab.c"
        break;

    case YYSYMBOL_stmt: /* stmt  */
#line 814 "Ewnet_parser.y"
            { ast_free(((*yyvaluep).node)); }
#line 1756 "Ewnet_parser.tab.c"
        break;

    case YYSYMBOL_decl_stmt: /* decl_stmt  */
#line 814 "Ewnet_parser.y"
            { ast_free(((*yyvaluep).node)); }
#line 1762 "Ewnet_parser.tab.c"
        break;

    case YYSYMBOL_assign_stmt: /* assign_stmt  */
#line 814 "Ewnet_parser.y"
            { ast_free(((*yyvaluep).node)); }
#line 1768 "Ewnet_parser.tab.c"
        break;

    case YYSYMBOL_lvalue: /* lvalue  */
#line 814 "Ewnet_parser.y"
            { ast_free(((*yyvaluep).node)); }
#line 1774 "Ewnet_parser.tab.c"
        break;

    case YYSYMBOL_if_stmt: /* if_stmt  */
#line 814 "Ewnet_parser.y"
            { ast_free(((*yyvaluep).node)); }
#line 1780 "Ewnet_parser.tab.c"
        break;

    case YYSYMBOL_else_opt: /* else_opt  */
#line 814 "Ewnet_parser.y"
            { ast_free(((*yyvaluep).node)); }
#line 1786 "Ewnet_parser.tab.c"
        break;

    case YYSYMBOL_while_stmt: /* while_stmt  */
#line 814 "Ewnet_parser.y"
            { ast_free(((*yyvaluep).node)); }
#line 1792 "Ewnet_parser.tab.c"
        break;

    case YYSYMBOL_io_stmt: /* io_stmt  */
#line 814 "Ewnet_parser.y"
            { ast_free(((*yyvaluep).node)); }
#line 1798 "Ewnet_parser.tab.c"
        break;

    case YYSYMBOL_expr_list: /* expr_list  */
#line 815 "Ewnet_parser.y"
            { ast_list_free(((*yyvaluep).list)); }
#line 1804 "Ewnet_parser.tab.c"
        break;

    case YYSYMBOL_expr: /* expr  */
#line 814 "Ewnet_parser.y"
            { ast_free(((*yyvaluep).node)); }
#line 1810 "Ewnet_parser.tab.c"
        break;

      default:
        break;
    }
  YY_IGNORE_MAYBE_UNINITIALIZED_END
}


/* Lookahead token kind.  */
int yychar;

/* The semantic value of the lookahead symbol.  */
YYSTYPE yylval;
/* Number of syntax errors so far.  */
int yynerrs;




/*----------.
| yyparse.  |
`----------*/

int
yyparse (void)
{
    yy_state_fast_t yystate = 0;
    /* Number of tokens to shift before error messages enabled.  */
    int yyerrstatus = 0;

    /* Refer to the stacks through separate pointers, to allow yyoverflow
       to reallocate them elsewhere.  */

    /* Their size.  */
    YYPTRDIFF_T yystacksize = YYINITDEPTH;

    /* The state stack: array, bottom, top.  */
    yy_state_t yyssa[YYINITDEPTH];
    yy_state_t *yyss = yyssa;
    yy_state_t *yyssp = yyss;

    /* The semantic value stack: array, bottom, top.  */
    YYSTYPE yyvsa[YYINITDEPTH];
    YYSTYPE *yyvs = yyvsa;
    YYSTYPE *yyvsp = yyvs;

  int yyn;
  /* The return value of yyparse.  */
  int yyresult;
  /* Lookahead symbol kind.  */
  yysymbol_kind_t yytoken = YYSYMBOL_YYEMPTY;
  /* The variables used to return semantic value and location from the
     action routines.  */
  YYSTYPE yyval;



#define YYPOPSTACK(N)   (yyvsp -= (N), yyssp -= (N))

  /* The number of symbols on the RHS of the reduced rule.
     Keep to zero when no symbol should be popped.  */
  int yylen = 0;

  YYDPRINTF ((stderr, "Starting parse\n"));

  yychar = YYEMPTY; /* Cause a token to be read.  */

  goto yysetstate;


/*------------------------------------------------------------.
| yynewstate -- push a new state, which is found in yystate.  |
`------------------------------------------------------------*/
yynewstate:
  /* In all cases, when you get here, the value and location stacks
     have just been pushed.  So pushing a state here evens the stacks.  */
  yyssp++;


/*--------------------------------------------------------------------.
| yysetstate -- set current state (the top of the stack) to yystate.  |
`--------------------------------------------------------------------*/
yysetstate:
  YYDPRINTF ((stderr, "Entering state %d\n", yystate));
  YY_ASSERT (0 <= yystate && yystate < YYNSTATES);
  YY_IGNORE_USELESS_CAST_BEGIN
  *yyssp = YY_CAST (yy_state_t, yystate);
  YY_IGNORE_USELESS_CAST_END
  YY_STACK_PRINT (yyss, yyssp);

  if (yyss + yystacksize - 1 <= yyssp)
#if !defined yyoverflow && !defined YYSTACK_RELOCATE
    YYNOMEM;
#else
    {
      /* Get the current used size of the three stacks, in elements.  */
      YYPTRDIFF_T yysize = yyssp - yyss + 1;

# if defined yyoverflow
      {
        /* Give user a chance to reallocate the stack.  Use copies of
           these so that the &'s don't force the real ones into
           memory.  */
        yy_state_t *yyss1 = yyss;
        YYSTYPE *yyvs1 = yyvs;

        /* Each stack pointer address is followed by the size of the
           data in use in that stack, in bytes.  This used to be a
           conditional around just the two extra args, but that might
           be undefined if yyoverflow is a macro.  */
        yyoverflow (YY_("memory exhausted"),
                    &yyss1, yysize * YYSIZEOF (*yyssp),
                    &yyvs1, yysize * YYSIZEOF (*yyvsp),
                    &yystacksize);
        yyss = yyss1;
        yyvs = yyvs1;
      }
# else /* defined YYSTACK_RELOCATE */
      /* Extend the stack our own way.  */
      if (YYMAXDEPTH <= yystacksize)
        YYNOMEM;
      yystacksize *= 2;
      if (YYMAXDEPTH < yystacksize)
        yystacksize = YYMAXDEPTH;

      {
        yy_state_t *yyss1 = yyss;
        union yyalloc *yyptr =
          YY_CAST (union yyalloc *,
                   YYSTACK_ALLOC (YY_CAST (YYSIZE_T, YYSTACK_BYTES (yystacksize))));
        if (! yyptr)
          YYNOMEM;
        YYSTACK_RELOCATE (yyss_alloc, yyss);
        YYSTACK_RELOCATE (yyvs_alloc, yyvs);
#  undef YYSTACK_RELOCATE
        if (yyss1 != yyssa)
          YYSTACK_FREE (yyss1);
      }
# endif

      yyssp = yyss + yysize - 1;
      yyvsp = yyvs + yysize - 1;

      YY_IGNORE_USELESS_CAST_BEGIN
      YYDPRINTF ((stderr, "Stack size increased to %ld\n",
                  YY_CAST (long, yystacksize)));
      YY_IGNORE_USELESS_CAST_END

      if (yyss + yystacksize - 1 <= yyssp)
        YYABORT;
    }
#endif /* !defined yyoverflow && !defined YYSTACK_RELOCATE */


  if (yystate == YYFINAL)
    YYACCEPT;

  goto yybackup;


/*-----------.
| yybackup.  |
`-----------*/
yybackup:
  /* Do appropriate processing given the current state.  Read a
     lookahead token if we need one and don't already have one.  */

  /* First try to decide what to do without reference to lookahead token.  */
  yyn = yypact[yystate];
  if (yypact_value_is_default (yyn))
    goto yydefault;

  /* Not known => get a lookahead token if don't already have one.  */

  /* YYCHAR is either empty, or end-of-input, or a valid lookahead.  */
  if (yychar == YYEMPTY)
    {
      YYDPRINTF ((stderr, "Reading a token\n"));
      yychar = yylex ();
    }

  if (yychar <= YYEOF)
    {
      yychar = YYEOF;
      yytoken = YYSYMBOL_YYEOF;
      YYDPRINTF ((stderr, "Now at end of input.\n"));
    }
  else if (yychar == YYerror)
    {
      /* The scanner already issued an error message, process directly
         to error recovery.  But do not keep the error token as
         lookahead, it is too special and may lead us to an endless
         loop in error recovery. */
      yychar = YYUNDEF;
      yytoken = YYSYMBOL_YYerror;
      goto yyerrlab1;
    }
  else
    {
      yytoken = YYTRANSLATE (yychar);
      YY_SYMBOL_PRINT ("Next token is", yytoken, &yylval, &yylloc);
    }

  /* If the proper action on seeing token YYTOKEN is to reduce or to
     detect an error, take that action.  */
  yyn += yytoken;
  if (yyn < 0 || YYLAST < yyn || yycheck[yyn] != yytoken)
    goto yydefault;
  yyn = yytable[yyn];
  if (yyn <= 0)
    {
      if (yytable_value_is_error (yyn))
        goto yyerrlab;
      yyn = -yyn;
      goto yyreduce;
    }

  /* Count tokens shifted since error; after three, turn off error
     status.  */
  if (yyerrstatus)
    yyerrstatus--;

  /* Shift the lookahead token.  */
  YY_SYMBOL_PRINT ("Shifting", yytoken, &yylval, &yylloc);
  yystate = yyn;
  YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
  *++yyvsp = yylval;
  YY_IGNORE_MAYBE_UNINITIALIZED_END

  /* Discard the shifted token.  */
  yychar = YYEMPTY;
  goto yynewstate;


/*-----------------------------------------------------------.
| yydefault -- do the default action for the current state.  |
`-----------------------------------------------------------*/
yydefault:
  yyn = yydefact[yystate];
  if (yyn == 0)
    goto yyerrlab;
  goto yyreduce;


/*-----------------------------.
| yyreduce -- do a reduction.  |
`-----------------------------*/
yyreduce:
  /* yyn is the number of a rule to reduce with.  */
  yylen = yyr2[yyn];

  /* If YYLEN is nonzero, implement the default value of the action:
     '$$ = $1'.

     Otherwise, the following line sets YYVAL to garbage.
     This behavior is undocumented and Bison
     users should not rely upon it.  Assigning to YYVAL
     unconditionally makes the parser a bit smaller, and it avoids a
     GCC warning that YYVAL may be used uninitialized.  */
  yyval = yyvsp[1-yylen];


  YY_REDUCE_PRINT (yyn);
  switch (yyn)
    {
  case 2: /* program: KW_EWNET ID block  */
#line 823 "Ewnet_parser.y"
      {
          AstNode *p = ast_new(NODE_PROGRAM, yylineno);
          p->name = (yyvsp[-1].sval);
          p->a = (yyvsp[0].node);
          root_program = p;
          (yyval.node) = p;
      }
#line 2086 "Ewnet_parser.tab.c"
    break;

  case 3: /* block: KW_OPEN stmt_list KW_SEAL  */
#line 834 "Ewnet_parser.y"
      {
          AstNode *b = ast_new(NODE_BLOCK, yylineno);
          b->items = (yyvsp[-1].list);
          (yyval.node) = b;
      }
#line 2096 "Ewnet_parser.tab.c"
    break;

  case 4: /* stmt_list: stmt_list stmt  */
#line 843 "Ewnet_parser.y"
      {
          (yyval.list) = ast_list_append((yyvsp[-1].list), (yyvsp[0].node));
      }
#line 2104 "Ewnet_parser.tab.c"
    break;

  case 5: /* stmt_list: %empty  */
#line 847 "Ewnet_parser.y"
      {
          (yyval.list) = ast_list_new();
      }
#line 2112 "Ewnet_parser.tab.c"
    break;

  case 6: /* stmt: decl_stmt  */
#line 853 "Ewnet_parser.y"
                  { (yyval.node) = (yyvsp[0].node); }
#line 2118 "Ewnet_parser.tab.c"
    break;

  case 7: /* stmt: assign_stmt  */
#line 854 "Ewnet_parser.y"
                  { (yyval.node) = (yyvsp[0].node); }
#line 2124 "Ewnet_parser.tab.c"
    break;

  case 8: /* stmt: if_stmt  */
#line 855 "Ewnet_parser.y"
                  { (yyval.node) = (yyvsp[0].node); }
#line 2130 "Ewnet_parser.tab.c"
    break;

  case 9: /* stmt: while_stmt  */
#line 856 "Ewnet_parser.y"
                  { (yyval.node) = (yyvsp[0].node); }
#line 2136 "Ewnet_parser.tab.c"
    break;

  case 10: /* stmt: io_stmt  */
#line 857 "Ewnet_parser.y"
                  { (yyval.node) = (yyvsp[0].node); }
#line 2142 "Ewnet_parser.tab.c"
    break;

  case 11: /* stmt: block  */
#line 858 "Ewnet_parser.y"
                  { (yyval.node) = (yyvsp[0].node); }
#line 2148 "Ewnet_parser.tab.c"
    break;

  case 12: /* stmt: error DOT  */
#line 860 "Ewnet_parser.y"
      {
          yyerrok;
          (yyval.node) = NULL;
      }
#line 2157 "Ewnet_parser.tab.c"
    break;

  case 13: /* decl_stmt: KW_CLAIM ID COLON type DOT  */
#line 868 "Ewnet_parser.y"
      {
          AstNode *d = ast_new(NODE_DECL, yylineno);
          d->name = (yyvsp[-3].sval);
          d->dtype = (EwnetType)(yyvsp[-1].tval);
          (yyval.node) = d;
      }
#line 2168 "Ewnet_parser.tab.c"
    break;

  case 14: /* decl_stmt: KW_CLAIM ID COLON type ASSIGN expr DOT  */
#line 875 "Ewnet_parser.y"
      {
          AstNode *d = ast_new(NODE_DECL, yylineno);
          d->name = (yyvsp[-5].sval);
          d->dtype = (EwnetType)(yyvsp[-3].tval);
          d->a = (yyvsp[-1].node);
          (yyval.node) = d;
      }
#line 2180 "Ewnet_parser.tab.c"
    break;

  case 15: /* decl_stmt: KW_CLAIM ID COLON type LBRACK INT_LIT RBRACK DOT  */
#line 883 "Ewnet_parser.y"
      {
          AstNode *d = ast_new(NODE_DECL_ARRAY, yylineno);
          d->name = (yyvsp[-6].sval);
          d->dtype = (EwnetType)(yyvsp[-4].tval);
          d->ival = (yyvsp[-2].ival);
          (yyval.node) = d;
      }
#line 2192 "Ewnet_parser.tab.c"
    break;

  case 16: /* type: KW_WHOLE  */
#line 893 "Ewnet_parser.y"
               { (yyval.tval) = TYPE_WHOLE; }
#line 2198 "Ewnet_parser.tab.c"
    break;

  case 17: /* type: KW_DECI  */
#line 894 "Ewnet_parser.y"
               { (yyval.tval) = TYPE_DECI; }
#line 2204 "Ewnet_parser.tab.c"
    break;

  case 18: /* type: KW_TEXT  */
#line 895 "Ewnet_parser.y"
               { (yyval.tval) = TYPE_TEXT; }
#line 2210 "Ewnet_parser.tab.c"
    break;

  case 19: /* type: KW_TRUTH  */
#line 896 "Ewnet_parser.y"
               { (yyval.tval) = TYPE_TRUTH; }
#line 2216 "Ewnet_parser.tab.c"
    break;

  case 20: /* assign_stmt: lvalue ASSIGN expr DOT  */
#line 901 "Ewnet_parser.y"
      {
          AstNode *a = ast_new(NODE_ASSIGN, yylineno);
          a->a = (yyvsp[-3].node);
          a->b = (yyvsp[-1].node);
          (yyval.node) = a;
      }
#line 2227 "Ewnet_parser.tab.c"
    break;

  case 21: /* lvalue: ID  */
#line 911 "Ewnet_parser.y"
      {
          AstNode *lv = ast_new(NODE_LVALUE, yylineno);
          lv->name = (yyvsp[0].sval);
          (yyval.node) = lv;
      }
#line 2237 "Ewnet_parser.tab.c"
    break;

  case 22: /* lvalue: ID LBRACK expr RBRACK  */
#line 917 "Ewnet_parser.y"
      {
          AstNode *lv = ast_new(NODE_LVALUE, yylineno);
          lv->name = (yyvsp[-3].sval);
          lv->a = (yyvsp[-1].node);
          (yyval.node) = lv;
      }
#line 2248 "Ewnet_parser.tab.c"
    break;

  case 23: /* if_stmt: KW_VERIFY LPAREN expr RPAREN block else_opt  */
#line 927 "Ewnet_parser.y"
      {
          AstNode *i = ast_new(NODE_IF, yylineno);
          i->a = (yyvsp[-3].node);
          i->b = (yyvsp[-1].node);
          i->c = (yyvsp[0].node);
          (yyval.node) = i;
      }
#line 2260 "Ewnet_parser.tab.c"
    break;

  case 24: /* if_stmt: KW_VERIFY LPAREN error RPAREN block else_opt  */
#line 935 "Ewnet_parser.y"
      {
          yyerrok;
          ast_free((yyvsp[-1].node));
          ast_free((yyvsp[0].node));
          (yyval.node) = NULL;
      }
#line 2271 "Ewnet_parser.tab.c"
    break;

  case 25: /* else_opt: KW_OTHERWISE block  */
#line 944 "Ewnet_parser.y"
                         { (yyval.node) = (yyvsp[0].node); }
#line 2277 "Ewnet_parser.tab.c"
    break;

  case 26: /* else_opt: %empty  */
#line 945 "Ewnet_parser.y"
                         { (yyval.node) = NULL; }
#line 2283 "Ewnet_parser.tab.c"
    break;

  case 27: /* while_stmt: KW_HOLD LPAREN expr RPAREN block  */
#line 950 "Ewnet_parser.y"
      {
          AstNode *w = ast_new(NODE_WHILE, yylineno);
          w->a = (yyvsp[-2].node);
          w->b = (yyvsp[0].node);
          (yyval.node) = w;
      }
#line 2294 "Ewnet_parser.tab.c"
    break;

  case 28: /* while_stmt: KW_HOLD LPAREN error RPAREN block  */
#line 957 "Ewnet_parser.y"
      {
          yyerrok;
          ast_free((yyvsp[0].node));
          (yyval.node) = NULL;
      }
#line 2304 "Ewnet_parser.tab.c"
    break;

  case 29: /* io_stmt: KW_HEAR lvalue DOT  */
#line 966 "Ewnet_parser.y"
      {
          AstNode *h = ast_new(NODE_HEAR, yylineno);
          h->a = (yyvsp[-1].node);
          (yyval.node) = h;
      }
#line 2314 "Ewnet_parser.tab.c"
    break;

  case 30: /* io_stmt: KW_SPEAK expr_list DOT  */
#line 972 "Ewnet_parser.y"
      {
          AstNode *s = ast_new(NODE_SPEAK, yylineno);
          s->items = (yyvsp[-1].list);
          (yyval.node) = s;
      }
#line 2324 "Ewnet_parser.tab.c"
    break;

  case 31: /* expr_list: expr_list COMMA expr  */
#line 981 "Ewnet_parser.y"
      {
          (yyval.list) = ast_list_append((yyvsp[-2].list), (yyvsp[0].node));
      }
#line 2332 "Ewnet_parser.tab.c"
    break;

  case 32: /* expr_list: expr  */
#line 985 "Ewnet_parser.y"
      {
          AstList *l = ast_list_new();
          (yyval.list) = ast_list_append(l, (yyvsp[0].node));
      }
#line 2341 "Ewnet_parser.tab.c"
    break;

  case 33: /* expr: expr OR expr  */
#line 992 "Ewnet_parser.y"
                                { (yyval.node) = make_bin(OP_OR,    (yyvsp[-2].node), (yyvsp[0].node), yylineno); }
#line 2347 "Ewnet_parser.tab.c"
    break;

  case 34: /* expr: expr AND expr  */
#line 993 "Ewnet_parser.y"
                                { (yyval.node) = make_bin(OP_AND,   (yyvsp[-2].node), (yyvsp[0].node), yylineno); }
#line 2353 "Ewnet_parser.tab.c"
    break;

  case 35: /* expr: expr EQ expr  */
#line 994 "Ewnet_parser.y"
                                { (yyval.node) = make_bin(OP_EQ,    (yyvsp[-2].node), (yyvsp[0].node), yylineno); }
#line 2359 "Ewnet_parser.tab.c"
    break;

  case 36: /* expr: expr NEQ expr  */
#line 995 "Ewnet_parser.y"
                                { (yyval.node) = make_bin(OP_NEQ,   (yyvsp[-2].node), (yyvsp[0].node), yylineno); }
#line 2365 "Ewnet_parser.tab.c"
    break;

  case 37: /* expr: expr LT expr  */
#line 996 "Ewnet_parser.y"
                                { (yyval.node) = make_bin(OP_LT,    (yyvsp[-2].node), (yyvsp[0].node), yylineno); }
#line 2371 "Ewnet_parser.tab.c"
    break;

  case 38: /* expr: expr GT expr  */
#line 997 "Ewnet_parser.y"
                                { (yyval.node) = make_bin(OP_GT,    (yyvsp[-2].node), (yyvsp[0].node), yylineno); }
#line 2377 "Ewnet_parser.tab.c"
    break;

  case 39: /* expr: expr LE expr  */
#line 998 "Ewnet_parser.y"
                                { (yyval.node) = make_bin(OP_LE,    (yyvsp[-2].node), (yyvsp[0].node), yylineno); }
#line 2383 "Ewnet_parser.tab.c"
    break;

  case 40: /* expr: expr GE expr  */
#line 999 "Ewnet_parser.y"
                                { (yyval.node) = make_bin(OP_GE,    (yyvsp[-2].node), (yyvsp[0].node), yylineno); }
#line 2389 "Ewnet_parser.tab.c"
    break;

  case 41: /* expr: expr PLUS expr  */
#line 1000 "Ewnet_parser.y"
                                { (yyval.node) = make_bin(OP_PLUS,  (yyvsp[-2].node), (yyvsp[0].node), yylineno); }
#line 2395 "Ewnet_parser.tab.c"
    break;

  case 42: /* expr: expr MINUS expr  */
#line 1001 "Ewnet_parser.y"
                                { (yyval.node) = make_bin(OP_MINUS, (yyvsp[-2].node), (yyvsp[0].node), yylineno); }
#line 2401 "Ewnet_parser.tab.c"
    break;

  case 43: /* expr: expr STAR expr  */
#line 1002 "Ewnet_parser.y"
                                { (yyval.node) = make_bin(OP_STAR,  (yyvsp[-2].node), (yyvsp[0].node), yylineno); }
#line 2407 "Ewnet_parser.tab.c"
    break;

  case 44: /* expr: expr SLASH expr  */
#line 1003 "Ewnet_parser.y"
                                { (yyval.node) = make_bin(OP_SLASH, (yyvsp[-2].node), (yyvsp[0].node), yylineno); }
#line 2413 "Ewnet_parser.tab.c"
    break;

  case 45: /* expr: expr MOD expr  */
#line 1004 "Ewnet_parser.y"
                                { (yyval.node) = make_bin(OP_MOD,   (yyvsp[-2].node), (yyvsp[0].node), yylineno); }
#line 2419 "Ewnet_parser.tab.c"
    break;

  case 46: /* expr: NOT expr  */
#line 1005 "Ewnet_parser.y"
                                { (yyval.node) = make_un(OP_NOT,    (yyvsp[0].node),     yylineno); }
#line 2425 "Ewnet_parser.tab.c"
    break;

  case 47: /* expr: MINUS expr  */
#line 1006 "Ewnet_parser.y"
                                { (yyval.node) = make_un(OP_NEG,    (yyvsp[0].node),     yylineno); }
#line 2431 "Ewnet_parser.tab.c"
    break;

  case 48: /* expr: INT_LIT  */
#line 1008 "Ewnet_parser.y"
      {
          AstNode *n = ast_new(NODE_INT, yylineno);
          n->ival = (yyvsp[0].ival);
          (yyval.node) = n;
      }
#line 2441 "Ewnet_parser.tab.c"
    break;

  case 49: /* expr: DECI_LIT  */
#line 1014 "Ewnet_parser.y"
      {
          AstNode *n = ast_new(NODE_DECI, yylineno);
          n->dval = (yyvsp[0].dval);
          (yyval.node) = n;
      }
#line 2451 "Ewnet_parser.tab.c"
    break;

  case 50: /* expr: TEXT_LIT  */
#line 1020 "Ewnet_parser.y"
      {
          AstNode *n = ast_new(NODE_TEXT, yylineno);
          n->name = (yyvsp[0].sval);
          (yyval.node) = n;
      }
#line 2461 "Ewnet_parser.tab.c"
    break;

  case 51: /* expr: KW_FACT  */
#line 1026 "Ewnet_parser.y"
      {
          AstNode *n = ast_new(NODE_TRUTH, yylineno);
          n->bval = 1;
          (yyval.node) = n;
      }
#line 2471 "Ewnet_parser.tab.c"
    break;

  case 52: /* expr: KW_MYTH  */
#line 1032 "Ewnet_parser.y"
      {
          AstNode *n = ast_new(NODE_TRUTH, yylineno);
          n->bval = 0;
          (yyval.node) = n;
      }
#line 2481 "Ewnet_parser.tab.c"
    break;

  case 53: /* expr: lvalue  */
#line 1037 "Ewnet_parser.y"
                                { (yyval.node) = (yyvsp[0].node); }
#line 2487 "Ewnet_parser.tab.c"
    break;

  case 54: /* expr: LPAREN expr RPAREN  */
#line 1038 "Ewnet_parser.y"
                                { (yyval.node) = (yyvsp[-1].node); }
#line 2493 "Ewnet_parser.tab.c"
    break;


#line 2497 "Ewnet_parser.tab.c"

      default: break;
    }
  /* User semantic actions sometimes alter yychar, and that requires
     that yytoken be updated with the new translation.  We take the
     approach of translating immediately before every use of yytoken.
     One alternative is translating here after every semantic action,
     but that translation would be missed if the semantic action invokes
     YYABORT, YYACCEPT, or YYERROR immediately after altering yychar or
     if it invokes YYBACKUP.  In the case of YYABORT or YYACCEPT, an
     incorrect destructor might then be invoked immediately.  In the
     case of YYERROR or YYBACKUP, subsequent parser actions might lead
     to an incorrect destructor call or verbose syntax error message
     before the lookahead is translated.  */
  YY_SYMBOL_PRINT ("-> $$ =", YY_CAST (yysymbol_kind_t, yyr1[yyn]), &yyval, &yyloc);

  YYPOPSTACK (yylen);
  yylen = 0;

  *++yyvsp = yyval;

  /* Now 'shift' the result of the reduction.  Determine what state
     that goes to, based on the state we popped back to and the rule
     number reduced by.  */
  {
    const int yylhs = yyr1[yyn] - YYNTOKENS;
    const int yyi = yypgoto[yylhs] + *yyssp;
    yystate = (0 <= yyi && yyi <= YYLAST && yycheck[yyi] == *yyssp
               ? yytable[yyi]
               : yydefgoto[yylhs]);
  }

  goto yynewstate;


/*--------------------------------------.
| yyerrlab -- here on detecting error.  |
`--------------------------------------*/
yyerrlab:
  /* Make sure we have latest lookahead translation.  See comments at
     user semantic actions for why this is necessary.  */
  yytoken = yychar == YYEMPTY ? YYSYMBOL_YYEMPTY : YYTRANSLATE (yychar);
  /* If not already recovering from an error, report this error.  */
  if (!yyerrstatus)
    {
      ++yynerrs;
      yyerror (YY_("syntax error"));
    }

  if (yyerrstatus == 3)
    {
      /* If just tried and failed to reuse lookahead token after an
         error, discard it.  */

      if (yychar <= YYEOF)
        {
          /* Return failure if at end of input.  */
          if (yychar == YYEOF)
            YYABORT;
        }
      else
        {
          yydestruct ("Error: discarding",
                      yytoken, &yylval);
          yychar = YYEMPTY;
        }
    }

  /* Else will try to reuse lookahead token after shifting the error
     token.  */
  goto yyerrlab1;


/*---------------------------------------------------.
| yyerrorlab -- error raised explicitly by YYERROR.  |
`---------------------------------------------------*/
yyerrorlab:
  /* Pacify compilers when the user code never invokes YYERROR and the
     label yyerrorlab therefore never appears in user code.  */
  if (0)
    YYERROR;
  ++yynerrs;

  /* Do not reclaim the symbols of the rule whose action triggered
     this YYERROR.  */
  YYPOPSTACK (yylen);
  yylen = 0;
  YY_STACK_PRINT (yyss, yyssp);
  yystate = *yyssp;
  goto yyerrlab1;


/*-------------------------------------------------------------.
| yyerrlab1 -- common code for both syntax error and YYERROR.  |
`-------------------------------------------------------------*/
yyerrlab1:
  yyerrstatus = 3;      /* Each real token shifted decrements this.  */

  /* Pop stack until we find a state that shifts the error token.  */
  for (;;)
    {
      yyn = yypact[yystate];
      if (!yypact_value_is_default (yyn))
        {
          yyn += YYSYMBOL_YYerror;
          if (0 <= yyn && yyn <= YYLAST && yycheck[yyn] == YYSYMBOL_YYerror)
            {
              yyn = yytable[yyn];
              if (0 < yyn)
                break;
            }
        }

      /* Pop the current state because it cannot handle the error token.  */
      if (yyssp == yyss)
        YYABORT;


      yydestruct ("Error: popping",
                  YY_ACCESSING_SYMBOL (yystate), yyvsp);
      YYPOPSTACK (1);
      yystate = *yyssp;
      YY_STACK_PRINT (yyss, yyssp);
    }

  YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
  *++yyvsp = yylval;
  YY_IGNORE_MAYBE_UNINITIALIZED_END


  /* Shift the error token.  */
  YY_SYMBOL_PRINT ("Shifting", YY_ACCESSING_SYMBOL (yyn), yyvsp, yylsp);

  yystate = yyn;
  goto yynewstate;


/*-------------------------------------.
| yyacceptlab -- YYACCEPT comes here.  |
`-------------------------------------*/
yyacceptlab:
  yyresult = 0;
  goto yyreturnlab;


/*-----------------------------------.
| yyabortlab -- YYABORT comes here.  |
`-----------------------------------*/
yyabortlab:
  yyresult = 1;
  goto yyreturnlab;


/*-----------------------------------------------------------.
| yyexhaustedlab -- YYNOMEM (memory exhaustion) comes here.  |
`-----------------------------------------------------------*/
yyexhaustedlab:
  yyerror (YY_("memory exhausted"));
  yyresult = 2;
  goto yyreturnlab;


/*----------------------------------------------------------.
| yyreturnlab -- parsing is finished, clean up and return.  |
`----------------------------------------------------------*/
yyreturnlab:
  if (yychar != YYEMPTY)
    {
      /* Make sure we have latest lookahead translation.  See comments at
         user semantic actions for why this is necessary.  */
      yytoken = YYTRANSLATE (yychar);
      yydestruct ("Cleanup: discarding lookahead",
                  yytoken, &yylval);
    }
  /* Do not reclaim the symbols of the rule whose action triggered
     this YYABORT or YYACCEPT.  */
  YYPOPSTACK (yylen);
  YY_STACK_PRINT (yyss, yyssp);
  while (yyssp != yyss)
    {
      yydestruct ("Cleanup: popping",
                  YY_ACCESSING_SYMBOL (+*yyssp), yyvsp);
      YYPOPSTACK (1);
    }
#ifndef yyoverflow
  if (yyss != yyssa)
    YYSTACK_FREE (yyss);
#endif

  return yyresult;
}

#line 1041 "Ewnet_parser.y"


void yyerror(const char *msg) {
    ewnet_syntax_errors++;
    if (yytext && yytext[0] != '\0') {
        fprintf(stderr, "Syntax Error (line %d): %s (near '%s')\n", yylineno, msg, yytext);
    } else {
        fprintf(stderr, "Syntax Error (line %d): %s (near end of file)\n", yylineno, msg);
    }
}

int main(int argc, char **argv) {
    if (argc > 1) {
        yyin = fopen(argv[1], "r");
        if (!yyin) {
            perror(argv[1]);
            return 1;
        }
    }

    int parse_status = yyparse();

    if (argc > 1 && yyin) {
        fclose(yyin);
        yyin = NULL;
    }

    if (parse_status == 0 && ewnet_syntax_errors == 0 && ewnet_lex_errors == 0) {
        printf("Parsing successful\n");
        int exec_status = exec_program(root_program);
        ast_free(root_program);
        root_program = NULL;
        return exec_status;
    }

    fprintf(stderr, "Compilation failed: %d lexical error(s), %d syntax error(s).\n",
            ewnet_lex_errors, ewnet_syntax_errors);
    ast_free(root_program);
    root_program = NULL;
    return 1;
}
