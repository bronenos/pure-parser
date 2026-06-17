package dev.bronenos.pureparser

actual suspend fun prepareParserTests() {
    PureParserWeb.preload()
}
