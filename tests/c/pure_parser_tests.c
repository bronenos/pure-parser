#include "../../c_wrapper/pure_parser.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

static int failures = 0;

static void expect_true(int condition, const char *name) {
    if (!condition) {
        printf("[Failed] %s\n", name);
        failures++;
    }
}

static void expect_eq(const char *actual, const char *expected, const char *name) {
    const char *lhs = actual != NULL ? actual : "";
    const char *rhs = expected != NULL ? expected : "";
    if (strcmp(lhs, rhs) != 0) {
        printf("[Failed] %s\n", name);
        printf("  expected: \"%s\"\n", rhs);
        printf("  actual:   \"%s\"\n", lhs);
        failures++;
    }
}

static void expect_status(pure_parser_status_t actual, pure_parser_status_t expected, const char *name) {
    if (actual != expected) {
        printf("[Failed] %s\n", name);
        failures++;
    }
}

static void test_execute_and_free(void) {
    pure_parser_config_t config;
    pure_parser_config_set_default(&config);

    pure_parser_t parser;
    pure_parser_init(&parser, &config);

    char *output = NULL;
    pure_parser_execute(&parser, "Hello &name", true, true, &output, NULL);
    expect_eq(output, "", "execute_without_variable");

    pure_parser_free_output(output);
    pure_parser_destroy(&parser);
}

static void test_execute_ex_success(void) {
    pure_parser_config_t config;
    pure_parser_config_set_default(&config);

    pure_parser_t parser;
    pure_parser_init(&parser, &config);
    pure_parser_assign_var(&parser, "name", "Stan");

    pure_result_t result;
    const pure_parser_status_t status = pure_parser_execute_ex(&parser, "Hello, &name", true, true, &result);
    expect_status(status, PURE_PARSER_STATUS_SUCCESS, "execute_ex_status");
    expect_status(result.status, PURE_PARSER_STATUS_SUCCESS, "execute_ex_result_status");
    expect_eq(result.output, "Hello, Stan", "execute_ex_result_output");
    expect_true(result.error_offset == 0, "execute_ex_error_offset");

    pure_result_free(&result);
    pure_parser_destroy(&parser);
}

static void test_execute_ex_resolve_error(void) {
    pure_parser_config_t config;
    pure_parser_config_set_default(&config);

    pure_parser_t parser;
    pure_parser_init(&parser, &config);

    pure_result_t result;
    const pure_parser_status_t status =     pure_parser_execute_ex(&parser, "&name", true, true, &result);
    expect_status(status, PURE_PARSER_STATUS_ERR_RESOLVE, "execute_ex_resolve_status");
    expect_eq(result.output, "", "execute_ex_resolve_output");

    pure_result_free(&result);
    pure_parser_destroy(&parser);
}

static void test_execute_ex_partial(void) {
    pure_parser_config_t config;
    pure_parser_config_set_default(&config);

    pure_parser_t parser;
    pure_parser_init(&parser, &config);

    pure_result_t result;
    const pure_parser_status_t status = pure_parser_execute_ex(&parser, "ok &[unterminated", false, true, &result);
    expect_status(status, PURE_PARSER_STATUS_SUCCESS, "execute_ex_partial_status");
    expect_eq(result.output, "ok &[unterminated", "execute_ex_partial_output");
    expect_true(result.error_offset == 0, "execute_ex_partial_offset");

    pure_result_free(&result);
    pure_parser_destroy(&parser);
}

static void test_escape_token_config(void) {
    pure_parser_config_t config;
    pure_parser_config_set_default(&config);
    config.escape_token = "\\";

    pure_parser_t parser;
    pure_parser_init(&parser, &config);

    char *output = NULL;
    pure_parser_execute(&parser, "Literal \\& sign", true, true, &output, NULL);
    expect_eq(output, "Literal & sign", "escape_token_literal_ampersand");

    pure_parser_free_output(output);
    pure_parser_destroy(&parser);
}

static void test_default_tokens_fallback(void) {
    pure_parser_config_t config;
    pure_parser_config_set_default(&config);
    config.element_token = NULL;
    config.block_opener_token = NULL;
    config.block_closer_token = NULL;
    config.separator_token = NULL;
    config.alias_token = NULL;
    config.escape_token = NULL;

    pure_parser_t parser;
    pure_parser_init(&parser, &config);
    pure_parser_assign_var(&parser, "name", "Fallback");

    char *output = NULL;
    pure_parser_execute(&parser, "Hello &name", true, true, &output, NULL);
    expect_eq(output, "Hello Fallback", "null_token_fallback");

    pure_parser_free_output(output);
    pure_parser_destroy(&parser);
}

static void test_regression_plain(void) {
    pure_parser_config_t config;
    pure_parser_config_set_default(&config);

    pure_parser_t parser;
    pure_parser_init(&parser, &config);

    char *output = NULL;
    pure_parser_execute(&parser, "Hello world", true, true, &output, NULL);
    expect_eq(output, "Hello world", "regression_plain");

    pure_parser_free_output(output);
    pure_parser_destroy(&parser);
}

