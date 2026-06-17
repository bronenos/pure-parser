package dev.bronenos.pureparser

import kotlinx.coroutines.await
import kotlin.js.Promise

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
): Int = js("globalThis.webCreateParser(elementToken, blockOpenerToken, blockCloserToken, separatorToken, aliasToken, escapeToken)")

private fun wasmDestroyParser(parserPtr: Int): Unit = js("globalThis.webDestroyParser(parserPtr)")

private fun wasmReset(parserPtr: Int): Unit = js("globalThis.webReset(parserPtr)")

private fun wasmAssignVar(parserPtr: Int, name: String, value: String): Unit =
    js("globalThis.webAssignVar(parserPtr, name, value)")

private fun wasmDiscardVar(parserPtr: Int, name: String): Unit =
    js("globalThis.webDiscardVar(parserPtr, name)")

private fun wasmEnableAlias(parserPtr: Int, name: String): Unit =
    js("globalThis.webEnableAlias(parserPtr, name)")

private fun wasmDiscardAlias(parserPtr: Int, name: String): Unit =
    js("globalThis.webDiscardAlias(parserPtr, name)")

private fun wasmCacheExecuteEx(
    parserPtr: Int,
    formula: String,
    collapseSpaces: Boolean,
    resetOnFinish: Boolean,
): Int = js("globalThis.webCacheExecuteEx(parserPtr, formula, collapseSpaces, resetOnFinish)")

private fun wasmCachedOutput(): String = js("globalThis.webCachedExecuteOutput()")

private fun wasmCachedErrorOffset(): Int = js("globalThis.webCachedExecuteErrorOffset()")

internal actual object WebPlatformBindings {
    actual suspend fun preloadBridge() {
        wasmEnsureBridgeScript().await<JsAny?>()
        wasmBridgePreload().await<JsAny?>()
    }

    actual fun createParser(config: PureParserConfig): Int =
        wasmCreateParser(
            config.elementToken,
            config.blockOpenerToken,
            config.blockCloserToken,
            config.separatorToken,
            config.aliasToken,
            config.escapeToken.orEmpty(),
        )

    actual fun destroyParser(parserPtr: Int) {
        wasmDestroyParser(parserPtr)
    }

    actual fun reset(parserPtr: Int) {
        wasmReset(parserPtr)
    }

    actual fun assignVar(parserPtr: Int, name: String, value: String) {
        wasmAssignVar(parserPtr, name, value)
    }

    actual fun discardVar(parserPtr: Int, name: String) {
        wasmDiscardVar(parserPtr, name)
    }

    actual fun enableAlias(parserPtr: Int, name: String) {
        wasmEnableAlias(parserPtr, name)
    }

    actual fun discardAlias(parserPtr: Int, name: String) {
        wasmDiscardAlias(parserPtr, name)
    }

    actual fun executeEx(
        parserPtr: Int,
        formula: String,
        collapseSpaces: Boolean,
        resetOnFinish: Boolean,
    ): WebExecuteResult {
        val status = wasmCacheExecuteEx(parserPtr, formula, collapseSpaces, resetOnFinish)
        return WebExecuteResult(
            status = status,
            output = wasmCachedOutput(),
            errorOffset = wasmCachedErrorOffset(),
        )
    }
}
