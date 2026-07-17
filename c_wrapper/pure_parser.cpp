//
//  pure_parser.cpp
//  PureParser
//
//  Copyright © 2019-2026 bronenos All rights reserved.
//  <For detailed info about how this parser works, please refer to README.md file>
//

#include "pure_parser.h"
#include "../cpp_src/PureParser.hpp"
#include <cstring>
#include <cstdlib>
#include <string>

static inline PureParser* get_impl(pure_parser_t *parser);
static PureParserConfig make_config(const pure_parser_config_t *config);
static pure_parser_status_t to_c_status(PureParserStatus status);
static bool write_output_buffer(const std::string &result, char **output, unsigned long *output_len);
static void write_result_buffer(const PureResult &result, pure_result_t *output);

void pure_parser_config_set_default(pure_parser_config_t *config) {
    config->element_token = kPureParserDefaultElementToken;
    config->block_opener_token = kPureParserDefaultBlockOpenerToken;
    config->block_closer_token = kPureParserDefaultBlockCloserToken;
    config->separator_token = kPureParserDefaultSeparatorToken;
    config->alias_token = kPureParserDefaultAliasToken;
    config->escape_token = "";
}

void pure_parser_init(pure_parser_t *parser, const pure_parser_config_t *config) {
    parser->impl = new PureParser(make_config(config));
}

void pure_parser_reset(pure_parser_t *parser) {
    get_impl(parser)->reset();
}

void pure_parser_destroy(pure_parser_t *parser) {
    delete get_impl(parser);
    parser->impl = NULL;
}

void pure_parser_assign_var(pure_parser_t *parser, const char *name, const char *value) {
    get_impl(parser)->assignVariable(name, value);
}

void pure_parser_discard_var(pure_parser_t *parser, const char *name) {
    get_impl(parser)->discardVariable(name);
}

void pure_parser_enable_alias(pure_parser_t *parser, const char *name) {
    get_impl(parser)->enableAlias(name);
}

void pure_parser_discard_alias(pure_parser_t *parser, const char *name) {
    get_impl(parser)->disableAlias(name);
}

void pure_parser_execute(pure_parser_t *parser, const char *formula, bool collapse_spaces, bool reset_on_finish, char **output, unsigned long *output_len) {
    if (output) {
        *output = NULL;
    }

    if (output_len) {
        *output_len = 0;
    }

    const std::string result = get_impl(parser)->execute(formula, collapse_spaces, reset_on_finish);
    write_output_buffer(result, output, output_len);
}

pure_parser_status_t pure_parser_execute_ex(pure_parser_t *parser, const char *formula, bool collapse_spaces, bool reset_on_finish, pure_result_t *result) {
    if (result) {
        result->status = PURE_PARSER_STATUS_ERR_INPUT;
        result->output = NULL;
        result->output_len = 0;
        result->error_offset = 0;
    }

    const PureResult parsed = get_impl(parser)->executeEx(formula, collapse_spaces, reset_on_finish);
    if (result) {
        write_result_buffer(parsed, result);
        return result->status;
    }

    return to_c_status(parsed.status);
}

void pure_result_free(pure_result_t *result) {
    if (result == NULL) {
        return;
    }

    pure_parser_free_output(result->output);
    result->output = NULL;
    result->output_len = 0;
}

void pure_parser_free_output(char *output) {
    free(output);
}

static inline PureParser* get_impl(pure_parser_t *parser) {
    return static_cast<PureParser *>(parser->impl);
}

static PureParserConfig make_config(const pure_parser_config_t *config) {
    pure_parser_config_t defaults;
    pure_parser_config_set_default(&defaults);

    if (config == NULL) {
        return PureParserConfig {};
    }

    PureParserConfig impl_config;
    impl_config.element_token = config->element_token ? config->element_token : defaults.element_token;
    impl_config.block_opener_token = config->block_opener_token ? config->block_opener_token : defaults.block_opener_token;
    impl_config.block_closer_token = config->block_closer_token ? config->block_closer_token : defaults.block_closer_token;
    impl_config.separator_token = config->separator_token ? config->separator_token : defaults.separator_token;
    impl_config.alias_token = config->alias_token ? config->alias_token : defaults.alias_token;
    impl_config.escape_token = config->escape_token ? config->escape_token : defaults.escape_token;
    return impl_config;
}

static pure_parser_status_t to_c_status(PureParserStatus status) {
    switch (status) {
        case PureParserStatus::Success: return PURE_PARSER_STATUS_SUCCESS;
        case PureParserStatus::ParseError: return PURE_PARSER_STATUS_ERR_PARSE;
        case PureParserStatus::ResolveError: return PURE_PARSER_STATUS_ERR_RESOLVE;
        case PureParserStatus::InvalidInput: return PURE_PARSER_STATUS_ERR_INPUT;
    }

    return PURE_PARSER_STATUS_ERR_INPUT;
}

static bool write_output_buffer(const std::string &result, char **output, unsigned long *output_len) {
    const size_t result_len = result.size();

    if (output) {
        *output = NULL;
    }

    if (result_len > 0) {
        char *buffer = static_cast<char *>(malloc(result_len + 1));
        if (!buffer) {
            if (output_len) {
                *output_len = 0;
            }
            return false;
        }

        memcpy(buffer, result.data(), result_len);
        buffer[result_len] = 0x00;
        if (output) {
            *output = buffer;
        }
    }

    if (output_len) {
        *output_len = result_len;
    }

    return true;
}

static void write_result_buffer(const PureResult &result, pure_result_t *output) {
    output->status = to_c_status(result.status);
    output->error_offset = static_cast<unsigned long>(result.error_offset);
    output->output = NULL;
    output->output_len = 0;

    if (!write_output_buffer(result.output, &output->output, &output->output_len)) {
        output->status = PURE_PARSER_STATUS_ERR_INPUT;
        output->error_offset = 0;
    }
}
