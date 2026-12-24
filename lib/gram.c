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
#define YYPURE 1

/* Push parsers.  */
#define YYPUSH 0

/* Pull parsers.  */
#define YYPULL 1


/* Substitute the variable and function names.  */
#define yyparse         syckparse
#define yylex           sycklex
#define yyerror         syckerror
#define yydebug         syckdebug
#define yynerrs         sycknerrs

/* First part of user prologue.  */
#line 15 "gram.y"


#include "syck.h"

void apply_seq_in_map( SyckParser *parser, SyckNode *n );

/* A node has one anchor only, and an alias none. Since YAML 1.1 */
#define CHECK_ANCHOR(name, node) \
        if ( (node)->anchor != NULL && syck_parser_version_ge( (SyckParser *)parser, 1, 1 ) ) \
        { \
            syck_free_name( name ); \
            syckerror( (SyckParser *)parser, "syntax error" ); \
            YYABORT; \
        }

#define NULL_NODE(parser, node) \
        SyckNode *node = syck_new_str( "", scalar_plain ); \
        if ( ((SyckParser *)parser)->taguri_expansion == 1 ) \
        { \
            node->type_id = syck_taguri( YAML_DOMAIN, "null", 4 ); \
        } \
        else \
        { \
            node->type_id = syck_strndup( "null", 4 ); \
        }

#line 103 "gram.c"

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

#include "gram.h"
/* Symbol kind.  */
enum yysymbol_kind_t
{
  YYSYMBOL_YYEMPTY = -2,
  YYSYMBOL_YYEOF = 0,                      /* "end of file"  */
  YYSYMBOL_YYerror = 1,                    /* error  */
  YYSYMBOL_YYUNDEF = 2,                    /* "invalid token"  */
  YYSYMBOL_YAML_ANCHOR = 3,                /* YAML_ANCHOR  */
  YYSYMBOL_YAML_ALIAS = 4,                 /* YAML_ALIAS  */
  YYSYMBOL_YAML_TRANSFER = 5,              /* YAML_TRANSFER  */
  YYSYMBOL_YAML_TAGURI = 6,                /* YAML_TAGURI  */
  YYSYMBOL_YAML_ITRANSFER = 7,             /* YAML_ITRANSFER  */
  YYSYMBOL_YAML_VERSION_DIR = 8,           /* YAML_VERSION_DIR  */
  YYSYMBOL_YAML_WORD = 9,                  /* YAML_WORD  */
  YYSYMBOL_YAML_PLAIN = 10,                /* YAML_PLAIN  */
  YYSYMBOL_YAML_BLOCK = 11,                /* YAML_BLOCK  */
  YYSYMBOL_YAML_DOCSEP = 12,               /* YAML_DOCSEP  */
  YYSYMBOL_YAML_IOPEN = 13,                /* YAML_IOPEN  */
  YYSYMBOL_YAML_INDENT = 14,               /* YAML_INDENT  */
  YYSYMBOL_YAML_IEND = 15,                 /* YAML_IEND  */
  YYSYMBOL_16_ = 16,                       /* '-'  */
  YYSYMBOL_17_ = 17,                       /* ':'  */
  YYSYMBOL_18_ = 18,                       /* '['  */
  YYSYMBOL_19_ = 19,                       /* ']'  */
  YYSYMBOL_20_ = 20,                       /* '{'  */
  YYSYMBOL_21_ = 21,                       /* '}'  */
  YYSYMBOL_22_ = 22,                       /* ','  */
  YYSYMBOL_23_ = 23,                       /* '?'  */
  YYSYMBOL_YYACCEPT = 24,                  /* $accept  */
  YYSYMBOL_doc = 25,                       /* doc  */
  YYSYMBOL_atoms = 26,                     /* atoms  */
  YYSYMBOL_ind_rep = 27,                   /* ind_rep  */
  YYSYMBOL_atom_or_empty = 28,             /* atom_or_empty  */
  YYSYMBOL_empty = 29,                     /* empty  */
  YYSYMBOL_indent_open = 30,               /* indent_open  */
  YYSYMBOL_indent_end = 31,                /* indent_end  */
  YYSYMBOL_indent_sep = 32,                /* indent_sep  */
  YYSYMBOL_indent_flex_end = 33,           /* indent_flex_end  */
  YYSYMBOL_word_rep = 34,                  /* word_rep  */
  YYSYMBOL_struct_rep = 35,                /* struct_rep  */
  YYSYMBOL_implicit_seq = 36,              /* implicit_seq  */
  YYSYMBOL_basic_seq = 37,                 /* basic_seq  */
  YYSYMBOL_top_imp_seq = 38,               /* top_imp_seq  */
  YYSYMBOL_in_implicit_seq = 39,           /* in_implicit_seq  */
  YYSYMBOL_inline_seq = 40,                /* inline_seq  */
  YYSYMBOL_in_inline_seq = 41,             /* in_inline_seq  */
  YYSYMBOL_inline_seq_atom = 42,           /* inline_seq_atom  */
  YYSYMBOL_implicit_map = 43,              /* implicit_map  */
  YYSYMBOL_top_imp_map = 44,               /* top_imp_map  */
  YYSYMBOL_complex_key = 45,               /* complex_key  */
  YYSYMBOL_empty_key = 46,                 /* empty_key  */
  YYSYMBOL_flow_key = 47,                  /* flow_key  */
  YYSYMBOL_complex_value = 48,             /* complex_value  */
  YYSYMBOL_complex_mapping = 49,           /* complex_mapping  */
  YYSYMBOL_in_implicit_map = 50,           /* in_implicit_map  */
  YYSYMBOL_basic_mapping = 51,             /* basic_mapping  */
  YYSYMBOL_flow_pair = 52,                 /* flow_pair  */
  YYSYMBOL_inline_map = 53,                /* inline_map  */
  YYSYMBOL_in_inline_map = 54,             /* in_inline_map  */
  YYSYMBOL_inline_map_atom = 55            /* inline_map_atom  */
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
typedef yytype_uint8 yy_state_t;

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
#define YYFINAL  63
/* YYLAST -- Last index in YYTABLE.  */
#define YYLAST   661

/* YYNTOKENS -- Number of terminals.  */
#define YYNTOKENS  24
/* YYNNTS -- Number of nonterminals.  */
#define YYNNTS  32
/* YYNRULES -- Number of rules.  */
#define YYNRULES  105
/* YYNSTATES -- Number of states.  */
#define YYNSTATES  161

/* YYMAXUTOK -- Last valid token kind.  */
#define YYMAXUTOK   270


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
       2,     2,     2,     2,    22,    16,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,    17,     2,
       2,     2,     2,    23,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,    18,     2,    19,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,    20,     2,    21,     2,     2,     2,     2,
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
      15
};

#if YYDEBUG
/* YYRLINE[YYN] -- Source line where rule number YYN was defined.  */
static const yytype_int16 yyrline[] =
{
       0,    68,    68,    74,    78,    83,    92,    98,    99,   102,
     103,   108,   113,   122,   128,   129,   132,   137,   141,   151,
     156,   161,   175,   176,   179,   182,   185,   186,   194,   199,
     204,   214,   219,   227,   240,   241,   251,   252,   253,   254,
     255,   261,   265,   271,   277,   282,   287,   292,   297,   301,
     307,   311,   316,   325,   330,   335,   342,   346,   353,   354,
     365,   370,   377,   382,   387,   392,   397,   401,   407,   408,
     412,   413,   417,   422,   428,   434,   441,   445,   450,   458,
     459,   460,   464,   469,   476,   486,   493,   500,   510,   511,
     523,   531,   540,   546,   555,   556,   560,   566,   575,   585,
     590,   595,   602,   603,   612,   618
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
  "\"end of file\"", "error", "\"invalid token\"", "YAML_ANCHOR",
  "YAML_ALIAS", "YAML_TRANSFER", "YAML_TAGURI", "YAML_ITRANSFER",
  "YAML_VERSION_DIR", "YAML_WORD", "YAML_PLAIN", "YAML_BLOCK",
  "YAML_DOCSEP", "YAML_IOPEN", "YAML_INDENT", "YAML_IEND", "'-'", "':'",
  "'['", "']'", "'{'", "'}'", "','", "'?'", "$accept", "doc", "atoms",
  "ind_rep", "atom_or_empty", "empty", "indent_open", "indent_end",
  "indent_sep", "indent_flex_end", "word_rep", "struct_rep",
  "implicit_seq", "basic_seq", "top_imp_seq", "in_implicit_seq",
  "inline_seq", "in_inline_seq", "inline_seq_atom", "implicit_map",
  "top_imp_map", "complex_key", "empty_key", "flow_key", "complex_value",
  "complex_mapping", "in_implicit_map", "basic_mapping", "flow_pair",
  "inline_map", "in_inline_map", "inline_map_atom", YY_NULLPTR
};

