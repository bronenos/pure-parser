package dev.bronenos.pureparser

import kotlinx.coroutines.await
import kotlin.js.Promise

internal actual external interface WebParserOwner

private fun wasmEnsureBridgeScript(): Promise<JsAny?> = js(
    """
    (function() {
      if (typeof globalThis.pureParserBridgePreload === 'function') {
        return Promise.resolve();
      }
      return new Promise(function(resolve, reject) {
        var script = document.createElement('script');
        script.src = globalThis.__karma__ ? '/base/kotlin/pure_parser_bridge.js' : 'kotlin/pure_parser_bridge.js';
        script.onload = function() { resolve(); };
        script.onerror = function() {
          reject(new Error('Failed to load pure_parser_bridge.js from ' + script.src));
        };
        document.head.appendChild(script);
      });
    })()
    """,
)

private fun wasmBridgePreload(): Promise<JsAny?> = js("globalThis.pureParserBridgePreload()")

private fun wasmCreateParser(
    elementToken: String,
    blockOpenerToken: String,
    blockCloserToken: String,
    separatorToken: String,
    aliasToken: String,
    escapeToken: String,
): WebParserOwner = js("globalThis.webCreateParser(elementToken, blockOpenerToken, blockCloserToken, separatorToken, aliasToken, escapeToken)")

private fun wasmDestroyParser(owner: WebParserOwner): Unit = js("globalThis.webDestroyParser(owner)")

private fun wasmReset(owner: WebParserOwner): Unit = js("globalThis.webReset(owner)")

private fun wasmAssignVar(owner: WebParserOwner, name: String, value: String): Unit =
    js("globalThis.webAssignVar(owner, name, value)")

private fun wasmDiscardVar(owner: WebParserOwner, name: String): Unit =
    js("globalThis.webDiscardVar(owner, name)")

private fun wasmEnableAlias(owner: WebParserOwner, name: String): Unit =
    js("globalThis.webEnableAlias(owner, name)")

private fun wasmDiscardAlias(owner: WebParserOwner, name: String): Unit =
    js("globalThis.webDiscardAlias(owner, name)")

private fun wasmCacheExecuteEx(
    owner: WebParserOwner,
    formula: String,
    collapseSpaces: Boolean,
    resetOnFinish: Boolean,
): Int = js("globalThis.webCacheExecuteEx(owner, formula, collapseSpaces, resetOnFinish)")

private fun wasmCachedOutput(): String = js("globalThis.webCachedExecuteOutput()")

private fun wasmCachedErrorOffset(): Int = js("globalThis.webCachedExecuteErrorOffset()")

internal actual object WebPlatformBindings {
    actual suspend fun preloadBridge() {
        wasmEnsureBridgeScript().await<JsAny?>()
        wasmBridgePreload().await<JsAny?>()
    }

    actual fun createParser(config: PureParserConfig): WebParserOwner =
        wasmCreateParser(
            config.elementToken,
            config.blockOpenerToken,
            config.blockCloserToken,
            config.separatorToken,
            config.aliasToken,
            config.escapeToken.orEmpty(),
        )

    actual fun destroyParser(owner: WebParserOwner) = wasmDestroyParser(owner)

    actual fun reset(owner: WebParserOwner) = wasmReset(owner)

    actual fun assignVar(owner: WebParserOwner, name: String, value: String) = wasmAssignVar(owner, name, value)

    actual fun discardVar(owner: WebParserOwner, name: String) = wasmDiscardVar(owner, name)

    actual fun enableAlias(owner: WebParserOwner, name: String) = wasmEnableAlias(owner, name)

    actual fun discardAlias(owner: WebParserOwner, name: String) = wasmDiscardAlias(owner, name)

    actual fun executeEx(
        owner: WebParserOwner,
        formula: String,
        collapseSpaces: Boolean,
        resetOnFinish: Boolean,
    ): WebExecuteResult {
        val status = wasmCacheExecuteEx(owner, formula, collapseSpaces, resetOnFinish)
        return WebExecuteResult(
            status = status,
            output = wasmCachedOutput(),
            errorOffset = wasmCachedErrorOffset(),
        )
    }
}
