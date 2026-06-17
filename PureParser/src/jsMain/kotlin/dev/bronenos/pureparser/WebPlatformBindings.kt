package dev.bronenos.pureparser

import kotlinx.coroutines.await
import kotlin.js.Promise

internal actual object WebPlatformBindings {
    @Suppress("UNUSED_VARIABLE")
    private val initBridge: Unit = js("require('./pure_parser_bridge.js')")

    actual suspend fun preloadBridge() {
        jsBridgePreload().await()
    }

    actual fun createParser(config: PureParserConfig): Int =
        webCreateParser(
            elementToken = config.elementToken,
            blockOpenerToken = config.blockOpenerToken,
            blockCloserToken = config.blockCloserToken,
            separatorToken = config.separatorToken,
            aliasToken = config.aliasToken,
            escapeToken = config.escapeToken.orEmpty(),
        )

    actual fun destroyParser(parserPtr: Int) {
        webDestroyParser(parserPtr)
    }

    actual fun reset(parserPtr: Int) {
        webReset(parserPtr)
    }

    actual fun assignVar(parserPtr: Int, name: String, value: String) {
        webAssignVar(parserPtr, name, value)
    }

    actual fun discardVar(parserPtr: Int, name: String) {
        webDiscardVar(parserPtr, name)
    }

    actual fun enableAlias(parserPtr: Int, name: String) {
        webEnableAlias(parserPtr, name)
    }

    actual fun discardAlias(parserPtr: Int, name: String) {
        webDiscardAlias(parserPtr, name)
    }

    actual fun executeEx(
        parserPtr: Int,
        formula: String,
        collapseSpaces: Boolean,
        resetOnFinish: Boolean,
    ): WebExecuteResult {
        val raw = webExecuteEx(parserPtr, formula, collapseSpaces, resetOnFinish)
        return WebExecuteResult(
            status = raw.status as Int,
            output = raw.output as String,
            errorOffset = raw.errorOffset as Int,
        )
    }
}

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

private fun jsBridgePreload(): Promise<Unit> = js("globalThis.pureParserBridgePreload()")
