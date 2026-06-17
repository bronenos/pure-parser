package dev.bronenos.pureparser

/**
 * DSL-based string templating engine for localization and conditional text.
 *
 * Mirrors Swift `PureParser` API and C API v2.0 (`pure_parser.h`).
 *
 * **Thread safety:** [PureParser] is **not thread-safe**. Use one instance per thread
 * or provide external synchronization.
 */
expect class PureParser(config: PureParserConfig = PureParserConfig.standard) {
    /**
     * Assigns [value] to [variable], or clears it when [value] is `null`.
     */
    fun assign(variable: String, value: String?)

    /**
     * Enables or disables the named alias.
     */
    fun activate(alias: String, enabled: Boolean)

    /**
     * Clears all assigned variables and enabled aliases.
     */
    fun reset()

    /**
     * Executes [formula] and returns the output string.
     *
     * @param collapseSpaces Collapse repeated whitespace and trim ends when `true`.
     * @param resetOnFinish Clear variables and aliases after execution when `true`.
     */
    fun execute(
        formula: String,
        collapseSpaces: Boolean = true,
        resetOnFinish: Boolean = true,
    ): String

    /**
     * Executes [formula] and returns structured status, output, and optional error offset.
     */
    fun executeEx(
        formula: String,
        collapseSpaces: Boolean = true,
        resetOnFinish: Boolean = true,
    ): PureParserResult
}
