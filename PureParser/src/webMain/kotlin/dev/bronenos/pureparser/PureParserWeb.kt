package dev.bronenos.pureparser

object PureParserWeb {
    private var loaded = false

    suspend fun preload() {
        if (loaded) {
            return
        }

        WebPlatformBindings.preloadBridge()
        loaded = true
    }

    internal fun ensureLoaded() {
        check(loaded) { "Call PureParserWeb.preload() before creating PureParser on web targets" }
    }
}
