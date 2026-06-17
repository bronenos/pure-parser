package dev.bronenos.pureparser

actual class PureParser actual constructor(
    config: PureParserConfig,
) {
    private var handle: Long = 0L
    private var destroyed = false

    init {
        handle = PureParserNative.nativeInit(
            elementToken = config.elementToken,
            blockOpenerToken = config.blockOpenerToken,
            blockCloserToken = config.blockCloserToken,
            separatorToken = config.separatorToken,
            aliasToken = config.aliasToken,
            escapeToken = config.escapeToken.orEmpty(),
        )

        if (handle == 0L) {
            error("Failed to initialize PureParser native handle")
        }
    }

    actual fun assign(variable: String, value: String?) {
        checkHandle()

        if (value == null) {
            PureParserNative.nativeDiscardVar(handle, variable)
        }
        else {
            PureParserNative.nativeAssignVar(handle, variable, value)
        }
    }

    actual fun activate(alias: String, enabled: Boolean) {
        checkHandle()

        if (enabled) {
            PureParserNative.nativeEnableAlias(handle, alias)
        }
         else {
            PureParserNative.nativeDiscardAlias(handle, alias)
        }
    }

    actual fun reset() {
        checkHandle()

        PureParserNative.nativeReset(handle)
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

        val nativeResult = PureParserNative.nativeExecuteEx(
            handle = handle,
            formula = formula,
            collapseSpaces = collapseSpaces,
            resetOnFinish = resetOnFinish,
        )
        
        return nativeResult.toPureParserResult()
    }

    @Suppress("ProtectedInFinal", "DEPRECATION")
    protected fun finalize() {
        destroy()
    }

    internal fun destroyForTest() {
        destroy()
    }

    private fun destroy() {
        if (!destroyed && handle != 0L) {
            PureParserNative.nativeDestroy(handle)
            handle = 0L
            destroyed = true
        }
    }

    private fun checkHandle() {
        check(!destroyed && handle != 0L) { "PureParser native handle is not available" }
    }
}

private fun NativeExecuteResult.toPureParserResult(): PureParserResult {
    val status = when (status) {
        PURE_PARSER_STATUS_SUCCESS -> PureParserStatus.Success
        PURE_PARSER_STATUS_ERR_PARSE -> PureParserStatus.ParseError
        PURE_PARSER_STATUS_ERR_RESOLVE -> PureParserStatus.ResolveError
        else -> PureParserStatus.InvalidInput
    }

    val hasOffset = status == PureParserStatus.ParseError || status == PureParserStatus.ResolveError
    val errorOffset = if (hasOffset) errorOffset.toInt() else null

    return PureParserResult(
        status = status,
        output = output,
        errorOffset = errorOffset,
    )
}

private const val PURE_PARSER_STATUS_SUCCESS = 0
private const val PURE_PARSER_STATUS_ERR_PARSE = 1
private const val PURE_PARSER_STATUS_ERR_RESOLVE = 2
