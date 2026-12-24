//
// Parse.c
//
// $Author$
// $Date$
//
// Copyright (C) 2003 why the lucky stiff
//

#include "CuTest.h"
#include "syck.h"
#include <string.h>

//
// 1. Test the buffering -- read 4 bytes at a time
//
static void
TestSyckReadString(CuTest *tc) {
  SyckParser *parser;
  char *tmp;
  int len = 0;

  parser = syck_new_parser();
  syck_parser_str_auto(parser, "test: 1\nand: 2\nalso: 3", syck_io_str_read);

  len = syck_parser_readlen(parser, 4);
  CuAssert(tc, "Wrong length, line 1.", 4 == len);
  parser->token = parser->buffer + 4;
  tmp = syck_strndup(parser->buffer, len);
  CuAssertStrEquals(tc, "test", tmp);
  free(tmp);

  len = syck_parser_readlen(parser, 4);
  CuAssert(tc, "Wrong length, line 2.", 4 == len);
  parser->token = parser->buffer + 4;
  tmp = syck_strndup(parser->buffer, len);
  CuAssertStrEquals(tc, ": 1\n", tmp);
  free(tmp);

  len = syck_parser_readlen(parser, 4);
  CuAssert(tc, "Wrong length, line 3.", 4 == len);
  parser->token = parser->buffer + 4;
  tmp = syck_strndup(parser->buffer, len);
  CuAssertStrEquals(tc, "and:", tmp);
  free(tmp);

  len = syck_parser_readlen(parser, 4);
  CuAssert(tc, "Wrong length, line 4.", 4 == len);
  parser->token = parser->buffer + 4;
  tmp = syck_strndup(parser->buffer, len);
  CuAssertStrEquals(tc, " 2\na", tmp);
  free(tmp);

  len = syck_parser_readlen(parser, 4);
  CuAssert(tc, "Wrong length, line 5.", 4 == len);
  parser->token = parser->buffer + 4;
  tmp = syck_strndup(parser->buffer, len);
  CuAssertStrEquals(tc, "lso:", tmp);
  free(tmp);

  len = syck_parser_readlen(parser, 4);
  CuAssert(tc, "Wrong length, line 6.", 2 == len);
  parser->token = parser->buffer + 4;
  tmp = syck_strndup(parser->buffer, len);
  CuAssertStrEquals(tc, " 3", tmp);
  free(tmp);

  free_any_io(parser);
  syck_free_parser(parser);
}

//
// 2. Test parsing a simple string and handler
//
static SYMID
SyckParseStringHandler(SHIM(SyckParser *p), SyckNode *n) {
  UNUSED(p);
  if (n->kind != syck_str_kind)
    return 100;

  if (strcmp(syck_str_read(n), "a_test_string") != 0)
    return 200;

  return 1112;
}

static void TestSyckParseString(CuTest *tc) {
  SyckParser *parser;
  SYMID id;

  parser = syck_new_parser();
  syck_parser_handler(parser, SyckParseStringHandler);
  syck_parser_str_auto(parser, "--- a_test_string", NULL);

  id = syck_parse(parser);
  CuAssert(tc, "Handler returned incorrect value.", 1112 == id);

  syck_free_parser(parser);
}

//
// 3.
//
__attribute__unused__
static SYMID
SyckParseString2Handler(SHIM(SyckParser *p), SyckNode *n) {
  UNUSED(p);
  if (n->kind != syck_str_kind)
    return 100;

  if (strcmp(syck_str_read(n), "a_test_string") != 0)
    return 200;

  return 1112;
}

static enum st_retval
ListAnchors(const char *key, void *_n, void *_tc) {
  SyckNode *n = (SyckNode *)_n;
  CuTest *tc = (CuTest *)_tc;
  char *sd = syck_strndup(n->data.str->ptr, n->data.str->len);
  CuAssertStrEquals(tc, "test", (char *)key);
  CuAssertStrEquals(tc, "13", sd);
  free(sd);
  return ST_CONTINUE;
}

static void TestSyckParseString2(CuTest *tc) {
  SyckParser *parser;
  parser = syck_new_parser();
  syck_parser_handler(parser, SyckParseStringHandler);
  syck_parser_str_auto(parser, "--- {test: 1, and: 2, or: &test 13}", NULL);
  syck_parse(parser);
  st_foreach(parser->anchors, ListAnchors, tc);
  syck_free_parser(parser);
}

static void TestSyckParseMap(SHIM(CuTest *tc)) {
  SyckParser *parser;
  UNUSED(tc);
  parser = syck_new_parser();
  syck_parser_handler(parser, SyckParseStringHandler);
  syck_parser_str_auto(parser,
                       "\ntest: 1\nand: 2\nor:\n  test: 1\n  and: 2\n  "
                       "fourdepth:\n    deep: 1\nlast: end",
                       NULL);
  syck_parse(parser);
  syck_free_parser(parser);
}

