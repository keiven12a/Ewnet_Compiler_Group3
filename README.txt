============================================================
EWNET PROGRAMMING LANGUAGE - COMPILER DESIGN PROJECT
============================================================

Language Name: Ewnet
Group Name: Group - 3

Group Members & IDs:
  1. Kibrealem Gebretnsae - ugr/188315/16
  2. Kokob Haylay - ugr/188347/16
  3. Tesfay Nguse - ugr/188737/16
  4. Awet Teklay - ugr/187896/16
  5. Yeabsra Shimels - ugr/188803/16

------------------------------------------------------------
EXACT BUILD COMMANDS
------------------------------------------------------------
bison -d Ewnet_parser.y
flex Ewnet_scanner.l
gcc Ewnet_parser.tab.c lex.yy.c -o ewnet_compiler -lm

Optional standalone scanner test:
flex Ewnet_scanner.l
gcc -DSTANDALONE_SCANNER lex.yy.c -o test_scanner
./test_scanner Ewnet_input.txt

------------------------------------------------------------
HOW TO RUN
------------------------------------------------------------
Run with redirected input:
  ./ewnet_compiler < Ewnet_input.txt

Run with a filename argument (allows stdin to feed 'hear'):
  ./ewnet_compiler Ewnet_input.txt

Test lexical & syntax error reporting:
  ./ewnet_compiler < Ewnet_error.txt

Notes on Ewnet_input.txt:
  Ewnet_input.txt executes a 'hold' loop 3 times reading an integer
  adjustment via 'hear bonus.' (e.g., enter: 1 2 3). When passed as
  a filename argument, pipe sample input via stdin:
    printf "1\n2\n3\n" | ./ewnet_compiler Ewnet_input.txt

------------------------------------------------------------
KNOWN LIMITS & NOTES
------------------------------------------------------------
1. Grammar Conflicts:
   0 shift/reduce and 0 reduce/reduce conflicts (verified with
   GNU Bison 3.8.2; 0 warnings with Flex 2.6.4 and GCC 13.1.0 -Wall)
   using explicit Bison precedence (%left/%right) and mandatory
   'open ... seal' blocks.
2. Arrays:
   Only 1D arrays with fixed positive compile-time size (INT_LIT)
   are supported. No multidimensional, dynamic, or sliced arrays.
3. Functions & Scope:
   No user-defined functions, procedures, parameters, recursion, or
   return statements. Single top-level 'ewnet <ID> open ... seal'
   program with block-level lexical scoping.
4. Control Flow:
   Only 'verify'/'otherwise' (if/else) and 'hold' (while) are
   supported. No 'for', 'do-while', 'switch', 'break', 'continue',
   or 'else if' shorthand (use 'otherwise open verify ... seal').
5. Operators & Literals:
   - Assignment '<-' is statement-level only (no chaining).
   - '+' is numeric only (no string concatenation or indexing).
   - '%' is supported on 'whole' (integer) operands only.
   - Decimal literals require digits on both sides (e.g., 0.5).
   - Only single-line comments (':: ...') are supported.
6. Input ('hear'):
   Reading into 'text' consumes a single whitespace-delimited token
   (up to 1023 characters), not a full line with spaces.
7. Execution Model:
   Executes programs via an AST tree-walking interpreter immediately
   after parsing succeeds; no IR/assembly/object code backend.
8. Type & Bounds Checking:
   Type compatibility, division/modulo by zero, and array bounds
   are checked during AST execution (not a separate static pass),
   so untaken 'verify'/'otherwise' branches are not checked unless
   executed.
9. File Inputs:
   Ewnet_input.txt contains 'hear' statements, so piping it with
   './ewnet_compiler < Ewnet_input.txt' parses the program from stdin
   and leaves stdin at EOF during execution; pass the filename as
   an argument ('./ewnet_compiler Ewnet_input.txt') when supplying
   runtime inputs for 'hear'.
