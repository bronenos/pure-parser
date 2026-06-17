package dev.bronenos.pureparser

internal class WebParserCore(
    private val config: PureParserConfig,
) {
    private val variables = mutableMapOf<String, String>()
    private val aliases = mutableSetOf<String>()

    fun assign(variable: String, value: String?) {
        if (value == null) {
            variables.remove(variable)
        } else {
            variables[variable] = value
        }
    }

    fun activate(alias: String, enabled: Boolean) {
        if (enabled) {
            aliases.add(alias)
        } else {
            aliases.remove(alias)
        }
    }

    fun reset() {
        variables.clear()
        aliases.clear()
    }

    fun execute(formula: String, collapseSpaces: Boolean, resetOnFinish: Boolean): PureParserResult {
        val result = resolveFrame(formula, 0, formula.length)
        if (resetOnFinish) {
            reset()
        }

        val output = if (result.valid) result.output else ""
        return PureParserResult(
            status = if (result.valid) PureParserStatus.Success else PureParserStatus.ResolveError,
            output = if (collapseSpaces) output.collapseSpaces() else output,
            errorOffset = if (result.valid) null else result.errorOffset,
        )
    }

    private fun resolveFrame(source: String, start: Int, end: Int): FrameResult {
        val alias = readAlias(source, start, end)
        if (alias != null && alias.name !in aliases) {
            return FrameResult(valid = false, output = "", errorOffset = alias.start)
        }

        val output = StringBuilder()
        var index = alias?.end ?: start
        while (index < end) {
            if (source.startsWith(config.elementToken, index)) {
                val elementStart = index
                index += config.elementToken.length
                when {
                    source.startsWith(config.blockOpenerToken, index) -> {
                        val blockStart = index + config.blockOpenerToken.length
                        val blockEnd = findBlockEnd(source, blockStart, end)
                        if (blockEnd == -1) {
                            output.append(config.elementToken)
                            index -= config.elementToken.length - 1
                        } else {
                            val block = resolveBlock(source, blockStart, blockEnd)
                            output.append(block.output)
                            index = blockEnd + config.blockCloserToken.length
                        }
                    }
                    index < end && isIdentifierStart(source[index]) -> {
                        val nameStart = index
                        index++
                        while (index < end && isIdentifierPart(source[index])) {
                            index++
                        }
                        val name = source.substring(nameStart, index)
                        val value = variables[name] ?: return FrameResult(false, "", elementStart)
                        output.append(value)
                    }
                    else -> output.append(config.elementToken)
                }
            } else {
                output.append(source[index])
                index++
            }
        }
        return FrameResult(valid = true, output = output.toString(), errorOffset = null)
    }

    private fun resolveBlock(source: String, start: Int, end: Int): FrameResult {
        for ((frameStart, frameEnd) in splitFrames(source, start, end)) {
            val result = resolveFrame(source, frameStart.skipWhitespace(source, frameEnd), frameEnd)
            if (result.valid) {
                return result
            }
        }
        return FrameResult(valid = true, output = "", errorOffset = null)
    }

    private fun splitFrames(source: String, start: Int, end: Int): List<Pair<Int, Int>> {
        val frames = mutableListOf<Pair<Int, Int>>()
        var frameStart = start
        var index = start
        var depth = 0
        while (index < end) {
            when {
                source.startsWith(config.elementToken + config.blockOpenerToken, index) -> {
                    depth++
                    index += config.elementToken.length + config.blockOpenerToken.length
                }
                source.startsWith(config.blockCloserToken, index) && depth > 0 -> {
                    depth--
                    index += config.blockCloserToken.length
                }
                depth == 0 && source.startsWith(config.separatorToken, index) -> {
                    frames.add(frameStart to index)
                    index += config.separatorToken.length
                    frameStart = index
                }
                else -> index++
            }
        }
        frames.add(frameStart to end)
        return frames
    }

    private fun findBlockEnd(source: String, start: Int, end: Int): Int {
        var index = start
        var depth = 0
        while (index < end) {
            when {
                source.startsWith(config.elementToken + config.blockOpenerToken, index) -> {
                    depth++
                    index += config.elementToken.length + config.blockOpenerToken.length
                }
                source.startsWith(config.blockCloserToken, index) -> {
                    if (depth == 0) {
                        return index
                    }
                    depth--
                    index += config.blockCloserToken.length
                }
                else -> index++
            }
        }
        return -1
    }

    private fun readAlias(source: String, start: Int, end: Int): Alias? {
        if (!source.startsWith(config.aliasToken, start)) {
            return null
        }
        val nameStart = start + config.aliasToken.length
        val nameEnd = source.indexOf(config.aliasToken, nameStart)
        if (nameEnd == -1 || nameEnd >= end) {
            return null
        }
        return Alias(source.substring(nameStart, nameEnd), start, nameEnd + config.aliasToken.length)
    }

    private fun String.collapseSpaces(): String = trim().replace(Regex("\\s+"), " ")

    private fun Int.skipWhitespace(source: String, end: Int): Int {
        var index = this
        while (index < end && source[index].isWhitespace()) {
            index++
        }
        return index
    }

    private fun isIdentifierStart(char: Char): Boolean = char == '_' || char in 'A'..'Z' || char in 'a'..'z'

    private fun isIdentifierPart(char: Char): Boolean = isIdentifierStart(char) || char in '0'..'9'

    private data class Alias(val name: String, val start: Int, val end: Int)

    private data class FrameResult(val valid: Boolean, val output: String, val errorOffset: Int?)
}