static void TestSyckParseFold(SHIM(CuTest *tc)) {
  SyckParser *parser;
  UNUSED(tc);
  parser = syck_new_parser();
  syck_parser_handler(parser, SyckParseStringHandler);
  syck_parser_str_auto(parser, "\ntest: |\n   deep: 1\nlast: end\n  \n", NULL);
  syck_parse(parser);
  syck_free_parser(parser);
}

static void TestSyckParseMultidoc(SHIM(CuTest *tc)) {
  SyckParser *parser;
  UNUSED(tc);
  parser = syck_new_parser();
  syck_parser_handler(parser, SyckParseStringHandler);
  syck_parser_str_auto(parser, "---\ntest: |\n   deep: 1\n---\nlast: end\n  \n",
                       NULL);
  syck_parse(parser);
  syck_parse(parser);
  syck_free_parser(parser);
}

//
// Scalars over the end of the read buffer.
//
#define OVER_GROUPS 100
static const char over_yaml[] =
    "- |\n  literal line one\n  literal line two\n"
    "- >\n  folded one\n  folded two\n"
    "- \"double quoted\n  folded\"\n"
    "- 'single quoted'\n"
    "- plain scalar words\n";
static const char *const over_scalars[] = {
    "literal line one\nliteral line two\n", "folded one folded two\n",
    "double quoted folded", "single quoted", "plain scalar words"};

struct over_state {
  long scalars, wrong, entries;
};

static SYMID
SyckParseOverHandler(SyckParser *p, SyckNode *n) {
  struct over_state *state = (struct over_state *)p->bonus;
  if (n->kind == syck_seq_kind) {
    state->entries = n->data.list->idx;
  }
  else if (n->kind == syck_str_kind) {
    const char *want = over_scalars[state->scalars % 5];
    if ((size_t)n->data.str->len != strlen(want) ||
        memcmp(n->data.str->ptr, want, n->data.str->len) != 0)
      state->wrong++;
    state->scalars++;
  }
  return 1112;
}

static void TestSyckParseOverBuffer(CuTest *tc) {
  const size_t group = sizeof(over_yaml) - 1;
  char *yaml = S_ALLOC_N(char, group + 3 + OVER_GROUPS * group + 1);
  size_t pad;
  int i;

  /* a comment of every length moves the end of the buffer over all bytes */
  for (pad = 0; pad < group; pad++) {
    struct over_state state = {0, 0, 0};
    SyckParser *parser = syck_new_parser();
    char *s = yaml;

    *s++ = '#';
    memset(s, 'x', pad);
    s += pad;
    *s++ = '\n';
    for (i = 0; i < OVER_GROUPS; i++) {
      memcpy(s, over_yaml, group);
      s += group;
    }
    *s = '\0';

    parser->bonus = &state;
    syck_parser_handler(parser, SyckParseOverHandler);
    syck_parser_str_auto(parser, yaml, NULL);
    syck_parse(parser);
    CuAssertIntEquals(tc, 0, state.wrong);
    CuAssertIntEquals(tc, 5 * OVER_GROUPS, state.scalars);
    CuAssertIntEquals(tc, 5 * OVER_GROUPS, state.entries);
    syck_free_parser(parser);
  }
  S_FREE(yaml);
}

static CuSuite *SyckGetSuite(void) {
  CuSuite *suite = CuSuiteNew();
  SUITE_ADD_TEST(suite, TestSyckReadString);
  SUITE_ADD_TEST(suite, TestSyckParseString);
  SUITE_ADD_TEST(suite, TestSyckParseString2);
  SUITE_ADD_TEST(suite, TestSyckParseMap);
  SUITE_ADD_TEST(suite, TestSyckParseFold);
  SUITE_ADD_TEST(suite, TestSyckParseMultidoc);
  SUITE_ADD_TEST(suite, TestSyckParseOverBuffer);
  return suite;
}

#if 0
static void Parse_Arg(char *filename) {
  SyckParser *parser;
  SYMID id;

  parser = syck_new_parser();
  //syck_parser_handler(parser, SyckParseStringHandler);
  syck_parser_str_auto(parser, yaml, NULL);
  id = syck_parse(parser);
  syck_free_parser(parser);
}
#endif

int main(void) {
  CuString *output = CuStringNew();
  CuSuite *suite = SyckGetSuite();
  int count;

  CuSuiteRun(suite);
  CuSuiteSummary(suite, output);
  CuSuiteDetails(suite, output);

  printf("%s\n", output->buffer);
  count = suite->failCount;

  CuStringFree(output);
  CuSuiteFree(suite);

  return count;
}