static void test_reset_after_resolve_error(void) {
    pure_parser_config_t config;
    pure_parser_config_set_default(&config);

    pure_parser_t parser;
    pure_parser_init(&parser, &config);
    pure_parser_assign_var(&parser, "x", "1");

    pure_result_t failed;
    pure_parser_execute_ex(&parser, "&missing", true, true, &failed);
    expect_status(failed.status, PURE_PARSER_STATUS_ERR_RESOLVE, "reset_after_resolve_error");
    pure_result_free(&failed);

    pure_result_t after_reset;
    pure_parser_execute_ex(&parser, "&x", true, false, &after_reset);
    expect_status(after_reset.status, PURE_PARSER_STATUS_ERR_RESOLVE, "reset_after_resolve_error_clears_state");
    pure_result_free(&after_reset);

    pure_parser_destroy(&parser);
}

static void test_nested_block_partial_offset(void) {
    pure_parser_config_t config;
    pure_parser_config_set_default(&config);

    pure_parser_t parser;
    pure_parser_init(&parser, &config);

    pure_result_t result;
    pure_parser_execute_ex(&parser, "ok &[&[unclosed", false, true, &result);
    expect_status(result.status, PURE_PARSER_STATUS_SUCCESS, "nested_block_partial_status");
    expect_true(result.error_offset == 0, "nested_block_partial_offset");

    pure_result_free(&result);
    pure_parser_destroy(&parser);
}

static void test_digit_first_not_variable(void) {
    pure_parser_config_t config;
    pure_parser_config_set_default(&config);

    pure_parser_t parser;
    pure_parser_init(&parser, &config);

    char *output = NULL;
    pure_parser_execute(&parser, "&1name", true, true, &output, NULL);
    expect_eq(output, "&1name", "digit_first_not_variable");

    pure_parser_free_output(output);
    pure_parser_destroy(&parser);
}

static void test_escape_ignores_non_dsl(void) {
    pure_parser_config_t config;
    pure_parser_config_set_default(&config);
    config.escape_token = "\\";

    pure_parser_t parser;
    pure_parser_init(&parser, &config);

    char *output = NULL;
    pure_parser_execute(&parser, "path \\alpha", true, true, &output, NULL);
    expect_eq(output, "path \\alpha", "escape_ignores_non_dsl");

    pure_parser_free_output(output);
    pure_parser_destroy(&parser);
}

static void test_execute_empty_output_ownership(void) {
    pure_parser_config_t config;
    pure_parser_config_set_default(&config);

    pure_parser_t parser;
    pure_parser_init(&parser, &config);

    char *output = (char *)0x1;
    unsigned long output_len = 99;
    pure_parser_execute(&parser, "&missing", true, true, &output, &output_len);
    expect_true(output == NULL, "empty_output_null_pointer");
    expect_true(output_len == 0, "empty_output_zero_length");

    pure_parser_destroy(&parser);
}

static void test_readme_coupon_aliases(void) {
    pure_parser_config_t config;
    pure_parser_config_set_default(&config);

    pure_parser_t parser;
    pure_parser_init(&parser, &config);

    const char *formula = "You have &[:none: no coupons ## :one: one coupon ## &number coupons]";

    char *output = NULL;
    pure_parser_execute(&parser, formula, true, true, &output, NULL);
    expect_eq(output, "You have", "readme_inactive_aliases");
    pure_parser_free_output(output);

    pure_parser_enable_alias(&parser, "none");
    pure_parser_execute(&parser, formula, true, true, &output, NULL);
    expect_eq(output, "You have no coupons", "readme_alias_none");
    pure_parser_free_output(output);

    pure_parser_enable_alias(&parser, "one");
    pure_parser_execute(&parser, formula, true, true, &output, NULL);
    expect_eq(output, "You have one coupon", "readme_alias_one");
    pure_parser_free_output(output);

    pure_parser_assign_var(&parser, "number", "12");
    pure_parser_execute(&parser, formula, true, true, &output, NULL);
    expect_eq(output, "You have 12 coupons", "readme_variable_number");
    pure_parser_free_output(output);

    pure_parser_destroy(&parser);
}

int main(void) {
    test_execute_and_free();
    test_execute_ex_success();
    test_execute_ex_resolve_error();
    test_execute_ex_partial();
    test_escape_token_config();
    test_default_tokens_fallback();
    test_regression_plain();
    test_reset_after_resolve_error();
    test_nested_block_partial_offset();
    test_digit_first_not_variable();
    test_escape_ignores_non_dsl();
    test_execute_empty_output_ownership();
    test_readme_coupon_aliases();

    if (failures == 0) {
        printf("== All C tests passed OK ==\n");
        return 0;
    }

    printf("== %d C test(s) failed ==\n", failures);
    return 1;
}
