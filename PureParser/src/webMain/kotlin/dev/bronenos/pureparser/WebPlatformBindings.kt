package dev.bronenos.pureparser

internal expect object WebPlatformBindings {
    suspend fun preloadBridge()

    fun createParser(config: PureParserConfig): Int

    fun destroyParser(parserPtr: Int)

    fun reset(parserPtr: Int)

    fun assignVar(parserPtr: Int, name: String, value: String)

    fun discardVar(parserPtr: Int, name: String)

    fun enableAlias(parserPtr: Int, name: String)

    fun discardAlias(parserPtr: Int, name: String)

    fun executeEx(
        parserPtr: Int,
        formula: String,
        collapseSpaces: Boolean,
        resetOnFinish: Boolean,
    ): WebExecuteResult
}
