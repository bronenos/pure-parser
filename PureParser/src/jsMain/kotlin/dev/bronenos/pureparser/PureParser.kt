package dev.bronenos.pureparser

actual class PureParser actual constructor(
    config: PureParserConfig,
) {
    private var handle: Int = 0
    private var destroyed = false

    init {
        PureParserWeb.ensureLoaded()
        handle = PureParserWebRuntime.createParser(config)
    }

    actual fun assign(variable: String, value: String?) {
        checkHandle()

        if (value == null) {
            PureParserWebRuntime.discardVar(handle, variable)
        }
        else {
            PureParserWebRuntime.assignVar(handle, variable, value)
        }
    }

    actual fun activate(alias: String, enabled: Boolean) {
        checkHandle()

        if (enabled) {
            PureParserWebRuntime.enableAlias(handle, alias)
        }
        else {
            PureParserWebRuntime.discardAlias(handle, alias)
        }
    }

    actual fun reset() {
        checkHandle()
        PureParserWebRuntime.reset(handle)
    }

    actual fun execute(
        formula: String,
        collapseSpaces: Boolean,
        resetOnFinish: Boolean,
    ): String {
        return executeEx(formula, collapseSpaces, resetOnFinish).output
    }

    actual fun executeEx(
        formula: String,
        collapseSpaces: Boolean,
        resetOnFinish: Boolean,
    ): PureParserResult {
        checkHandle()
        return PureParserWebRuntime.executeEx(handle, formula, collapseSpaces, resetOnFinish)
    }

    internal fun destroyForTest() {
        destroy()
    }

    private fun destroy() {
        if (!destroyed && handle != 0) {
            PureParserWebRuntime.destroyParser(handle)
            handle = 0
            destroyed = true
        }
    }

    private fun checkHandle() {
        check(!destroyed && handle != 0) { "PureParser web handle is not available" }
    }
}
