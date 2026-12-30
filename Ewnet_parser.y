%code requires {
    struct AstNode;
    struct AstList;
}

%{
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
%}

%union {
    long long       ival;
    double          dval;
    char           *sval;
    int             tval;
    struct AstNode *node;
    struct AstList *list;
}

/* Scope, declaration, type, control-flow, I/O, and boolean keywords */
%token KW_EWNET KW_OPEN KW_SEAL
%token KW_CLAIM KW_WHOLE KW_DECI KW_TEXT KW_TRUTH
%token KW_VERIFY KW_OTHERWISE KW_HOLD KW_HEAR KW_SPEAK
%token KW_FACT KW_MYTH

/* Identifiers and literals */
%token <sval> ID TEXT_LIT
%token <ival> INT_LIT
%token <dval> DECI_LIT

/* Operators */
%token ASSIGN
%token PLUS MINUS STAR SLASH MOD
%token EQ NEQ LE GE LT GT
%token AND OR NOT

/* Delimiters */
%token COLON DOT COMMA LPAREN RPAREN LBRACK RBRACK

/* Explicit operator precedence and associativity (lowest to highest) */
%left  OR
%left  AND
%left  EQ NEQ
%left  LT GT LE GE
%left  PLUS MINUS
%left  STAR SLASH MOD
%precedence NOT UMINUS

/* Non-terminal semantic value types */
%type <node> program block stmt decl_stmt assign_stmt if_stmt else_opt while_stmt io_stmt lvalue expr
%type <list> stmt_list expr_list
%type <tval> type

/* Clean up heap strings discarded during error recovery */
%destructor { free($$); } ID TEXT_LIT
%destructor { ast_free($$); } block stmt decl_stmt assign_stmt if_stmt else_opt while_stmt io_stmt lvalue expr
%destructor { ast_list_free($$); } stmt_list expr_list

%start program

%%

program
    : KW_EWNET ID block
      {
          AstNode *p = ast_new(NODE_PROGRAM, yylineno);
          p->name = $2;
          p->a = $3;
          root_program = p;
          $$ = p;
      }
    ;

block
    : KW_OPEN stmt_list KW_SEAL
      {
          AstNode *b = ast_new(NODE_BLOCK, yylineno);
          b->items = $2;
          $$ = b;
      }
    ;

stmt_list
    : stmt_list stmt
      {
          $$ = ast_list_append($1, $2);
      }
    | %empty
      {
          $$ = ast_list_new();
      }
    ;

stmt
    : decl_stmt   { $$ = $1; }
    | assign_stmt { $$ = $1; }
    | if_stmt     { $$ = $1; }
    | while_stmt  { $$ = $1; }
    | io_stmt     { $$ = $1; }
    | block       { $$ = $1; }
    | error DOT
      {
          yyerrok;
          $$ = NULL;
      }
    ;

decl_stmt
    : KW_CLAIM ID COLON type DOT
      {
          AstNode *d = ast_new(NODE_DECL, yylineno);
          d->name = $2;
          d->dtype = (EwnetType)$4;
          $$ = d;
      }
    | KW_CLAIM ID COLON type ASSIGN expr DOT
      {
          AstNode *d = ast_new(NODE_DECL, yylineno);
          d->name = $2;
          d->dtype = (EwnetType)$4;
          d->a = $6;
          $$ = d;
      }
    | KW_CLAIM ID COLON type LBRACK INT_LIT RBRACK DOT
      {
          AstNode *d = ast_new(NODE_DECL_ARRAY, yylineno);
          d->name = $2;
          d->dtype = (EwnetType)$4;
          d->ival = $6;
          $$ = d;
      }
    ;

type
    : KW_WHOLE { $$ = TYPE_WHOLE; }
    | KW_DECI  { $$ = TYPE_DECI; }
    | KW_TEXT  { $$ = TYPE_TEXT; }
    | KW_TRUTH { $$ = TYPE_TRUTH; }
    ;

assign_stmt
    : lvalue ASSIGN expr DOT
      {
          AstNode *a = ast_new(NODE_ASSIGN, yylineno);
          a->a = $1;
          a->b = $3;
          $$ = a;
      }
    ;

