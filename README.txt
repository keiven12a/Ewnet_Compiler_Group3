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
1. PROJECT OVERVIEW
------------------------------------------------------------

Ewnet is an original programming language developed for the
Compiler Design course project.

This project implements a compiler front end using:

  - Flex for lexical analysis (scanner).
  - GNU Bison for syntax analysis (parser).
  - GCC for compiling the generated C source files.

The compiler recognizes Ewnet programs, checks their lexical
and grammatical structure, constructs an Abstract Syntax Tree
(AST), and interprets valid programs.

The language supports variable declarations and assignments,
multiple data types, expressions, arrays, conditional
statements, loops, input/output, comments, and nested blocks.

------------------------------------------------------------
2. EXACT BUILD COMMANDS
------------------------------------------------------------

Run the following commands from the project directory:

1. Generate the Bison parser:

   bison -d Ewnet_parser.y

2. Generate the Flex scanner:

   flex Ewnet_scanner.l

3. Compile the generated C files:

   gcc Ewnet_parser.tab.c lex.yy.c -o ewnet_compiler -lm

The commands generate:

  - Ewnet_parser.tab.c
  - Ewnet_parser.tab.h
  - lex.yy.c
  - ewnet_compiler

Optional standalone scanner test:

   flex Ewnet_scanner.l
   gcc -DSTANDALONE_SCANNER lex.yy.c -o test_scanner
   ./test_scanner Ewnet_input.txt

------------------------------------------------------------
3. HOW TO RUN
------------------------------------------------------------

Run the compiler with a program file:

   ./ewnet_compiler Ewnet_input.txt

This allows the compiler to read the Ewnet program from the
specified file while standard input remains available for
runtime input using the 'hear' statement.

The sample program contains a 'hold' loop that reads three
integer adjustments using:

   hear bonus.

For the sample execution, provide the runtime values:

   1
   2
   3

Alternatively, use a pipeline:

   printf "1\n2\n3\n" | ./ewnet_compiler Ewnet_input.txt

Test lexical and syntax error reporting:

   ./ewnet_compiler Ewnet_error.txt

Note:
Do not use the following command for the sample program when
you need to provide runtime input to 'hear':

   ./ewnet_compiler < Ewnet_input.txt

In this form, standard input is consumed as the program source,
leaving no runtime input for the 'hear' statements.

------------------------------------------------------------
4. PROJECT FILES
------------------------------------------------------------

Ewnet_spec.pdf
   Language specification, including tokens, regular
   expressions, syntax, precedence, and an example.

Ewnet_scanner.l
   Flex source file containing lexical rules and token
   recognition.

lex.yy.c
   Generated C source file for the lexical scanner.

Ewnet_parser.y
   Bison source file containing grammar rules, precedence,
   semantic actions, and AST construction.

Ewnet_parser.tab.c
   Generated C source file for the syntax parser.

Ewnet_parser.tab.h
   Generated parser header containing token definitions.

Ewnet_input.txt
   Valid sample Ewnet program demonstrating the language
   constructs and features.

Ewnet_error.txt
   Sample program containing one lexical error and one
   syntax error for error-reporting tests.

Ewnet_output.txt
   Recorded sample output for the valid and erroneous
   program tests.

------------------------------------------------------------
5. LANGUAGE FEATURES
------------------------------------------------------------

Data types:
   - whole  : Integer
   - deci   : Decimal
   - text   : String
   - truth  : Boolean

Language constructs:
   - Variable declarations and assignments.
   - Numeric and string literals.
   - One-dimensional arrays.
   - Arithmetic operators.
   - Relational operators.
   - Logical operators.
   - Operator precedence and parentheses.
   - Single-line comments.
   - Conditional statements: verify / otherwise.
   - While loops: hold.
   - Input: hear.
   - Output: speak.
   - Nested blocks using open and seal.
   - Boolean values: fact and myth.

------------------------------------------------------------
6. KNOWN LIMITS & NOTES
------------------------------------------------------------

1. Grammar and Tool Versions:

   The grammar was checked using GNU Bison 3.8.2 with
   -Wall, with no warnings or reported grammar conflicts.

   The scanner was generated using Flex 2.6.4.

   The project environment uses GCC 16.2.0.

2. Arrays:

   Only one-dimensional arrays with fixed positive
   compile-time sizes (integer literals) are supported.

   Multidimensional, dynamic, and sliced arrays are not
   supported.

3. Functions and Scope:

   User-defined functions, procedures, parameters,
   recursion, and return statements are not supported.

   A program has one top-level structure:

      ewnet <ID> open ... seal

   Block-level lexical scoping is supported.

4. Control Flow:

   Supported:
      - verify / otherwise (if / else)
      - hold (while loop)

   Not supported:
      - for loops
      - do-while loops
      - switch statements
      - break and continue
      - else-if shorthand

   Nested conditionals can be written using
   'otherwise open verify ... seal'.

5. Operators and Literals:

   - Assignment operator '<-' is statement-level only;
     assignment chaining is not supported.
   - '+' supports numeric addition only, not string
     concatenation.
   - '%' is supported only for whole (integer) operands.
   - Decimal literals require digits on both sides
     of the decimal point (example: 0.5).
   - Only single-line comments using '::' are supported.

6. Input (hear):

   Reading into a text variable consumes one
   whitespace-delimited token, up to 1023 characters.
   It does not read an entire line containing spaces.

7. Execution Model:

   The compiler constructs an Abstract Syntax Tree (AST)
   and executes it using a tree-walking interpreter after
   successful parsing.

   It does not generate intermediate representation,
   assembly code, or object code as a separate backend.

8. Type and Bounds Checking:

   Type compatibility, division or modulo by zero, and
   array bounds are checked during AST execution rather
   than in a separate static semantic-analysis pass.

   Consequently, checks inside branches that are not
   executed may not be performed.

9. File Input and Runtime Input:

   Ewnet_input.txt contains 'hear' statements.

   When the compiler is invoked with a filename argument,
   the filename supplies the Ewnet source program, while
   standard input supplies runtime values for 'hear'.

   When standard input is redirected from the program
   file, it is consumed as source code. Therefore, the
   filename-argument method should be used when the
   program requires runtime input.

------------------------------------------------------------
7. VERIFIED DEVELOPMENT ENVIRONMENT
------------------------------------------------------------

Operating System: Windows
Shell: PowerShell
Flex: 2.6.4
GNU Bison: 3.8.2
GCC: 16.2.0 (MSYS2 UCRT64)

============================================================
END OF README
============================================================
