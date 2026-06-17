package dev.bronenos.pureparser

actual class PureParser actual constructor(
    config: PureParserConfig,
) {
    private val parser = WebParserCore(config)
    private var destroyed = false

    actual fun assign(variable: String, value: String?) {
        checkHandle()
        parser.assign(variable, value)
    }

    actual fun activate(alias: String, enabled: Boolean) {
        checkHandle()
        parser.activate(alias, enabled)
    }

    actual fun reset() {
        checkHandle()
        parser.reset()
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
        return parser.execute(formula, collapseSpaces, resetOnFinish)
    }

    internal fun destroyForTest() {
        destroy()
    }

    private fun destroy() {
        if (!destroyed) {
            destroyed = true
        }
    }

    private fun checkHandle() {
        check(!destroyed) { "PureParser wasm handle is not available" }
    }
}
