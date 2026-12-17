# CLI reference

    logforge <filter|search|stats|errors> [options] <file|directory>...

| Option | Meaning |
|---|---|
| `--level warn,error` | exact levels |
| `--min-level warn` | this level and above |
| `--since`, `--until` | `YYYY-MM-DD` or `YYYY-MM-DDTHH:MM:SS`; inclusive |
| `--text S`, `-i` | substring of the line; `-i` ignores ASCII case |
| `--format text\|json\|csv` | output of `filter` and `search` |
| `--output FILE` | write results to a file |
| `--limit N` | stop after N matches (`filter` and `search`) |
| `--top N` | rows shown by `errors` |
| `--threads N` | 0 or omitted: one per hardware thread |
| `--config FILE` | `key = value` lines; flags override them |

Exit codes: `0` success, `1` a file or output error, `2` wrong usage, `130` interrupted.

## Input rules
- Recognised: `DATE TIME LEVEL [component] message`, `[DATE] [LEVEL] message`, JSON Lines, logfmt.
- Anything else is kept as unstructured. An upper-case level word in it is still detected.
- Times without a zone are UTC. Empty lines are skipped. Lines over 1 MiB are truncated.
- Undated lines never match `--since` or `--until`.
- A multi-line stack trace is treated as separate lines.
- Statistics and `errors` cover matching lines only.
- CSV output is not sanitised against spreadsheet formulas; take care opening untrusted logs.
