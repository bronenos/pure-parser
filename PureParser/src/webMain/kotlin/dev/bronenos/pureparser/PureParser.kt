package dev.bronenos.pureparser

actual class PureParser actual constructor(
    config: PureParserConfig,
) {
    // Keep the actual JS registry target in the Kotlin object (also on Wasm).
    private val owner = PureParserWebRuntime.createParser(config)

    actual fun assign(variable: String, value: String?) {
        if (value == null) {
            PureParserWebRuntime.discardVar(owner, variable)
        }
        else {
            PureParserWebRuntime.assignVar(owner, variable, value)
        }
    }

    actual fun activate(alias: String, enabled: Boolean) {
        if (enabled) {
            PureParserWebRuntime.enableAlias(owner, alias)
        }
        else {
            PureParserWebRuntime.discardAlias(owner, alias)
        }
    }

    actual fun reset() {
        PureParserWebRuntime.reset(owner)
    }

    actual fun execute(
        formula: String,
        collapseSpaces: Boolean,
        resetOnFinish: Boolean,
    ): String = executeEx(formula, collapseSpaces, resetOnFinish).output

    actual fun executeEx(
        formula: String,
        collapseSpaces: Boolean,
        resetOnFinish: Boolean,
    ): PureParserResult = PureParserWebRuntime.executeEx(owner, formula, collapseSpaces, resetOnFinish)

    internal fun destroyForTest() {
        PureParserWebRuntime.destroyParser(owner)
    }
}
