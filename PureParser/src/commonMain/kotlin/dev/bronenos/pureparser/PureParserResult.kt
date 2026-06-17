package dev.bronenos.pureparser

/**
 * Structured execution result from [PureParser.executeEx].
 *
 * [errorOffset] is set for [PureParserStatus.ParseError] and [PureParserStatus.ResolveError]
 * when the native engine can locate the offending position.
 */
data class PureParserResult(
    val status: PureParserStatus,
    val output: String,
    val errorOffset: Int?,
)