static const char *
yysymbol_name (yysymbol_kind_t yysymbol)
{
  return yytname[yysymbol];
}
#endif

#define YYPACT_NINF (-106)

#define yypact_value_is_default(Yyn) \
  ((Yyn) == YYPACT_NINF)

#define YYTABLE_NINF (-81)

#define yytable_value_is_error(Yyn) \
  0

/* YYPACT[STATE-NUM] -- Index in YYTABLE of the portion describing
   STATE-NUM.  */
static const yytype_int16 yypact[] =
{
     481,   571,  -106,   571,   571,   637,    -3,  -106,  -106,  -106,
     589,  -106,   376,   397,    15,  -106,  -106,   334,  -106,  -106,
    -106,  -106,  -106,  -106,  -106,  -106,  -106,  -106,  -106,  -106,
    -106,  -106,  -106,  -106,   637,   637,   637,   637,   285,  -106,
     589,   589,   589,   589,   648,  -106,  -106,  -106,   355,   589,
    -106,   571,     4,    11,  -106,    26,  -106,  -106,  -106,     4,
    -106,    18,  -106,  -106,   553,   553,   553,  -106,   589,   589,
     589,    27,    27,  -106,    17,    34,    33,    17,    35,  -106,
    -106,  -106,    34,    42,    27,  -106,  -106,  -106,  -106,   648,
     648,   648,  -106,   625,   499,   517,   535,   166,    17,  -106,
       4,  -106,   589,  -106,   418,   589,  -106,   439,  -106,   460,
    -106,  -106,  -106,   460,  -106,  -106,  -106,   460,  -106,  -106,
    -106,  -106,  -106,  -106,    43,  -106,    27,  -106,  -106,  -106,
    -106,  -106,    53,  -106,   589,  -106,   460,  -106,  -106,  -106,
    -106,  -106,  -106,  -106,   607,   607,   607,  -106,    65,  -106,
      65,  -106,    65,    65,    65,    65,  -106,  -106,  -106,  -106,
    -106
};

/* YYDEFACT[STATE-NUM] -- Default reduction number in state STATE-NUM.
   Performed when YYTABLE does not specify something else to do.  Zero
   means the default is an error.  */
static const yytype_int8 yydefact[] =
{
       6,    72,    32,    73,    74,    75,     0,    33,    34,    36,
      17,    22,     0,     0,     0,     2,     8,     0,     7,     9,
      37,    38,    39,     3,    40,    12,    31,    76,    10,    28,
      77,    11,    29,    78,     0,     0,     0,     0,     0,    30,
      17,    17,    17,    17,    17,    14,     4,    15,    17,    17,
      55,    97,    58,     0,    56,     0,    94,    59,   101,   104,
     105,     0,   102,     1,    72,    73,    74,    23,    17,    17,
      17,     0,    68,    50,     0,     0,    38,     0,     0,    70,
      71,    88,     0,    40,     0,     5,    21,    19,    20,    17,
      17,    17,    18,    17,    17,    17,    17,    17,     0,    98,
      96,    95,    17,    53,     0,    17,    99,     0,    25,     0,
      49,    67,    81,     0,    45,    63,    82,     0,    47,    65,
      83,    43,    84,    87,    86,    26,     0,    13,    35,    24,
      41,    42,    52,    60,    17,    61,    91,    16,    92,    54,
      57,    93,   100,   103,    72,    73,    74,    68,    48,    79,
      66,    80,    44,    62,    46,    64,    27,    51,    85,    89,
      90
};

/* YYPGOTO[NTERM-NUM].  */
static const yytype_int16 yypgoto[] =
{
    -106,  -106,    16,   213,    13,   239,     0,   -14,   168,   -69,
      91,  -106,  -106,  -105,   -40,   -95,   102,  -106,   -24,  -106,
     -19,  -106,     7,    95,   -52,   -51,   -39,    36,    -7,   157,
    -106,   -21
};

/* YYDEFGOTO[NTERM-NUM].  */
static const yytype_uint8 yydefgoto[] =
{
       0,    14,    45,    16,   122,    47,    48,   130,   126,   128,
      18,    19,    20,    73,    74,    75,    21,    53,    54,    22,
      77,    78,    79,    80,   123,    81,    82,    56,    57,    24,
      61,    62
};

/* YYTABLE[YYPACT[STATE-NUM]] -- What to do in state STATE-NUM.  If
   positive, shift that token.  If negative, reduce the rule whose
   number is the opposite.  If YYTABLE_NINF, syntax error.  */
static const yytype_int16 yytable[] =
{
      17,    17,   127,    17,    17,    38,    60,    23,    27,    40,
      30,    33,    17,    17,   148,    63,    15,    17,   152,    55,
      55,   102,   154,    46,   110,   114,   118,   157,    52,    59,
     103,   159,   129,   104,    38,    38,    38,    38,    38,   106,
     107,   108,   125,   105,    93,   111,   115,   119,   108,   129,
     -79,    17,   134,    85,   110,   114,   118,   156,    55,   -80,
     -69,   131,    99,   133,    17,    17,    17,   100,   135,    68,
     150,    27,    30,    33,   153,   111,   115,   119,   155,   108,
     140,   121,   158,   124,   137,   160,   143,   101,     0,    93,
      93,    93,    26,    93,    29,    32,    39,    93,     0,     0,
      60,    27,    30,    33,    17,     0,     0,    17,    72,    38,
       0,    55,     0,    38,    55,   138,     0,    38,   141,    76,
      52,     0,     0,    59,     0,    26,    29,    32,    39,    84,
       0,     0,    26,    29,    32,    39,    38,     0,     0,    72,
       0,     0,     0,     0,    38,    38,    38,     0,     0,     0,
      76,    27,    30,    33,     0,    26,    29,    32,     0,   112,
     116,   120,     0,     0,     0,     0,    76,    76,    76,    89,
       2,    90,    91,    44,    83,     7,     8,     0,     0,    11,
      26,    29,    32,   -75,    84,    26,    29,    32,    39,   112,
     116,   120,     0,     0,     0,     0,    76,    76,    76,     0,
     147,     0,     0,     0,   147,    83,     0,     0,   147,     0,
       0,   149,     0,     0,    25,   149,    28,    31,     0,   149,
       0,    83,    83,    83,     0,     0,     0,   147,     0,     0,
      71,     0,   109,   113,   117,    26,    29,    32,   149,   112,
     116,   120,     0,   132,     0,     0,   149,   149,   149,     0,
     136,    83,    83,    83,    25,    28,    31,     0,     0,     0,
       0,    71,   109,   113,   117,     0,   151,     0,     0,     0,
     151,     0,     0,     0,   151,     0,     0,    25,    28,    31,
      86,    87,    88,    92,     0,     0,     0,    98,    34,     2,
      35,    36,    37,   151,     7,     8,     0,     0,    11,    67,
       0,   151,   151,   151,     0,     0,     0,    25,    28,    31,
       0,     0,     0,     0,     0,     0,   132,     0,   136,     0,
     132,   136,   132,   136,     0,     0,     0,     0,    86,    87,
      88,     0,    98,    86,    87,    88,    92,    64,     2,    65,
      66,     5,     0,     7,     8,     9,     0,    11,    67,     0,
      68,    69,    12,     0,    13,     0,     0,    70,    94,     2,
      95,    96,    97,     0,     7,     8,     9,     0,    11,    67,
       0,    68,    69,    12,     0,    13,     0,     0,    70,     1,
       2,     3,     4,     5,     0,     7,     8,     9,     0,    11,
       0,     0,     0,    49,    12,    50,    13,     0,     0,    51,
       1,     2,     3,     4,     5,     0,     7,     8,     9,     0,
      11,     0,     0,     0,    49,    12,     0,    13,    58,     0,
      51,     1,     2,     3,     4,     5,     0,     7,     8,     9,
       0,    11,     0,     0,     0,    49,    12,   139,    13,     0,
       0,    51,     1,     2,     3,     4,     5,     0,     7,     8,
       9,     0,    11,     0,     0,     0,    49,    12,     0,    13,
     142,     0,    51,   144,     2,   145,   146,     5,     0,     7,
       8,     0,     0,    11,     0,     0,    68,    69,    12,     0,
      13,     0,     0,    70,     1,     2,     3,     4,     5,     6,
       7,     8,     9,    10,    11,     0,     0,     0,     0,    12,
       0,    13,    94,     2,    95,    96,    97,     0,     7,     8,
       9,     0,    11,   108,     0,     0,   -72,    12,     0,    13,
      94,     2,    95,    96,    97,     0,     7,     8,     9,     0,
      11,   108,     0,     0,   -73,    12,     0,    13,    94,     2,
      95,    96,    97,     0,     7,     8,     9,     0,    11,   108,
       0,     0,   -74,    12,     0,    13,    64,     2,    65,    66,
       5,     0,     7,     8,     9,     0,    11,   108,     0,     0,
       0,    12,     0,    13,     1,     2,     3,     4,     5,     0,
       7,     8,     9,     0,    11,     0,     0,     0,     0,    12,
       0,    13,    41,     2,    42,    43,    44,     0,     7,     8,
       9,     0,    11,     0,     0,     0,     0,    12,     0,    13,
     144,     2,   145,   146,     5,     0,     7,     8,     0,     0,
      11,     0,     0,     0,     0,    12,     0,    13,    89,     2,
      90,    91,    44,     0,     7,     8,     0,     0,    11,    67,
      34,     2,    35,    36,    37,     0,     7,     8,     0,     0,
      11,    89,     2,    90,    91,    44,     0,     7,     8,     0,
       0,    11
};

