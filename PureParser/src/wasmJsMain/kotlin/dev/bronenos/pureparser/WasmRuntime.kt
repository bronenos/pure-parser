package dev.bronenos.pureparser

/**
 * Lazy loader and FFI bridge for the prebuilt Emscripten module in wasmJsMain/resources.
 */
internal object WasmRuntime {
    private const val PURE_PARSER_STATUS_SUCCESS = 0
    private const val PURE_PARSER_STATUS_ERR_PARSE = 1
    private const val PURE_PARSER_STATUS_ERR_RESOLVE = 2

    fun createParser(config: PureParserConfig): Int {
        return wasmCreateParser(
            config.elementToken,
            config.blockOpenerToken,
            config.blockCloserToken,
            config.separatorToken,
            config.aliasToken,
            config.escapeToken.orEmpty(),
        )
    }

    fun destroyParser(parserPtr: Int) {
        wasmDestroyParser(parserPtr)
    }

    fun reset(parserPtr: Int) {
        wasmReset(parserPtr)
    }

    fun assignVar(parserPtr: Int, name: String, value: String) {
        wasmAssignVar(parserPtr, name, value)
    }

    fun discardVar(parserPtr: Int, name: String) {
        wasmDiscardVar(parserPtr, name)
    }

    fun enableAlias(parserPtr: Int, name: String) {
        wasmEnableAlias(parserPtr, name)
    }

    fun discardAlias(parserPtr: Int, name: String) {
        wasmDiscardAlias(parserPtr, name)
    }

    fun executeEx(
        parserPtr: Int,
        formula: String,
        collapseSpaces: Boolean,
        resetOnFinish: Boolean,
    ): PureParserResult {
        val statusCode = wasmExecuteExStatus(parserPtr, formula, collapseSpaces, resetOnFinish)
        val status = when (statusCode) {
            PURE_PARSER_STATUS_SUCCESS -> PureParserStatus.Success
            PURE_PARSER_STATUS_ERR_PARSE -> PureParserStatus.ParseError
            PURE_PARSER_STATUS_ERR_RESOLVE -> PureParserStatus.ResolveError
            else -> PureParserStatus.InvalidInput
        }
        val hasOffset = status == PureParserStatus.ParseError || status == PureParserStatus.ResolveError
        return PureParserResult(
            status = status,
            output = wasmLastOutput(),
            errorOffset = if (hasOffset) wasmLastErrorOffset() else null,
        )
    }
}

@Suppress("UNUSED_VARIABLE")
private val initPureParserBridge: Int = js(
    """
    (() => {
        if (globalThis.__pureParserBridgeInstance) return 0;
        const factory = require('./pure_parser.js');
        const module = factory();
        if (module && typeof module.then === 'function') {
            throw new Error('PureParser Emscripten module must be built with synchronous initialization');
        }
        const bridge = {
            module,
            string(value) {
                const length = module.lengthBytesUTF8(value) + 1;
                const ptr = module._malloc(length);
                module.stringToUTF8(value, ptr, length);
                return ptr;
            },
            createParser(elementToken, blockOpenerToken, blockCloserToken, separatorToken, aliasToken, escapeToken) {
                const parserPtr = module._malloc(4);
                const configPtr = module._malloc(24);
                [elementToken, blockOpenerToken, blockCloserToken, separatorToken, aliasToken, escapeToken].forEach((value, index) => {
                    module.setValue(configPtr + index * 4, this.string(value), 'i32');
                });
                try {
                    module._pure_parser_init(parserPtr, configPtr);
                    return parserPtr;
                } finally {
                    for (let index = 0; index < 6; index++) {
                        const fieldPtr = module.getValue(configPtr + index * 4, 'i32');
                        if (fieldPtr) module._free(fieldPtr);
                    }
                    module._free(configPtr);
                }
            },
            destroyParser(parserPtr) {
                module._pure_parser_destroy(parserPtr);
                module._free(parserPtr);
            },
            withStrings(values, body) {
                const pointers = values.map((value) => this.string(value));
                try {
                    return body(pointers);
                } finally {
                    pointers.forEach((ptr) => module._free(ptr));
                }
            },
            executeEx(parserPtr, formula, collapseSpaces, resetOnFinish) {
                return this.withStrings([formula], (p) => {
                    const resultPtr = module._malloc(16);
                    try {
                        const status = module._pure_parser_execute_ex(parserPtr, p[0], collapseSpaces ? 1 : 0, resetOnFinish ? 1 : 0, resultPtr);
                        const outputPtr = module.getValue(resultPtr + 4, 'i32');
                        const outputLen = module.getValue(resultPtr + 8, 'i32');
                        globalThis.__pureParserLastOutput = outputPtr && outputLen > 0 ? module.UTF8ToString(outputPtr) : '';
                        globalThis.__pureParserLastErrorOffset = module.getValue(resultPtr + 12, 'i32');
                        return status;
                    } finally {
                        module._pure_result_free(resultPtr);
                        module._free(resultPtr);
                    }
                });
            }
        };
        globalThis.__pureParserBridgeInstance = bridge;
        return 0;
    })()
    """,
)

private fun wasmCreateParser(
    elementToken: String,
    blockOpenerToken: String,
    blockCloserToken: String,
    separatorToken: String,
    aliasToken: String,
    escapeToken: String,
): Int = js("globalThis.__pureParserBridgeInstance.createParser(elementToken, blockOpenerToken, blockCloserToken, separatorToken, aliasToken, escapeToken)")

private fun wasmDestroyParser(parserPtr: Int): Unit = js("globalThis.__pureParserBridgeInstance.destroyParser(parserPtr)")

private fun wasmReset(parserPtr: Int): Unit = js("globalThis.__pureParserBridgeInstance.module._pure_parser_reset(parserPtr)")

private fun wasmAssignVar(parserPtr: Int, name: String, value: String): Unit =
    js("globalThis.__pureParserBridgeInstance.withStrings([name, value], (p) => globalThis.__pureParserBridgeInstance.module._pure_parser_assign_var(parserPtr, p[0], p[1]))")

private fun wasmDiscardVar(parserPtr: Int, name: String): Unit =
    js("globalThis.__pureParserBridgeInstance.withStrings([name], (p) => globalThis.__pureParserBridgeInstance.module._pure_parser_discard_var(parserPtr, p[0]))")

private fun wasmEnableAlias(parserPtr: Int, name: String): Unit =
    js("globalThis.__pureParserBridgeInstance.withStrings([name], (p) => globalThis.__pureParserBridgeInstance.module._pure_parser_enable_alias(parserPtr, p[0]))")

private fun wasmDiscardAlias(parserPtr: Int, name: String): Unit =
    js("globalThis.__pureParserBridgeInstance.withStrings([name], (p) => globalThis.__pureParserBridgeInstance.module._pure_parser_discard_alias(parserPtr, p[0]))")

private fun wasmExecuteExStatus(
    parserPtr: Int,
    formula: String,
    collapseSpaces: Boolean,
    resetOnFinish: Boolean,
): Int = js("globalThis.__pureParserBridgeInstance.executeEx(parserPtr, formula, collapseSpaces, resetOnFinish)")

private fun wasmLastOutput(): String = js("globalThis.__pureParserLastOutput || ''")

private fun wasmLastErrorOffset(): Int = js("globalThis.__pureParserLastErrorOffset || 0")
