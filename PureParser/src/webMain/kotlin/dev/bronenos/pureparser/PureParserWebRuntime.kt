package dev.bronenos.pureparser

internal object PureParserWebRuntime {
    fun createParser(config: PureParserConfig): WebParserOwner {
        PureParserWeb.ensureLoaded()
        return WebPlatformBindings.createParser(config)
    }

    fun destroyParser(owner: WebParserOwner) {
        WebPlatformBindings.destroyParser(owner)
    }

    fun reset(owner: WebParserOwner) {
        WebPlatformBindings.reset(owner)
    }

    fun assignVar(owner: WebParserOwner, name: String, value: String) {
        WebPlatformBindings.assignVar(owner, name, value)
    }

    fun discardVar(owner: WebParserOwner, name: String) {
        WebPlatformBindings.discardVar(owner, name)
    }

    fun enableAlias(owner: WebParserOwner, name: String) {
        WebPlatformBindings.enableAlias(owner, name)
    }

    fun discardAlias(owner: WebParserOwner, name: String) {
        WebPlatformBindings.discardAlias(owner, name)
    }

    fun executeEx(
        owner: WebParserOwner,
        formula: String,
        collapseSpaces: Boolean,
        resetOnFinish: Boolean,
    ): PureParserResult {
        return WebPlatformBindings.executeEx(owner, formula, collapseSpaces, resetOnFinish).toPureParserResult()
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