static const yytype_int16 yycheck[] =
{
       0,     1,    71,     3,     4,     5,    13,     0,     1,    12,
       3,     4,    12,    13,   109,     0,     0,    17,   113,    12,
      13,    17,   117,    10,    64,    65,    66,   132,    12,    13,
      19,   136,    15,    22,    34,    35,    36,    37,    38,    21,
      22,    14,    15,    17,    44,    64,    65,    66,    14,    15,
      17,    51,    17,    40,    94,    95,    96,   126,    51,    17,
      17,    75,    49,    77,    64,    65,    66,    51,    82,    16,
     109,    64,    65,    66,   113,    94,    95,    96,   117,    14,
     104,    68,   134,    70,    98,   136,   107,    51,    -1,    89,
      90,    91,     1,    93,     3,     4,     5,    97,    -1,    -1,
     107,    94,    95,    96,   104,    -1,    -1,   107,    17,   109,
      -1,   104,    -1,   113,   107,   102,    -1,   117,   105,    17,
     104,    -1,    -1,   107,    -1,    34,    35,    36,    37,    38,
      -1,    -1,    41,    42,    43,    44,   136,    -1,    -1,    48,
      -1,    -1,    -1,    -1,   144,   145,   146,    -1,    -1,    -1,
      48,   144,   145,   146,    -1,    64,    65,    66,    -1,    64,
      65,    66,    -1,    -1,    -1,    -1,    64,    65,    66,     3,
       4,     5,     6,     7,    17,     9,    10,    -1,    -1,    13,
      89,    90,    91,    17,    93,    94,    95,    96,    97,    94,
      95,    96,    -1,    -1,    -1,    -1,    94,    95,    96,    -1,
     109,    -1,    -1,    -1,   113,    48,    -1,    -1,   117,    -1,
      -1,   109,    -1,    -1,     1,   113,     3,     4,    -1,   117,
      -1,    64,    65,    66,    -1,    -1,    -1,   136,    -1,    -1,
      17,    -1,    64,    65,    66,   144,   145,   146,   136,   144,
     145,   146,    -1,    75,    -1,    -1,   144,   145,   146,    -1,
      82,    94,    95,    96,    41,    42,    43,    -1,    -1,    -1,
      -1,    48,    94,    95,    96,    -1,   109,    -1,    -1,    -1,
     113,    -1,    -1,    -1,   117,    -1,    -1,    64,    65,    66,
      41,    42,    43,    44,    -1,    -1,    -1,    48,     3,     4,
       5,     6,     7,   136,     9,    10,    -1,    -1,    13,    14,
      -1,   144,   145,   146,    -1,    -1,    -1,    94,    95,    96,
      -1,    -1,    -1,    -1,    -1,    -1,   148,    -1,   150,    -1,
     152,   153,   154,   155,    -1,    -1,    -1,    -1,    89,    90,
      91,    -1,    93,    94,    95,    96,    97,     3,     4,     5,
       6,     7,    -1,     9,    10,    11,    -1,    13,    14,    -1,
      16,    17,    18,    -1,    20,    -1,    -1,    23,     3,     4,
       5,     6,     7,    -1,     9,    10,    11,    -1,    13,    14,
      -1,    16,    17,    18,    -1,    20,    -1,    -1,    23,     3,
       4,     5,     6,     7,    -1,     9,    10,    11,    -1,    13,
      -1,    -1,    -1,    17,    18,    19,    20,    -1,    -1,    23,
       3,     4,     5,     6,     7,    -1,     9,    10,    11,    -1,
      13,    -1,    -1,    -1,    17,    18,    -1,    20,    21,    -1,
      23,     3,     4,     5,     6,     7,    -1,     9,    10,    11,
      -1,    13,    -1,    -1,    -1,    17,    18,    19,    20,    -1,
      -1,    23,     3,     4,     5,     6,     7,    -1,     9,    10,
      11,    -1,    13,    -1,    -1,    -1,    17,    18,    -1,    20,
      21,    -1,    23,     3,     4,     5,     6,     7,    -1,     9,
      10,    -1,    -1,    13,    -1,    -1,    16,    17,    18,    -1,
      20,    -1,    -1,    23,     3,     4,     5,     6,     7,     8,
       9,    10,    11,    12,    13,    -1,    -1,    -1,    -1,    18,
      -1,    20,     3,     4,     5,     6,     7,    -1,     9,    10,
      11,    -1,    13,    14,    -1,    -1,    17,    18,    -1,    20,
       3,     4,     5,     6,     7,    -1,     9,    10,    11,    -1,
      13,    14,    -1,    -1,    17,    18,    -1,    20,     3,     4,
       5,     6,     7,    -1,     9,    10,    11,    -1,    13,    14,
      -1,    -1,    17,    18,    -1,    20,     3,     4,     5,     6,
       7,    -1,     9,    10,    11,    -1,    13,    14,    -1,    -1,
      -1,    18,    -1,    20,     3,     4,     5,     6,     7,    -1,
       9,    10,    11,    -1,    13,    -1,    -1,    -1,    -1,    18,
      -1,    20,     3,     4,     5,     6,     7,    -1,     9,    10,
      11,    -1,    13,    -1,    -1,    -1,    -1,    18,    -1,    20,
       3,     4,     5,     6,     7,    -1,     9,    10,    -1,    -1,
      13,    -1,    -1,    -1,    -1,    18,    -1,    20,     3,     4,
       5,     6,     7,    -1,     9,    10,    -1,    -1,    13,    14,
       3,     4,     5,     6,     7,    -1,     9,    10,    -1,    -1,
      13,     3,     4,     5,     6,     7,    -1,     9,    10,    -1,
      -1,    13
};

/* YYSTOS[STATE-NUM] -- The symbol kind of the accessing symbol of
   state STATE-NUM.  */
static const yytype_int8 yystos[] =
{
       0,     3,     4,     5,     6,     7,     8,     9,    10,    11,
      12,    13,    18,    20,    25,    26,    27,    30,    34,    35,
      36,    40,    43,    46,    53,    27,    34,    46,    27,    34,
      46,    27,    34,    46,     3,     5,     6,     7,    30,    34,
      12,     3,     5,     6,     7,    26,    28,    29,    30,    17,
      19,    23,    26,    41,    42,    46,    51,    52,    21,    26,
      52,    54,    55,     0,     3,     5,     6,    14,    16,    17,
      23,    27,    34,    37,    38,    39,    40,    44,    45,    46,
      47,    49,    50,    53,    34,    28,    29,    29,    29,     3,
       5,     6,    29,    30,     3,     5,     6,     7,    29,    28,
      26,    51,    17,    19,    22,    17,    21,    22,    14,    32,
      38,    44,    47,    32,    38,    44,    47,    32,    38,    44,
      47,    28,    28,    48,    28,    15,    32,    33,    33,    15,
      31,    31,    32,    31,    17,    31,    32,    31,    28,    19,
      42,    28,    21,    55,     3,     5,     6,    34,    39,    40,
      50,    53,    39,    50,    39,    50,    33,    37,    48,    37,
      49
};

