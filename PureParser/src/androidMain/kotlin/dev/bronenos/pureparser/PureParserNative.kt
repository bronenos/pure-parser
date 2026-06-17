package dev.bronenos.pureparser

internal data class NativeExecuteResult(
    val status: Int,
    val output: String,
    val errorOffset: Long,
)

internal object PureParserNative {
    init {
        System.loadLibrary("pure_parser")
    }

    @JvmStatic
    external fun nativeInit(
        elementToken: String,
        blockOpenerToken: String,
        blockCloserToken: String,
        separatorToken: String,
        aliasToken: String,
        escapeToken: String,
    ): Long

    @JvmStatic
    external fun nativeDestroy(handle: Long)

    @JvmStatic
    external fun nativeReset(handle: Long)

    @JvmStatic
    external fun nativeAssignVar(handle: Long, name: String, value: String)

    @JvmStatic
    external fun nativeDiscardVar(handle: Long, name: String)

    @JvmStatic
    external fun nativeEnableAlias(handle: Long, name: String)

    @JvmStatic
    external fun nativeDiscardAlias(handle: Long, name: String)

    @JvmStatic
    external fun nativeExecuteEx(
        handle: Long,
        formula: String,
        collapseSpaces: Boolean,
        resetOnFinish: Boolean,
    ): NativeExecuteResult
}
