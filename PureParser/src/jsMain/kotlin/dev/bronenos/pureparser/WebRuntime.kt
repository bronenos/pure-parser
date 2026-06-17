package dev.bronenos.pureparser

internal object WebRuntime {
    fun createParser(config: PureParserConfig): Int {
        initPureParserBridge
        return webCreateParser(
            config.elementToken,
            config.blockOpenerToken,
            config.blockCloserToken,
            config.separatorToken,
            config.aliasToken,
            config.escapeToken.orEmpty(),
        )
    }

    fun destroyParser(parserPtr: Int) {
        webDestroyParser(parserPtr)
    }

    fun reset(parserPtr: Int) {
        webReset(parserPtr)
    }

    fun assignVar(parserPtr: Int, name: String, value: String) {
        webAssignVar(parserPtr, name, value)
    }

    fun discardVar(parserPtr: Int, name: String) {
        webDiscardVar(parserPtr, name)
    }

    fun enableAlias(parserPtr: Int, name: String) {
        webEnableAlias(parserPtr, name)
    }

    fun discardAlias(parserPtr: Int, name: String) {
        webDiscardAlias(parserPtr, name)
    }

    fun executeEx(
        parserPtr: Int,
        formula: String,
        collapseSpaces: Boolean,
        resetOnFinish: Boolean,
    ): PureParserResult {
        val raw = webExecuteEx(parserPtr, formula, collapseSpaces, resetOnFinish)
        val status = when (raw.status as Int) {
            PURE_PARSER_STATUS_SUCCESS -> PureParserStatus.Success
            PURE_PARSER_STATUS_ERR_PARSE -> PureParserStatus.ParseError
            PURE_PARSER_STATUS_ERR_RESOLVE -> PureParserStatus.ResolveError
            else -> PureParserStatus.InvalidInput
        }
        val hasOffset = status == PureParserStatus.ParseError || status == PureParserStatus.ResolveError
        return PureParserResult(
            status = status,
            output = raw.output as String,
            errorOffset = if (hasOffset) raw.errorOffset as Int else null,
        )
    }
}

private const val PURE_PARSER_STATUS_SUCCESS = 0
private const val PURE_PARSER_STATUS_ERR_PARSE = 1
private const val PURE_PARSER_STATUS_ERR_RESOLVE = 2

@Suppress("UNUSED_VARIABLE")
private val initPureParserBridge: Unit = js("require('./pure_parser_bridge.js')")

private external fun webCreateParser(
    elementToken: String,
    blockOpenerToken: String,
    blockCloserToken: String,
    separatorToken: String,
    aliasToken: String,
    escapeToken: String,
): Int = definedExternally

private external fun webDestroyParser(parserPtr: Int): Unit = definedExternally
private external fun webReset(parserPtr: Int): Unit = definedExternally
private external fun webAssignVar(parserPtr: Int, name: String, value: String): Unit = definedExternally
private external fun webDiscardVar(parserPtr: Int, name: String): Unit = definedExternally
private external fun webEnableAlias(parserPtr: Int, name: String): Unit = definedExternally
private external fun webDiscardAlias(parserPtr: Int, name: String): Unit = definedExternally

private external fun webExecuteEx(
    parserPtr: Int,
    formula: String,
    collapseSpaces: Boolean,
    resetOnFinish: Boolean,
): dynamic = definedExternally
