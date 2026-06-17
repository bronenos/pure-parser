package dev.bronenos.pureparser

internal data class WebExecuteResult(
    val status: Int,
    val output: String,
    val errorOffset: Int,
)
