# PureParser C API

## Lifecycle

```mermaid
sequenceDiagram
    participant App
    participant Parser as pure_parser_t

    App->>Parser: pure_parser_config_set_default()
    App->>Parser: pure_parser_init()
    App->>Parser: pure_parser_assign_var() / pure_parser_enable_alias()
    App->>Parser: pure_parser_execute() or pure_parser_execute_ex()
    App->>Parser: pure_parser_free_output() or pure_result_free()
    App->>Parser: pure_parser_destroy()
```

## Ownership

- `pure_parser_execute()` and `pure_parser_execute_ex()` allocate `output` with `malloc` when the result is non-empty.
- The caller **must** release memory with `pure_parser_free_output()` or `pure_result_free()`.
- When the result is empty, `output` is set to `NULL`.
- `pure_parser_destroy()` must be called exactly once for each successful `pure_parser_init()`.
- Output lengths and error offsets use `unsigned long`, matching `pure_parser.h`.

## Thread safety

`pure_parser_t` is **not thread-safe**. Use one parser per thread or provide external synchronization.

## Basic usage

```c
pure_parser_config_t config;
pure_parser_config_set_default(&config);

pure_parser_t parser;
pure_parser_init(&parser, &config);

pure_parser_assign_var(&parser, "name", "Stan");

char *output = NULL;
unsigned long output_len = 0;
pure_parser_execute(&parser, "Hello, &name", true, true, &output, &output_len);

// use output / output_len
pure_parser_free_output(output);
pure_parser_destroy(&parser);
```

## Extended execution result

```c
pure_result_t result;
pure_parser_status_t status = pure_parser_execute_ex(&parser, formula, true, true, &result);

if (status == PURE_PARSER_STATUS_SUCCESS) {
    // result.output, result.output_len
} else if (status == PURE_PARSER_STATUS_ERR_RESOLVE) {
    // result.error_offset may point to the failure location
}

pure_result_free(&result);
```

`pure_result_free()` releases `result.output` when it is non-empty. Do not also call `pure_parser_free_output(result.output)` for the same result.

## Status codes

| Value | Meaning |
|-------|---------|
| `PURE_PARSER_STATUS_SUCCESS` | Parsed and resolved successfully |
| `PURE_PARSER_STATUS_ERR_PARSE` | Structural parse failure at root (empty output). Recoverable anomalies such as an unclosed `&[` are treated as literal text per [grammar.md](grammar.md) rule 7 and may still return `SUCCESS` when the root frame resolves. |
| `PURE_PARSER_STATUS_ERR_RESOLVE` | Parsed tree could not be fully resolved (`error_offset` points at the offending variable) |
| `PURE_PARSER_STATUS_ERR_INPUT` | Invalid input pointers, parser state, or output allocation failure |

## Escaping (opt-in)

Set `config.escape_token = "\\"` before `pure_parser_init()` to enable escaping.

| Sequence | Output |
|----------|--------|
| `\\&` | literal `&` |
| `\\[` | literal `[` |
| `\\]` | literal `]` |
| `\\##` | literal `##` |
| `\\:` | literal `:` |

Non-DSL escape sequences (for example `\\alpha`) are left unchanged.

When `escape_token` is empty or `NULL`, behavior matches v1.2.0.

## ABI compatibility

`pure_parser_config_t` gained the `escape_token` field in v1.3.0. Source-based consumers (SPM, CocoaPods, Makefile) must recompile; pre-1.3.0 binaries that pass `pure_parser_config_t` by value are not binary-compatible with v1.3.0 headers.

v2.0.0 introduces source-breaking renames:

| v1.x | v2.0.0 |
|------|--------|
| C++ `PureConfig` | `PureParserConfig` |
| C default-config initializer | `pure_parser_config_set_default()` |

Recompile all C/C++ consumers when upgrading to v2.0.0. Swift callers using only `PureParser()` remain source-compatible; new APIs (`PureParserConfig`, `reset()`) are additive.

## See also

- [README](../README.md) — install and quick examples for C, C++, Swift, and Kotlin.
- [Grammar](grammar.md) — DSL tokens, blocks, aliases, escaping, and resolution rules.