lvalue
    : ID
      {
          AstNode *lv = ast_new(NODE_LVALUE, yylineno);
          lv->name = $1;
          $$ = lv;
      }
    | ID LBRACK expr RBRACK
      {
          AstNode *lv = ast_new(NODE_LVALUE, yylineno);
          lv->name = $1;
          lv->a = $3;
          $$ = lv;
      }
    ;

if_stmt
    : KW_VERIFY LPAREN expr RPAREN block else_opt
      {
          AstNode *i = ast_new(NODE_IF, yylineno);
          i->a = $3;
          i->b = $5;
          i->c = $6;
          $$ = i;
      }
    | KW_VERIFY LPAREN error RPAREN block else_opt
      {
          yyerrok;
          ast_free($5);
          ast_free($6);
          $$ = NULL;
      }
    ;

else_opt
    : KW_OTHERWISE block { $$ = $2; }
    | %empty             { $$ = NULL; }
    ;

while_stmt
    : KW_HOLD LPAREN expr RPAREN block
      {
          AstNode *w = ast_new(NODE_WHILE, yylineno);
          w->a = $3;
          w->b = $5;
          $$ = w;
      }
    | KW_HOLD LPAREN error RPAREN block
      {
          yyerrok;
          ast_free($5);
          $$ = NULL;
      }
    ;

io_stmt
    : KW_HEAR lvalue DOT
      {
          AstNode *h = ast_new(NODE_HEAR, yylineno);
          h->a = $2;
          $$ = h;
      }
    | KW_SPEAK expr_list DOT
      {
          AstNode *s = ast_new(NODE_SPEAK, yylineno);
          s->items = $2;
          $$ = s;
      }
    ;

expr_list
    : expr_list COMMA expr
      {
          $$ = ast_list_append($1, $3);
      }
    | expr
      {
          AstList *l = ast_list_new();
          $$ = ast_list_append(l, $1);
      }
    ;

expr
    : expr OR expr              { $$ = make_bin(OP_OR,    $1, $3, yylineno); }
    | expr AND expr             { $$ = make_bin(OP_AND,   $1, $3, yylineno); }
    | expr EQ expr              { $$ = make_bin(OP_EQ,    $1, $3, yylineno); }
    | expr NEQ expr             { $$ = make_bin(OP_NEQ,   $1, $3, yylineno); }
    | expr LT expr              { $$ = make_bin(OP_LT,    $1, $3, yylineno); }
    | expr GT expr              { $$ = make_bin(OP_GT,    $1, $3, yylineno); }
    | expr LE expr              { $$ = make_bin(OP_LE,    $1, $3, yylineno); }
    | expr GE expr              { $$ = make_bin(OP_GE,    $1, $3, yylineno); }
    | expr PLUS expr            { $$ = make_bin(OP_PLUS,  $1, $3, yylineno); }
    | expr MINUS expr           { $$ = make_bin(OP_MINUS, $1, $3, yylineno); }
    | expr STAR expr            { $$ = make_bin(OP_STAR,  $1, $3, yylineno); }
    | expr SLASH expr           { $$ = make_bin(OP_SLASH, $1, $3, yylineno); }
    | expr MOD expr             { $$ = make_bin(OP_MOD,   $1, $3, yylineno); }
    | NOT expr                  { $$ = make_un(OP_NOT,    $2,     yylineno); }
    | MINUS expr %prec UMINUS   { $$ = make_un(OP_NEG,    $2,     yylineno); }
    | INT_LIT
      {
          AstNode *n = ast_new(NODE_INT, yylineno);
          n->ival = $1;
          $$ = n;
      }
    | DECI_LIT
      {
          AstNode *n = ast_new(NODE_DECI, yylineno);
          n->dval = $1;
          $$ = n;
      }
    | TEXT_LIT
      {
          AstNode *n = ast_new(NODE_TEXT, yylineno);
          n->name = $1;
          $$ = n;
      }
    | KW_FACT
      {
          AstNode *n = ast_new(NODE_TRUTH, yylineno);
          n->bval = 1;
          $$ = n;
      }
    | KW_MYTH
      {
          AstNode *n = ast_new(NODE_TRUTH, yylineno);
          n->bval = 0;
          $$ = n;
      }
    | lvalue                    { $$ = $1; }
    | LPAREN expr RPAREN        { $$ = $2; }
    ;

%%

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
