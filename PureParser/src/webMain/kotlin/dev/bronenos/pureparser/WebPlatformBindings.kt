package dev.bronenos.pureparser

internal expect interface WebParserOwner

internal expect object WebPlatformBindings {
    suspend fun preloadBridge()

    fun createParser(config: PureParserConfig): WebParserOwner

    fun destroyParser(owner: WebParserOwner)

    fun reset(owner: WebParserOwner)

    fun assignVar(owner: WebParserOwner, name: String, value: String)

    fun discardVar(owner: WebParserOwner, name: String)

    fun enableAlias(owner: WebParserOwner, name: String)

    fun discardAlias(owner: WebParserOwner, name: String)

    fun executeEx(
        owner: WebParserOwner,
        formula: String,
        collapseSpaces: Boolean,
        resetOnFinish: Boolean,
    ): WebExecuteResult
}
