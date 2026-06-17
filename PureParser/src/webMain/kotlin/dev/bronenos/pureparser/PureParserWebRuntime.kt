package dev.bronenos.pureparser

internal object PureParserWebRuntime {
    fun createParser(config: PureParserConfig): Int {
        PureParserWeb.ensureLoaded()

        return WebPlatformBindings.createParser(config).also { handle ->
            if (handle == 0) {
                error("Failed to initialize PureParser web handle")
            }
        }
    }

    fun destroyParser(parserPtr: Int) {
        WebPlatformBindings.destroyParser(parserPtr)
    }

    fun reset(parserPtr: Int) {
        WebPlatformBindings.reset(parserPtr)
    }

    fun assignVar(parserPtr: Int, name: String, value: String) {
        WebPlatformBindings.assignVar(parserPtr, name, value)
    }

    fun discardVar(parserPtr: Int, name: String) {
        WebPlatformBindings.discardVar(parserPtr, name)
    }

    fun enableAlias(parserPtr: Int, name: String) {
        WebPlatformBindings.enableAlias(parserPtr, name)
    }

    fun discardAlias(parserPtr: Int, name: String) {
        WebPlatformBindings.discardAlias(parserPtr, name)
    }

    fun executeEx(
        parserPtr: Int,
        formula: String,
        collapseSpaces: Boolean,
        resetOnFinish: Boolean,
    ): PureParserResult {
        return WebPlatformBindings.executeEx(parserPtr, formula, collapseSpaces, resetOnFinish).toPureParserResult()
    }
}

private fun WebExecuteResult.toPureParserResult(): PureParserResult {
    val status = when (status) {
        PURE_PARSER_STATUS_SUCCESS -> PureParserStatus.Success
        PURE_PARSER_STATUS_ERR_PARSE -> PureParserStatus.ParseError
        PURE_PARSER_STATUS_ERR_RESOLVE -> PureParserStatus.ResolveError
        else -> PureParserStatus.InvalidInput
    }

    val hasOffset = status == PureParserStatus.ParseError || status == PureParserStatus.ResolveError
    return PureParserResult(
        status = status,
        output = output,
        errorOffset = if (hasOffset) errorOffset else null,
    )
}

private const val PURE_PARSER_STATUS_SUCCESS = 0
private const val PURE_PARSER_STATUS_ERR_PARSE = 1
private const val PURE_PARSER_STATUS_ERR_RESOLVE = 2
