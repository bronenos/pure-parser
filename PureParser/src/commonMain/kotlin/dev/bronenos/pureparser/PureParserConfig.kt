package dev.bronenos.pureparser

/**
 * Parser token configuration.
 *
 * [standard] matches `pure_parser_config_set_default()`.
 */
data class PureParserConfig(
    val elementToken: String,
    val blockOpenerToken: String,
    val blockCloserToken: String,
    val separatorToken: String,
    val aliasToken: String,
    val escapeToken: String? = null,
) {
    companion object {
        val standard: PureParserConfig = PureParserConfig(
            elementToken = "&",
            blockOpenerToken = "[",
            blockCloserToken = "]",
            separatorToken = "##",
            aliasToken = ":",
            escapeToken = null,
        )

        /** Source-compatible preset name; identical to [standard] since 3.0. */
        @Deprecated("Use PureParserConfig.standard instead.", ReplaceWith("PureParserConfig.standard"))
        val kotlin: PureParserConfig = standard
    }
}
