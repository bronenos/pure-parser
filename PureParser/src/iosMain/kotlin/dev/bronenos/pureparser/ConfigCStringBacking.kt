package dev.bronenos.pureparser

import dev.bronenos.pureparser.cinterop.pure_parser_config_set_default
import dev.bronenos.pureparser.cinterop.pure_parser_config_t
import kotlinx.cinterop.Arena
import kotlinx.cinterop.ByteVar
import kotlinx.cinterop.CPointer
import kotlinx.cinterop.ExperimentalForeignApi
import kotlinx.cinterop.addressOf
import kotlinx.cinterop.alloc
import kotlinx.cinterop.allocArray
import kotlinx.cinterop.ptr
import kotlinx.cinterop.usePinned
import platform.posix.memcpy

@OptIn(ExperimentalForeignApi::class)
internal class ConfigCStringBacking(
    config: PureParserConfig,
) {
    private val arena = Arena()

    private val cConfig = arena.alloc<pure_parser_config_t>().also { nativeConfig ->
        pure_parser_config_set_default(nativeConfig.ptr)
        nativeConfig.element_token = config.elementToken.toCString(arena)
        nativeConfig.block_opener_token = config.blockOpenerToken.toCString(arena)
        nativeConfig.block_closer_token = config.blockCloserToken.toCString(arena)
        nativeConfig.separator_token = config.separatorToken.toCString(arena)
        nativeConfig.alias_token = config.aliasToken.toCString(arena)
        nativeConfig.escape_token = (config.escapeToken ?: "").toCString(arena)
    }

    fun withConfig(block: (CPointer<pure_parser_config_t>) -> Unit) {
        block(cConfig.ptr)
    }

    fun dispose() {
        arena.clear()
    }
}

@OptIn(ExperimentalForeignApi::class)
private fun String.toCString(arena: Arena): CPointer<ByteVar> {
    val bytes = encodeToByteArray() + 0
    val array = arena.allocArray<ByteVar>(bytes.size)

    bytes.usePinned { pinned ->
        memcpy(array, pinned.addressOf(0), bytes.size.toULong())
    }
    
    return array
}