/* YYR1[RULE-NUM] -- Symbol kind of the left-hand side of rule RULE-NUM.  */
static const yytype_int8 yyr1[] =
{
       0,    24,    25,    25,    25,    25,    25,    26,    26,    27,
      27,    27,    27,    27,    28,    28,    29,    29,    29,    29,
      29,    29,    30,    30,    31,    32,    33,    33,    34,    34,
      34,    34,    34,    34,    34,    34,    35,    35,    35,    35,
      35,    36,    36,    37,    38,    38,    38,    38,    38,    38,
      39,    39,    39,    40,    40,    40,    41,    41,    42,    42,
      43,    43,    44,    44,    44,    44,    44,    44,    45,    45,
      45,    45,    46,    46,    46,    46,    46,    46,    46,    47,
      47,    47,    47,    47,    48,    49,    49,    49,    50,    50,
      50,    50,    51,    51,    52,    52,    52,    52,    52,    53,
      53,    53,    54,    54,    55,    55
};

/* YYR2[RULE-NUM] -- Number of symbols on the right-hand side of rule RULE-NUM.  */
static const yytype_int8 yyr2[] =
{
       0,     2,     1,     1,     2,     3,     0,     1,     1,     1,
       2,     2,     2,     3,     1,     1,     3,     0,     2,     2,
       2,     2,     1,     2,     1,     1,     1,     2,     2,     2,
       2,     2,     1,     1,     1,     3,     1,     1,     1,     1,
       1,     3,     3,     2,     3,     2,     3,     2,     3,     2,
       1,     3,     2,     3,     4,     2,     1,     3,     1,     1,
       3,     3,     3,     2,     3,     2,     3,     2,     1,     2,
       1,     1,     1,     1,     1,     1,     2,     2,     2,     1,
       1,     2,     2,     2,     1,     3,     2,     2,     1,     3,
       3,     2,     3,     3,     1,     2,     2,     1,     2,     3,
       4,     2,     1,     3,     1,     1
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
        yyerror (parser, YY_("syntax error: cannot back up")); \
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
                  Kind, Value, parser); \
      YYFPRINTF (stderr, "\n");                                           \
    }                                                                     \
} while (0)


/*-----------------------------------.
| Print this symbol's value on YYO.  |
`-----------------------------------*/

static void
yy_symbol_value_print (FILE *yyo,
                       yysymbol_kind_t yykind, YYSTYPE const * const yyvaluep, void* parser)
{
  FILE *yyoutput = yyo;
  YY_USE (yyoutput);
  YY_USE (parser);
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
                 yysymbol_kind_t yykind, YYSTYPE const * const yyvaluep, void* parser)
{
  YYFPRINTF (yyo, "%s %s (",
             yykind < YYNTOKENS ? "token" : "nterm", yysymbol_name (yykind));

  yy_symbol_value_print (yyo, yykind, yyvaluep, parser);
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
                 int yyrule, void* parser)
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
                       &yyvsp[(yyi + 1) - (yynrhs)], parser);
      YYFPRINTF (stderr, "\n");
    }
}

# define YY_REDUCE_PRINT(Rule)          \
do {                                    \
  if (yydebug)                          \
    yy_reduce_print (yyssp, yyvsp, Rule, parser); \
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
            yysymbol_kind_t yykind, YYSTYPE *yyvaluep, void* parser)
{
  YY_USE (yyvaluep);
  YY_USE (parser);
  if (!yymsg)
    yymsg = "Deleting";
  YY_SYMBOL_PRINT (yymsg, yykind, yyvaluep, yylocationp);

  YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
  switch (yykind)
    {
    case YYSYMBOL_YAML_ANCHOR: /* YAML_ANCHOR  */
#line 64 "gram.y"
            { syck_free_name(((*yyvaluep).name)); ((*yyvaluep).name) = NULL; }
#line 1101 "gram.c"
        break;

    case YYSYMBOL_YAML_ALIAS: /* YAML_ALIAS  */
#line 64 "gram.y"
            { syck_free_name(((*yyvaluep).name)); ((*yyvaluep).name) = NULL; }
#line 1107 "gram.c"
        break;

    case YYSYMBOL_YAML_TRANSFER: /* YAML_TRANSFER  */
#line 64 "gram.y"
            { syck_free_name(((*yyvaluep).name)); ((*yyvaluep).name) = NULL; }
#line 1113 "gram.c"
        break;

    case YYSYMBOL_YAML_TAGURI: /* YAML_TAGURI  */
#line 64 "gram.y"
            { syck_free_name(((*yyvaluep).name)); ((*yyvaluep).name) = NULL; }
#line 1119 "gram.c"
        break;

    case YYSYMBOL_YAML_ITRANSFER: /* YAML_ITRANSFER  */
#line 64 "gram.y"
            { syck_free_name(((*yyvaluep).name)); ((*yyvaluep).name) = NULL; }
#line 1125 "gram.c"
        break;

    case YYSYMBOL_YAML_VERSION_DIR: /* YAML_VERSION_DIR  */
#line 64 "gram.y"
            { syck_free_name(((*yyvaluep).name)); ((*yyvaluep).name) = NULL; }
#line 1131 "gram.c"
        break;

    case YYSYMBOL_YAML_WORD: /* YAML_WORD  */
#line 62 "gram.y"
            { syck_safe_free_node((SyckParser *)parser, &((*yyvaluep).nodeData)); }
#line 1137 "gram.c"
        break;

    case YYSYMBOL_YAML_PLAIN: /* YAML_PLAIN  */
#line 62 "gram.y"
            { syck_safe_free_node((SyckParser *)parser, &((*yyvaluep).nodeData)); }
#line 1143 "gram.c"
        break;

    case YYSYMBOL_YAML_BLOCK: /* YAML_BLOCK  */
#line 62 "gram.y"
            { syck_safe_free_node((SyckParser *)parser, &((*yyvaluep).nodeData)); }
#line 1149 "gram.c"
        break;

    case YYSYMBOL_atoms: /* atoms  */
#line 62 "gram.y"
            { syck_safe_free_node((SyckParser *)parser, &((*yyvaluep).nodeData)); }
#line 1155 "gram.c"
        break;

    case YYSYMBOL_ind_rep: /* ind_rep  */
#line 62 "gram.y"
            { syck_safe_free_node((SyckParser *)parser, &((*yyvaluep).nodeData)); }
#line 1161 "gram.c"
        break;

    case YYSYMBOL_atom_or_empty: /* atom_or_empty  */
#line 62 "gram.y"
            { syck_safe_free_node((SyckParser *)parser, &((*yyvaluep).nodeData)); }
#line 1167 "gram.c"
        break;

    case YYSYMBOL_empty: /* empty  */
#line 62 "gram.y"
            { syck_safe_free_node((SyckParser *)parser, &((*yyvaluep).nodeData)); }
#line 1173 "gram.c"
        break;

    case YYSYMBOL_word_rep: /* word_rep  */
#line 62 "gram.y"
            { syck_safe_free_node((SyckParser *)parser, &((*yyvaluep).nodeData)); }
#line 1179 "gram.c"
        break;

    case YYSYMBOL_struct_rep: /* struct_rep  */
#line 62 "gram.y"
            { syck_safe_free_node((SyckParser *)parser, &((*yyvaluep).nodeData)); }
#line 1185 "gram.c"
        break;

    case YYSYMBOL_implicit_seq: /* implicit_seq  */
#line 62 "gram.y"
            { syck_safe_free_node((SyckParser *)parser, &((*yyvaluep).nodeData)); }
#line 1191 "gram.c"
        break;

    case YYSYMBOL_basic_seq: /* basic_seq  */
#line 63 "gram.y"
            { if (((*yyvaluep).nodeId)) syck_safe_free_node((SyckParser *)parser, (SyckNode**)&((*yyvaluep).nodeId)); }
#line 1197 "gram.c"
        break;

    case YYSYMBOL_top_imp_seq: /* top_imp_seq  */
#line 62 "gram.y"
            { syck_safe_free_node((SyckParser *)parser, &((*yyvaluep).nodeData)); }
#line 1203 "gram.c"
        break;

    case YYSYMBOL_in_implicit_seq: /* in_implicit_seq  */
#line 62 "gram.y"
            { syck_safe_free_node((SyckParser *)parser, &((*yyvaluep).nodeData)); }
#line 1209 "gram.c"
        break;

    case YYSYMBOL_inline_seq: /* inline_seq  */
#line 62 "gram.y"
            { syck_safe_free_node((SyckParser *)parser, &((*yyvaluep).nodeData)); }
#line 1215 "gram.c"
        break;

    case YYSYMBOL_in_inline_seq: /* in_inline_seq  */
#line 62 "gram.y"
            { syck_safe_free_node((SyckParser *)parser, &((*yyvaluep).nodeData)); }
#line 1221 "gram.c"
        break;

    case YYSYMBOL_inline_seq_atom: /* inline_seq_atom  */
#line 62 "gram.y"
            { syck_safe_free_node((SyckParser *)parser, &((*yyvaluep).nodeData)); }
#line 1227 "gram.c"
        break;

    case YYSYMBOL_implicit_map: /* implicit_map  */
#line 62 "gram.y"
            { syck_safe_free_node((SyckParser *)parser, &((*yyvaluep).nodeData)); }
#line 1233 "gram.c"
        break;

    case YYSYMBOL_top_imp_map: /* top_imp_map  */
#line 62 "gram.y"
            { syck_safe_free_node((SyckParser *)parser, &((*yyvaluep).nodeData)); }
#line 1239 "gram.c"
        break;

    case YYSYMBOL_complex_key: /* complex_key  */
#line 62 "gram.y"
            { syck_safe_free_node((SyckParser *)parser, &((*yyvaluep).nodeData)); }
#line 1245 "gram.c"
        break;

    case YYSYMBOL_empty_key: /* empty_key  */
#line 62 "gram.y"
            { syck_safe_free_node((SyckParser *)parser, &((*yyvaluep).nodeData)); }
#line 1251 "gram.c"
        break;

    case YYSYMBOL_flow_key: /* flow_key  */
#line 62 "gram.y"
            { syck_safe_free_node((SyckParser *)parser, &((*yyvaluep).nodeData)); }
#line 1257 "gram.c"
        break;

    case YYSYMBOL_complex_value: /* complex_value  */
#line 62 "gram.y"
            { syck_safe_free_node((SyckParser *)parser, &((*yyvaluep).nodeData)); }
#line 1263 "gram.c"
        break;

    case YYSYMBOL_complex_mapping: /* complex_mapping  */
#line 62 "gram.y"
            { syck_safe_free_node((SyckParser *)parser, &((*yyvaluep).nodeData)); }
#line 1269 "gram.c"
        break;

    case YYSYMBOL_in_implicit_map: /* in_implicit_map  */
#line 62 "gram.y"
            { syck_safe_free_node((SyckParser *)parser, &((*yyvaluep).nodeData)); }
#line 1275 "gram.c"
        break;

    case YYSYMBOL_basic_mapping: /* basic_mapping  */
#line 62 "gram.y"
            { syck_safe_free_node((SyckParser *)parser, &((*yyvaluep).nodeData)); }
#line 1281 "gram.c"
        break;

    case YYSYMBOL_flow_pair: /* flow_pair  */
#line 62 "gram.y"
            { syck_safe_free_node((SyckParser *)parser, &((*yyvaluep).nodeData)); }
#line 1287 "gram.c"
        break;

    case YYSYMBOL_inline_map: /* inline_map  */
#line 62 "gram.y"
            { syck_safe_free_node((SyckParser *)parser, &((*yyvaluep).nodeData)); }
#line 1293 "gram.c"
        break;

    case YYSYMBOL_in_inline_map: /* in_inline_map  */
#line 62 "gram.y"
            { syck_safe_free_node((SyckParser *)parser, &((*yyvaluep).nodeData)); }
#line 1299 "gram.c"
        break;

    case YYSYMBOL_inline_map_atom: /* inline_map_atom  */
#line 62 "gram.y"
            { syck_safe_free_node((SyckParser *)parser, &((*yyvaluep).nodeData)); }
#line 1305 "gram.c"
        break;

      default:
        break;
    }
  YY_IGNORE_MAYBE_UNINITIALIZED_END
}






