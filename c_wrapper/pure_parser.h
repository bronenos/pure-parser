//
//  pure_parser.h
//  PureParser
//
//  Copyright © 2019-2026 bronenos All rights reserved.
//  <For detailed info about how this parser works, please refer to README.md file>
//

#ifndef pure_parser_h
#define pure_parser_h

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    PURE_PARSER_STATUS_SUCCESS,
    PURE_PARSER_STATUS_ERR_PARSE,
    PURE_PARSER_STATUS_ERR_RESOLVE,
    PURE_PARSER_STATUS_ERR_INPUT
} pure_parser_status_t;

/*
 Parser configuration with tokens to use when parsing formulas.
 NULL token pointers fall back to built-in defaults when passed to pure_parser_init.
 An empty or NULL escape_token disables escaping (default, backward compatible).

 ABI note (v1.3.0): escape_token was added to this struct. Rebuild required when
 upgrading from pre-1.3.0 binaries that embed pure_parser_config_t by value.

 ABI note (v2.0.0): C++ type PureConfig was renamed to PureParserConfig.
 C function pure_config_set_default was renamed to pure_parser_config_set_default.
 Rebuild required when upgrading from pre-2.0.0 source or binaries.
*/
typedef struct {
    const char *element_token;
    const char *block_opener_token;
    const char *block_closer_token;
    const char *separator_token;
    const char *alias_token;
    const char *escape_token;
} pure_parser_config_t;

void pure_parser_config_set_default(pure_parser_config_t *config);

typedef struct {
    void *impl;
} pure_parser_t;

/* Execution result. Caller owns output and must release it with pure_result_free(). */
typedef struct {
    pure_parser_status_t status;
    char *output;
    unsigned long output_len;
    unsigned long error_offset;
} pure_result_t;

/*
 Memory management:
 - create the parser with pure_parser_init
 - reset all variables & aliases with pure_parser_reset
 - release the memory with pure_parser_destroy

 PureParser instances are NOT thread-safe.
*/
void pure_parser_init(pure_parser_t *parser, const pure_parser_config_t *config);
void pure_parser_reset(pure_parser_t *parser);
void pure_parser_destroy(pure_parser_t *parser);

/*
 Variables management:
 - assign a variable value
 - discard a variable
*/
void pure_parser_assign_var(pure_parser_t *parser, const char *name, const char *value);
void pure_parser_discard_var(pure_parser_t *parser, const char *name);

/*
 Aliases management:
 - enable an alias
 - discard an alias
*/
void pure_parser_enable_alias(pure_parser_t *parser, const char *name);
void pure_parser_discard_alias(pure_parser_t *parser, const char *name);

/*
 Execute the formula. On success, *output is heap-allocated and owned by the caller.
 Release it with pure_parser_free_output(*output). Empty results set *output to NULL.
*/
void pure_parser_execute(pure_parser_t *parser, const char *formula, bool collapse_spaces, bool reset_on_finish, char **output, unsigned long *output_len);

/*
 Extended execution:
 - returns status, output, and error_offset in result
 - release result memory with pure_result_free()
*/
pure_parser_status_t pure_parser_execute_ex(pure_parser_t *parser, const char *formula, bool collapse_spaces, bool reset_on_finish, pure_result_t *result);
void pure_result_free(pure_result_t *result);
void pure_parser_free_output(char *output);

#ifdef __cplusplus
}
#endif

#endif /* pure_parser_h */
