package dev.bronenos.pureparser

import kotlinx.coroutines.await
import kotlin.js.Promise

internal actual external interface WebParserOwner

internal actual object WebPlatformBindings {
    actual suspend fun preloadBridge() {
        importBridge().await()
        jsBridgePreload().await()
    }

    actual fun createParser(config: PureParserConfig): WebParserOwner =
        webCreateParser(
            elementToken = config.elementToken,
            blockOpenerToken = config.blockOpenerToken,
            blockCloserToken = config.blockCloserToken,
            separatorToken = config.separatorToken,
            aliasToken = config.aliasToken,
            escapeToken = config.escapeToken.orEmpty(),
        )

    actual fun destroyParser(owner: WebParserOwner) = webDestroyParser(owner)

    actual fun reset(owner: WebParserOwner) = webReset(owner)

    actual fun assignVar(owner: WebParserOwner, name: String, value: String) = webAssignVar(owner, name, value)

    actual fun discardVar(owner: WebParserOwner, name: String) = webDiscardVar(owner, name)

    actual fun enableAlias(owner: WebParserOwner, name: String) = webEnableAlias(owner, name)

    actual fun discardAlias(owner: WebParserOwner, name: String) = webDiscardAlias(owner, name)

    actual fun executeEx(
        owner: WebParserOwner,
        formula: String,
        collapseSpaces: Boolean,
        resetOnFinish: Boolean,
    ): WebExecuteResult {
        val raw = webExecuteEx(owner, formula, collapseSpaces, resetOnFinish)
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
): WebParserOwner = definedExternally

private external fun webDestroyParser(owner: WebParserOwner): Unit = definedExternally
private external fun webReset(owner: WebParserOwner): Unit = definedExternally
private external fun webAssignVar(owner: WebParserOwner, name: String, value: String): Unit = definedExternally
private external fun webDiscardVar(owner: WebParserOwner, name: String): Unit = definedExternally
private external fun webEnableAlias(owner: WebParserOwner, name: String): Unit = definedExternally
private external fun webDiscardAlias(owner: WebParserOwner, name: String): Unit = definedExternally

private external fun webExecuteEx(
    owner: WebParserOwner,
    formula: String,
    collapseSpaces: Boolean,
    resetOnFinish: Boolean,
): dynamic = definedExternally

private fun importBridge(): Promise<dynamic> = js("import('pureparser-js/pure_parser_bridge.js')")

private fun jsBridgePreload(): Promise<Unit> = js("globalThis.pureParserBridgePreload()")