/*----------.
| yyparse.  |
`----------*/

int
yyparse (void* parser)
{
/* Lookahead token kind.  */
int yychar;


/* The semantic value of the lookahead symbol.  */
/* Default value used for initialization, for pacifying older GCCs
   or non-GCC compilers.  */
YY_INITIAL_VALUE (static YYSTYPE yyval_default;)
YYSTYPE yylval YY_INITIAL_VALUE (= yyval_default);

    /* Number of syntax errors so far.  */
    int yynerrs YY_ATTRIBUTE_UNUSED = 0;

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
      yychar = yylex (&yylval, parser);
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
  case 2: /* doc: atoms  */
#line 69 "gram.y"
        {
           ((SyckParser *)parser)->root = syck_hdlr_add_node( (SyckParser *)parser, (yyvsp[0].nodeData) );
           YYDPRINTF ((stderr, "root=%lu (%d)\n", ((SyckParser *)parser)->root, __LINE__));
        }
#line 1584 "gram.c"
    break;

  case 3: /* doc: empty_key  */
#line 75 "gram.y"
        {
           ((SyckParser *)parser)->root = syck_hdlr_add_node( (SyckParser *)parser, (yyvsp[0].nodeData) );
        }
#line 1592 "gram.c"
    break;

  case 4: /* doc: YAML_DOCSEP atom_or_empty  */
#line 79 "gram.y"
        {
           ((SyckParser *)parser)->root = syck_hdlr_add_node( (SyckParser *)parser, (yyvsp[0].nodeData) );
           YYDPRINTF ((stderr, "root=%lu (%d)\n", ((SyckParser *)parser)->root, __LINE__));
        }
#line 1601 "gram.c"
    break;

  case 5: /* doc: YAML_VERSION_DIR YAML_DOCSEP atom_or_empty  */
#line 84 "gram.y"
        {
           /* the lexer did set the version of the %YAML directive */
           YYDPRINTF ((stderr,"YAML_VERSION_DIR %s\n", (yyvsp[-2].name)));
           syck_free_name((yyvsp[-2].name));
           ((SyckParser *)parser)->root = syck_hdlr_add_node( (SyckParser *)parser, (yyvsp[0].nodeData) );
           YYDPRINTF ((stderr, "root=%lu (%d)\n", ((SyckParser *)parser)->root, __LINE__));
        }
#line 1613 "gram.c"
    break;

  case 6: /* doc: %empty  */
#line 92 "gram.y"
        {
           ((SyckParser *)parser)->eof = 1;
           YYDPRINTF ((stderr, "eof=1\n"));
        }
#line 1622 "gram.c"
    break;

  case 10: /* ind_rep: YAML_TRANSFER ind_rep  */
#line 104 "gram.y"
        {
            syck_add_transfer( (yyvsp[-1].name), (yyvsp[0].nodeData), ((SyckParser *)parser)->taguri_expansion );
            (yyval.nodeData) = (yyvsp[0].nodeData);
        }
#line 1631 "gram.c"
    break;

  case 11: /* ind_rep: YAML_TAGURI ind_rep  */
#line 109 "gram.y"
        {
            syck_add_transfer( (yyvsp[-1].name), (yyvsp[0].nodeData), 0 );
            (yyval.nodeData) = (yyvsp[0].nodeData);
        }
#line 1640 "gram.c"
    break;

  case 12: /* ind_rep: YAML_ANCHOR ind_rep  */
#line 114 "gram.y"
        {
           /*
            * _Anchors_: The language binding must keep a separate symbol table
            * for anchors.  The actual ID in the symbol table is returned to the
            * higher nodes, though.
            */
           (yyval.nodeData) = syck_hdlr_add_anchor( (SyckParser *)parser, (yyvsp[-1].name), (yyvsp[0].nodeData) );
        }
#line 1653 "gram.c"
    break;

  case 13: /* ind_rep: indent_open ind_rep indent_flex_end  */
#line 123 "gram.y"
        {
           (yyval.nodeData) = (yyvsp[-1].nodeData);
        }
#line 1661 "gram.c"
    break;

  case 16: /* empty: indent_open empty indent_end  */
#line 133 "gram.y"
                {
                    (yyval.nodeData) = (yyvsp[-1].nodeData);
                }
#line 1669 "gram.c"
    break;

  case 17: /* empty: %empty  */
#line 137 "gram.y"
                {
                    NULL_NODE( parser, n );
                    (yyval.nodeData) = n;
                }
#line 1678 "gram.c"
    break;

  case 18: /* empty: YAML_ITRANSFER empty  */
#line 142 "gram.y"
                {
                   if ( ((SyckParser *)parser)->implicit_typing == 1 )
                   {
                      (void)(yyvsp[-1].name);
                      try_tag_implicit( (SyckParser *)parser, (yyvsp[0].nodeData) );
                   }
                   syck_set_nonspecific_tag( (SyckParser *)parser, (yyvsp[0].nodeData) );
                   (yyval.nodeData) = (yyvsp[0].nodeData);
                }
#line 1692 "gram.c"
    break;

  case 19: /* empty: YAML_TRANSFER empty  */
#line 152 "gram.y"
                {
                    syck_add_transfer( (yyvsp[-1].name), (yyvsp[0].nodeData), ((SyckParser *)parser)->taguri_expansion );
                    (yyval.nodeData) = (yyvsp[0].nodeData);
                }
#line 1701 "gram.c"
    break;

  case 20: /* empty: YAML_TAGURI empty  */
#line 157 "gram.y"
                {
                    syck_add_transfer( (yyvsp[-1].name), (yyvsp[0].nodeData), 0 );
                    (yyval.nodeData) = (yyvsp[0].nodeData);
                }
#line 1710 "gram.c"
    break;

  case 21: /* empty: YAML_ANCHOR empty  */
#line 162 "gram.y"
                {
                   /*
                    * _Anchors_: The language binding must keep a separate symbol table
                    * for anchors.  The actual ID in the symbol table is returned to the
                    * higher nodes, though.
                    */
                   (yyval.nodeData) = syck_hdlr_add_anchor( (SyckParser *)parser, (yyvsp[-1].name), (yyvsp[0].nodeData) );
                }
#line 1723 "gram.c"
    break;

  case 28: /* word_rep: YAML_TRANSFER word_rep  */
#line 195 "gram.y"
            {
               syck_add_transfer( (yyvsp[-1].name), (yyvsp[0].nodeData), ((SyckParser *)parser)->taguri_expansion );
               (yyval.nodeData) = (yyvsp[0].nodeData);
            }
#line 1732 "gram.c"
    break;

  case 29: /* word_rep: YAML_TAGURI word_rep  */
#line 200 "gram.y"
            {
               syck_add_transfer( (yyvsp[-1].name), (yyvsp[0].nodeData), 0 );
               (yyval.nodeData) = (yyvsp[0].nodeData);
            }
#line 1741 "gram.c"
    break;

  case 30: /* word_rep: YAML_ITRANSFER word_rep  */
#line 205 "gram.y"
            {
               (void)(yyvsp[-1].name);
               if ( ((SyckParser *)parser)->implicit_typing == 1 )
               {
                  try_tag_implicit( (SyckParser *)parser, (yyvsp[0].nodeData) );
               }
               syck_set_nonspecific_tag( (SyckParser *)parser, (yyvsp[0].nodeData) );
               (yyval.nodeData) = (yyvsp[0].nodeData);
            }
#line 1755 "gram.c"
    break;

  case 31: /* word_rep: YAML_ANCHOR word_rep  */
#line 215 "gram.y"
            {
               CHECK_ANCHOR( (yyvsp[-1].name), (yyvsp[0].nodeData) );
               (yyval.nodeData) = syck_hdlr_add_anchor( (SyckParser *)parser, (yyvsp[-1].name), (yyvsp[0].nodeData) );
            }
#line 1764 "gram.c"
    break;

  case 32: /* word_rep: YAML_ALIAS  */
#line 220 "gram.y"
            {
               /*
                * _Aliases_: The anchor symbol table is scanned for the anchor name.
                * The anchor's ID in the language's symbol table is returned.
                */
               (yyval.nodeData) = syck_hdlr_get_anchor( (SyckParser *)parser, (yyvsp[0].name) );
            }
#line 1776 "gram.c"
    break;

  case 33: /* word_rep: YAML_WORD  */
#line 228 "gram.y"
            {
               SyckNode *n = (yyvsp[0].nodeData);
               if ( ((SyckParser *)parser)->taguri_expansion == 1 )
               {
                   n->type_id = syck_taguri( YAML_DOMAIN, "str", 3 );
               }
               else
               {
                   n->type_id = syck_strndup( "str", 3 );
               }
               (yyval.nodeData) = n;
            }
#line 1793 "gram.c"
    break;

  case 35: /* word_rep: indent_open word_rep indent_flex_end  */
#line 242 "gram.y"
            {
               (yyval.nodeData) = (yyvsp[-1].nodeData);
            }
#line 1801 "gram.c"
    break;

  case 41: /* implicit_seq: indent_open top_imp_seq indent_end  */
#line 262 "gram.y"
                {
                    (yyval.nodeData) = (yyvsp[-1].nodeData);
                }
#line 1809 "gram.c"
    break;

  case 42: /* implicit_seq: indent_open in_implicit_seq indent_end  */
#line 266 "gram.y"
                {
                    (yyval.nodeData) = (yyvsp[-1].nodeData);
                }
#line 1817 "gram.c"
    break;

  case 43: /* basic_seq: '-' atom_or_empty  */
#line 272 "gram.y"
                {
                    (yyval.nodeId) = syck_hdlr_add_node( (SyckParser *)parser, (yyvsp[0].nodeData) );
                }
#line 1825 "gram.c"
    break;

  case 44: /* top_imp_seq: YAML_TRANSFER indent_sep in_implicit_seq  */
#line 278 "gram.y"
                {
                    syck_add_transfer( (yyvsp[-2].name), (yyvsp[0].nodeData), ((SyckParser *)parser)->taguri_expansion );
                    (yyval.nodeData) = (yyvsp[0].nodeData);
                }
#line 1834 "gram.c"
    break;

  case 45: /* top_imp_seq: YAML_TRANSFER top_imp_seq  */
#line 283 "gram.y"
                {
                    syck_add_transfer( (yyvsp[-1].name), (yyvsp[0].nodeData), ((SyckParser *)parser)->taguri_expansion );
                    (yyval.nodeData) = (yyvsp[0].nodeData);
                }
#line 1843 "gram.c"
    break;

  case 46: /* top_imp_seq: YAML_TAGURI indent_sep in_implicit_seq  */
#line 288 "gram.y"
                {
                    syck_add_transfer( (yyvsp[-2].name), (yyvsp[0].nodeData), 0 );
                    (yyval.nodeData) = (yyvsp[0].nodeData);
                }
#line 1852 "gram.c"
    break;

  case 47: /* top_imp_seq: YAML_TAGURI top_imp_seq  */
#line 293 "gram.y"
                {
                    syck_add_transfer( (yyvsp[-1].name), (yyvsp[0].nodeData), 0 );
                    (yyval.nodeData) = (yyvsp[0].nodeData);
                }
#line 1861 "gram.c"
    break;

  case 48: /* top_imp_seq: YAML_ANCHOR indent_sep in_implicit_seq  */
#line 298 "gram.y"
                {
                    (yyval.nodeData) = syck_hdlr_add_anchor( (SyckParser *)parser, (yyvsp[-2].name), (yyvsp[0].nodeData) );
                }
#line 1869 "gram.c"
    break;

  case 49: /* top_imp_seq: YAML_ANCHOR top_imp_seq  */
#line 302 "gram.y"
                {
                    (yyval.nodeData) = syck_hdlr_add_anchor( (SyckParser *)parser, (yyvsp[-1].name), (yyvsp[0].nodeData) );
                }
#line 1877 "gram.c"
    break;

  case 50: /* in_implicit_seq: basic_seq  */
#line 308 "gram.y"
                {
                    (yyval.nodeData) = syck_new_seq( (yyvsp[0].nodeId) );
                }
#line 1885 "gram.c"
    break;

  case 51: /* in_implicit_seq: in_implicit_seq indent_sep basic_seq  */
#line 312 "gram.y"
                {
                    syck_seq_add( (yyvsp[-2].nodeData), (yyvsp[0].nodeId) );
                    (yyval.nodeData) = (yyvsp[-2].nodeData);
		}
#line 1894 "gram.c"
    break;

  case 52: /* in_implicit_seq: in_implicit_seq indent_sep  */
#line 317 "gram.y"
                {
                    (yyval.nodeData) = (yyvsp[-1].nodeData);
		}
#line 1902 "gram.c"
    break;

  case 53: /* inline_seq: '[' in_inline_seq ']'  */
#line 326 "gram.y"
                {
                    (yyval.nodeData) = (yyvsp[-1].nodeData);
                    (yyval.nodeData)->data.list->style = seq_inline;
                }
#line 1911 "gram.c"
    break;

  case 54: /* inline_seq: '[' in_inline_seq ',' ']'  */
#line 331 "gram.y"
                {
                    (yyval.nodeData) = (yyvsp[-2].nodeData);
                    (yyval.nodeData)->data.list->style = seq_inline;
                }
#line 1920 "gram.c"
    break;

  case 55: /* inline_seq: '[' ']'  */
#line 336 "gram.y"
                {
                    (yyval.nodeData) = syck_alloc_seq();
                    (yyval.nodeData)->data.list->style = seq_inline;
                }
#line 1929 "gram.c"
    break;

  case 56: /* in_inline_seq: inline_seq_atom  */
#line 343 "gram.y"
                {
                    (yyval.nodeData) = syck_new_seq( syck_hdlr_add_node( (SyckParser *)parser, (yyvsp[0].nodeData) ) );
                }
#line 1937 "gram.c"
    break;

  case 57: /* in_inline_seq: in_inline_seq ',' inline_seq_atom  */
#line 347 "gram.y"
                {
                    syck_seq_add( (yyvsp[-2].nodeData), syck_hdlr_add_node( (SyckParser *)parser, (yyvsp[0].nodeData) ) );
                    (yyval.nodeData) = (yyvsp[-2].nodeData);
		}
#line 1946 "gram.c"
    break;

  case 59: /* inline_seq_atom: flow_pair  */
#line 355 "gram.y"
                {
                    /* a single pair */
                    (yyval.nodeData) = (yyvsp[0].nodeData);
                    (yyval.nodeData)->data.pairs->style = map_inline;
                }
#line 1956 "gram.c"
    break;

  case 60: /* implicit_map: indent_open top_imp_map indent_end  */
#line 366 "gram.y"
                {
                    apply_seq_in_map( (SyckParser *)parser, (yyvsp[-1].nodeData) );
                    (yyval.nodeData) = (yyvsp[-1].nodeData);
                }
#line 1965 "gram.c"
    break;

  case 61: /* implicit_map: indent_open in_implicit_map indent_end  */
#line 371 "gram.y"
                {
                    apply_seq_in_map( (SyckParser *)parser, (yyvsp[-1].nodeData) );
                    (yyval.nodeData) = (yyvsp[-1].nodeData);
                }
#line 1974 "gram.c"
    break;

  case 62: /* top_imp_map: YAML_TRANSFER indent_sep in_implicit_map  */
#line 378 "gram.y"
                {
                    syck_add_transfer( (yyvsp[-2].name), (yyvsp[0].nodeData), ((SyckParser *)parser)->taguri_expansion );
                    (yyval.nodeData) = (yyvsp[0].nodeData);
                }
#line 1983 "gram.c"
    break;

  case 63: /* top_imp_map: YAML_TRANSFER top_imp_map  */
#line 383 "gram.y"
                {
                    syck_add_transfer( (yyvsp[-1].name), (yyvsp[0].nodeData), ((SyckParser *)parser)->taguri_expansion );
                    (yyval.nodeData) = (yyvsp[0].nodeData);
                }
#line 1992 "gram.c"
    break;

  case 64: /* top_imp_map: YAML_TAGURI indent_sep in_implicit_map  */
#line 388 "gram.y"
                {
                    syck_add_transfer( (yyvsp[-2].name), (yyvsp[0].nodeData), 0 );
                    (yyval.nodeData) = (yyvsp[0].nodeData);
                }
#line 2001 "gram.c"
    break;

  case 65: /* top_imp_map: YAML_TAGURI top_imp_map  */
#line 393 "gram.y"
                {
                    syck_add_transfer( (yyvsp[-1].name), (yyvsp[0].nodeData), 0 );
                    (yyval.nodeData) = (yyvsp[0].nodeData);
                }
#line 2010 "gram.c"
    break;

  case 66: /* top_imp_map: YAML_ANCHOR indent_sep in_implicit_map  */
#line 398 "gram.y"
                {
                    (yyval.nodeData) = syck_hdlr_add_anchor( (SyckParser *)parser, (yyvsp[-2].name), (yyvsp[0].nodeData) );
                }
#line 2018 "gram.c"
    break;

  case 67: /* top_imp_map: YAML_ANCHOR top_imp_map  */
#line 402 "gram.y"
                {
                    (yyval.nodeData) = syck_hdlr_add_anchor( (SyckParser *)parser, (yyvsp[-1].name), (yyvsp[0].nodeData) );
                }
#line 2026 "gram.c"
    break;

  case 69: /* complex_key: '?' atom_or_empty  */
#line 409 "gram.y"
                {
                    (yyval.nodeData) = (yyvsp[0].nodeData);
                }
#line 2034 "gram.c"
    break;

  case 72: /* empty_key: YAML_ANCHOR  */
#line 418 "gram.y"
                {
                    NULL_NODE( parser, n );
                    (yyval.nodeData) = syck_hdlr_add_anchor( (SyckParser *)parser, (yyvsp[0].name), n );
                }
#line 2043 "gram.c"
    break;

  case 73: /* empty_key: YAML_TRANSFER  */
#line 423 "gram.y"
                {
                    NULL_NODE( parser, n );
                    syck_add_transfer( (yyvsp[0].name), n, ((SyckParser *)parser)->taguri_expansion );
                    (yyval.nodeData) = n;
                }
#line 2053 "gram.c"
    break;

  case 74: /* empty_key: YAML_TAGURI  */
#line 429 "gram.y"
                {
                    NULL_NODE( parser, n );
                    syck_add_transfer( (yyvsp[0].name), n, 0 );
                    (yyval.nodeData) = n;
                }
#line 2063 "gram.c"
    break;

  case 75: /* empty_key: YAML_ITRANSFER  */
#line 435 "gram.y"
                {
                    NULL_NODE( parser, n );
                    (void)(yyvsp[0].name);
                    syck_set_nonspecific_tag( (SyckParser *)parser, n );
                    (yyval.nodeData) = n;
                }
#line 2074 "gram.c"
    break;

  case 76: /* empty_key: YAML_ANCHOR empty_key  */
#line 442 "gram.y"
                {
                    (yyval.nodeData) = syck_hdlr_add_anchor( (SyckParser *)parser, (yyvsp[-1].name), (yyvsp[0].nodeData) );
                }
#line 2082 "gram.c"
    break;

  case 77: /* empty_key: YAML_TRANSFER empty_key  */
#line 446 "gram.y"
                {
                    syck_add_transfer( (yyvsp[-1].name), (yyvsp[0].nodeData), ((SyckParser *)parser)->taguri_expansion );
                    (yyval.nodeData) = (yyvsp[0].nodeData);
                }
#line 2091 "gram.c"
    break;

  case 78: /* empty_key: YAML_TAGURI empty_key  */
#line 451 "gram.y"
                {
                    syck_add_transfer( (yyvsp[-1].name), (yyvsp[0].nodeData), 0 );
                    (yyval.nodeData) = (yyvsp[0].nodeData);
                }
#line 2100 "gram.c"
    break;

  case 81: /* flow_key: YAML_ANCHOR flow_key  */
#line 461 "gram.y"
                {
                    (yyval.nodeData) = syck_hdlr_add_anchor( (SyckParser *)parser, (yyvsp[-1].name), (yyvsp[0].nodeData) );
                }
#line 2108 "gram.c"
    break;

  case 82: /* flow_key: YAML_TRANSFER flow_key  */
#line 465 "gram.y"
                {
                    syck_add_transfer( (yyvsp[-1].name), (yyvsp[0].nodeData), ((SyckParser *)parser)->taguri_expansion );
                    (yyval.nodeData) = (yyvsp[0].nodeData);
                }
#line 2117 "gram.c"
    break;

  case 83: /* flow_key: YAML_TAGURI flow_key  */
#line 470 "gram.y"
                {
                    syck_add_transfer( (yyvsp[-1].name), (yyvsp[0].nodeData), 0 );
                    (yyval.nodeData) = (yyvsp[0].nodeData);
                }
#line 2126 "gram.c"
    break;

  case 85: /* complex_mapping: complex_key ':' complex_value  */
#line 487 "gram.y"
                {
                    (yyval.nodeData) = syck_new_map(
                        syck_hdlr_add_node( (SyckParser *)parser, (yyvsp[-2].nodeData) ),
                        syck_hdlr_add_node( (SyckParser *)parser, (yyvsp[0].nodeData) ) );
                }
#line 2136 "gram.c"
    break;

  case 86: /* complex_mapping: '?' atom_or_empty  */
#line 494 "gram.y"
                {
                    SYMID key = syck_hdlr_add_node( (SyckParser *)parser, (yyvsp[0].nodeData) );
                    NULL_NODE( parser, n );
                    (yyval.nodeData) = syck_new_map( key, syck_hdlr_add_node( (SyckParser *)parser, n ) );
                }
#line 2146 "gram.c"
    break;

  case 87: /* complex_mapping: ':' complex_value  */
#line 501 "gram.y"
                {
                    NULL_NODE( parser, n );
                    {
                        SYMID key = syck_hdlr_add_node( (SyckParser *)parser, n );
                        (yyval.nodeData) = syck_new_map( key, syck_hdlr_add_node( (SyckParser *)parser, (yyvsp[0].nodeData) ) );
                    }
                }
#line 2158 "gram.c"
    break;

  case 89: /* in_implicit_map: in_implicit_map indent_sep basic_seq  */
#line 512 "gram.y"
                {
                    if ( (yyvsp[-2].nodeData)->shortcut == NULL )
                    {
                        (yyvsp[-2].nodeData)->shortcut = syck_new_seq( (yyvsp[0].nodeId) );
                    }
                    else
                    {
                        syck_seq_add( (yyvsp[-2].nodeData)->shortcut, (yyvsp[0].nodeId) );
                    }
                    (yyval.nodeData) = (yyvsp[-2].nodeData);
                }
#line 2174 "gram.c"
    break;

  case 90: /* in_implicit_map: in_implicit_map indent_sep complex_mapping  */
#line 524 "gram.y"
                {
                    apply_seq_in_map( (SyckParser *)parser, (yyvsp[-2].nodeData) );
                    syck_map_update( (yyvsp[-2].nodeData), (yyvsp[0].nodeData) );
                    syck_free_node( &(yyvsp[0].nodeData) );
                    (yyvsp[0].nodeData) = NULL;
                    (yyval.nodeData) = (yyvsp[-2].nodeData);
                }
#line 2186 "gram.c"
    break;

  case 91: /* in_implicit_map: in_implicit_map indent_sep  */
#line 532 "gram.y"
                {
                    (yyval.nodeData) = (yyvsp[-1].nodeData);
                }
#line 2194 "gram.c"
    break;

  case 92: /* basic_mapping: atoms ':' atom_or_empty  */
#line 541 "gram.y"
                {
                    (yyval.nodeData) = syck_new_map(
                        syck_hdlr_add_node( (SyckParser *)parser, (yyvsp[-2].nodeData) ),
                        syck_hdlr_add_node( (SyckParser *)parser, (yyvsp[0].nodeData) ) );
                }
#line 2204 "gram.c"
    break;

  case 93: /* basic_mapping: empty_key ':' atom_or_empty  */
#line 547 "gram.y"
                {
                    (yyval.nodeData) = syck_new_map(
                        syck_hdlr_add_node( (SyckParser *)parser, (yyvsp[-2].nodeData) ),
                        syck_hdlr_add_node( (SyckParser *)parser, (yyvsp[0].nodeData) ) );
                }
#line 2214 "gram.c"
    break;

  case 95: /* flow_pair: '?' basic_mapping  */
#line 557 "gram.y"
                {
                    (yyval.nodeData) = (yyvsp[0].nodeData);
                }
#line 2222 "gram.c"
    break;

  case 96: /* flow_pair: '?' atoms  */
#line 561 "gram.y"
                {
                    SYMID key = syck_hdlr_add_node( (SyckParser *)parser, (yyvsp[0].nodeData) );
                    NULL_NODE( parser, n );
                    (yyval.nodeData) = syck_new_map( key, syck_hdlr_add_node( (SyckParser *)parser, n ) );
                }
#line 2232 "gram.c"
    break;

  case 97: /* flow_pair: '?'  */
#line 567 "gram.y"
                {
                    NULL_NODE( parser, k );
                    {
                        SYMID key = syck_hdlr_add_node( (SyckParser *)parser, k );
                        NULL_NODE( parser, n );
                        (yyval.nodeData) = syck_new_map( key, syck_hdlr_add_node( (SyckParser *)parser, n ) );
                    }
                }
#line 2245 "gram.c"
    break;

  case 98: /* flow_pair: ':' atom_or_empty  */
#line 576 "gram.y"
                {
                    NULL_NODE( parser, k );
                    {
                        SYMID key = syck_hdlr_add_node( (SyckParser *)parser, k );
                        (yyval.nodeData) = syck_new_map( key, syck_hdlr_add_node( (SyckParser *)parser, (yyvsp[0].nodeData) ) );
                    }
                }
#line 2257 "gram.c"
    break;

  case 99: /* inline_map: '{' in_inline_map '}'  */
#line 586 "gram.y"
                {
                    (yyval.nodeData) = (yyvsp[-1].nodeData);
                    (yyval.nodeData)->data.pairs->style = map_inline;
                }
#line 2266 "gram.c"
    break;

  case 100: /* inline_map: '{' in_inline_map ',' '}'  */
#line 591 "gram.y"
                {
                    (yyval.nodeData) = (yyvsp[-2].nodeData);
                    (yyval.nodeData)->data.pairs->style = map_inline;
                }
#line 2275 "gram.c"
    break;

  case 101: /* inline_map: '{' '}'  */
#line 596 "gram.y"
                {
                    (yyval.nodeData) = syck_alloc_map();
                    (yyval.nodeData)->data.pairs->style = map_inline;
                }
#line 2284 "gram.c"
    break;

  case 103: /* in_inline_map: in_inline_map ',' inline_map_atom  */
#line 604 "gram.y"
                {
                    syck_map_update( (yyvsp[-2].nodeData), (yyvsp[0].nodeData) );
                    syck_free_node( &(yyvsp[0].nodeData) );
                    (yyvsp[0].nodeData) = NULL;
                    (yyval.nodeData) = (yyvsp[-2].nodeData);
		}
#line 2295 "gram.c"
    break;

  case 104: /* inline_map_atom: atoms  */
#line 613 "gram.y"
                {
                    SYMID key = syck_hdlr_add_node( (SyckParser *)parser, (yyvsp[0].nodeData) );
                    NULL_NODE( parser, n );
                    (yyval.nodeData) = syck_new_map( key, syck_hdlr_add_node( (SyckParser *)parser, n ) );
                }
#line 2305 "gram.c"
    break;


#line 2309 "gram.c"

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
      yyerror (parser, YY_("syntax error"));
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
                      yytoken, &yylval, parser);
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
                  YY_ACCESSING_SYMBOL (yystate), yyvsp, parser);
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
  yyerror (parser, YY_("memory exhausted"));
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
                  yytoken, &yylval, parser);
    }
  /* Do not reclaim the symbols of the rule whose action triggered
     this YYABORT or YYACCEPT.  */
  YYPOPSTACK (yylen);
  YY_STACK_PRINT (yyss, yyssp);
  while (yyssp != yyss)
    {
      yydestruct ("Cleanup: popping",
                  YY_ACCESSING_SYMBOL (+*yyssp), yyvsp, parser);
      YYPOPSTACK (1);
    }
#ifndef yyoverflow
  if (yyss != yyssa)
    YYSTACK_FREE (yyss);
#endif

  return yyresult;
}

#line 621 "gram.y"


void
apply_seq_in_map( SyckParser *parser, SyckNode *n )
{
    long map_len;
    if ( n->shortcut == NULL )
    {
        return;
    }

    map_len = syck_map_count( n );
    syck_map_assign( n, map_value, map_len - 1,
        syck_hdlr_add_node( parser, n->shortcut ) );

    n->shortcut = NULL;
}

