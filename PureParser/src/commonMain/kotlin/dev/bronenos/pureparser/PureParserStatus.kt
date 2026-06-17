package dev.bronenos.pureparser

/**
 * Execution status returned by [PureParser.executeEx].
 *
 * Mirrors C API v2.0 `pure_parser_status_t` and Swift [PureParserStatus].
 */
enum class PureParserStatus {
    Success,
    ParseError,
    ResolveError,
    InvalidInput,
}
