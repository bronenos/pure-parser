package dev.bronenos.pureparser

/**
 * Parser token configuration.
 *
 * Two presets are provided:
 * - [standard] matches C API v2.0 `pure_parser_config_set_default()` (`$`, `[`, `]`, `##`, `:`).
 * - [kotlin] uses `@` as the element token so Kotlin string literals avoid `$` interpolation.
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

        /** Kotlin-friendly preset: same tokens as [standard] except `elementToken = "@"`. */
        val kotlin: PureParserConfig = standard.copy(
            elementToken = "@",
        )
    }
}
