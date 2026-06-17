package dev.bronenos.pureparser

/**
 * Parser token configuration.
 *
 * Defaults match C API v2.0 `pure_parser_config_set_default()`:
 * `$`, `[`, `]`, `##`, `:`, and disabled escaping (`escapeToken = null`).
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
            elementToken = "$",
            blockOpenerToken = "[",
            blockCloserToken = "]",
            separatorToken = "##",
            aliasToken = ":",
            escapeToken = null,
        )
    }
}
