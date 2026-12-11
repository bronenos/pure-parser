# PureParser Grammar

## Tokens (default)

| Token | Default | Role |
|-------|---------|------|
| Element | `&` | Starts a variable or block |
| Block opener | `[` | Opens a block |
| Block closer | `]` | Closes a block |
| Separator | `##` | Separates frames inside a block |
| Alias | `:` | Marks an aliased frame |
| Escape | _(empty)_ | Disabled by default; set to `\` to enable |

All tokens are configurable through `PureParserConfig` (C++/Swift/Kotlin) / `pure_parser_config_t`. The examples below use the default tokens unless noted otherwise.

## Kotlin preset

Both Kotlin presets use the same default `&` token as the native APIs.

See [integrations/kmp.md](integrations/kmp.md) for KMP setup and examples.

```kotlin
val parser = PureParser(PureParserConfig.standard)
val formula = "Hello &name &[:vip: from support ## from PureParser]"
```

## Elements

```
formula   ::= frame
frame     ::= [ alias ] { slice | variable | block }
alias     ::= ":" name ":"
variable  ::= elementToken identifier
block     ::= elementToken blockOpener frame { separator frame } blockCloser
slice     ::= plain text
identifier ::= [A-Za-z_][A-Za-z0-9_]*
```

With default tokens, `elementToken` is `&`, `blockOpener` is `[`, `blockCloser` is `]`, and `separator` is `##`, so `block` renders as `&[first ## second]`.

The alias token is configurable too. With default tokens, aliases look like `:name:`. If `aliasToken = "~"`, the same alias is written as `~name~`.

## Resolution rules

1. A **frame** resolves by concatenating all child elements. If any child is invalid, the frame is invalid.
2. A **block** resolves to the first valid frame. If every frame is invalid, the block resolves to an empty string.
3. An **aliased frame** is invalid unless its alias is enabled.
4. A **variable** is invalid unless it has an assigned value. Inside a block, a zero-length variable value also invalidates that frame, so the next alternative is tried. Whitespace-only values are not empty. At the root, an assigned empty string still resolves successfully.
5. `execute()` returns an empty string when the root frame cannot be resolved.
6. `executeEx()` reports `ResolveError` in that case, and `error_offset` points at the offending top-level variable (or the aliased frame) when it can be located.
7. Recoverable parse anomalies (for example an unclosed `&[` with default tokens) are treated as literal text; `execute()` and `executeEx()` both return the produced output with `Success` when the root frame resolves.

## Escaping (opt-in)

When `escape_token` is set (for example to `\`):

- `\&` emits a literal `&`
- `\[` emits a literal `[`
- `\]` emits a literal `]`
- `\##` emits a literal `##`
- `\:` emits a literal `:`

Only DSL token sequences listed above are escaped. A backslash followed by any other character is left unchanged (for example `\\alpha` stays `\\alpha`).

Escaped brackets are also ignored while matching block boundaries, so `&[literal \] here ## fallback]` keeps `\]` inside the first frame instead of closing the block early.

Escaping is disabled when `escape_token` is empty, preserving backward compatibility.

Escaping uses the configured tokens. For example, with `PureParserConfig.standard` and `escapeToken = "\\"`, `\&` emits a literal `&`.

## Edge cases

| Input | Behavior |
|-------|----------|
| Unclosed block, for example `&[` | Treated as literal text |
| Unassigned variable, for example `&variable` | Invalid variable; may invalidate the parent frame |
| Inactive alias frame | Skipped inside a block |
| `collapse_spaces = true` | Collapses repeated whitespace and trims ends |
| `reset_on_finish = true` | Clears variables and aliases after execution |
