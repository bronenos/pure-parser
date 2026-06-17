package dev.bronenos.pureparser

import java.nio.file.Files
import java.util.concurrent.atomic.AtomicBoolean

/**
 * Extracts the platform-specific JNI library from the JAR classpath and loads it
 * without requiring consumers to set `java.library.path`.
 */
internal object NativeLibraryLoader {
    private val loaded = AtomicBoolean(false)

    fun load() {
        if (!loaded.compareAndSet(false, true)) {
            return
        }

        val platformId = detectPlatformId()
        val libraryFileName = libraryFileNameFor(platformId)
        val resourcePath = "/natives/$platformId/$libraryFileName"
        val stream = NativeLibraryLoader::class.java.getResourceAsStream(resourcePath)
            ?: throw UnsatisfiedLinkError("PureParser native library not found in classpath: $resourcePath")

        val suffix = when {
            libraryFileName.endsWith(".dylib") -> ".dylib"
            libraryFileName.endsWith(".so") -> ".so"
            libraryFileName.endsWith(".dll") -> ".dll"
            else -> ".tmp"
        }

        val tempFile = Files.createTempFile("pure_parser_", suffix).toFile()
        tempFile.deleteOnExit()
        stream.use { input ->
            tempFile.outputStream().use { output ->
                input.copyTo(output)
            }
        }
        tempFile.setReadable(true, false)
        tempFile.setWritable(true, true)
        tempFile.setExecutable(true, true)

        System.load(tempFile.absolutePath)
    }

    private fun detectPlatformId(): String {
        val os = System.getProperty("os.name").lowercase()
        val arch = System.getProperty("os.arch").lowercase()

        return when {
            os.contains("mac") || os.contains("darwin") -> when (arch) {
                "aarch64", "arm64" -> "macos-arm64"
                "x86_64", "amd64" -> "macos-x64"
                else -> error("Unsupported macOS architecture: $arch")
            }
            os.contains("linux") -> when (arch) {
                "x86_64", "amd64" -> "linux-x64"
                else -> error("Unsupported Linux architecture: $arch")
            }
            os.contains("windows") -> when (arch) {
                "x86_64", "amd64" -> "windows-x64"
                else -> error("Unsupported Windows architecture: $arch")
            }
            else -> error("Unsupported OS: $os")
        }
    }

    private fun libraryFileNameFor(platformId: String): String = when {
        platformId.startsWith("windows") -> "pure_parser.dll"
        platformId.startsWith("macos") -> "libpure_parser.dylib"
        else -> "libpure_parser.so"
    }
}
