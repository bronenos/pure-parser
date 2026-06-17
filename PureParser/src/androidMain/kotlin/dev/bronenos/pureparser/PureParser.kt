package dev.bronenos.pureparser

actual class PureParser actual constructor(
    config: PureParserConfig,
) {
    actual fun assign(variable: String, value: String?) {
        notImplemented()
    }

    actual fun activate(alias: String, enabled: Boolean) {
        notImplemented()
    }

    actual fun reset() {
        notImplemented()
    }

    actual fun execute(
        formula: String,
        collapseSpaces: Boolean,
        resetOnFinish: Boolean,
    ): String {
        notImplemented()
    }

    actual fun executeEx(
        formula: String,
        collapseSpaces: Boolean,
        resetOnFinish: Boolean,
    ): PureParserResult {
        notImplemented()
    }

    private fun notImplemented(): Nothing = error("PureParser Android implementation is pending (Phase 2)")
}
