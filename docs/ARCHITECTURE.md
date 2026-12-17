# Architecture

```mermaid
flowchart LR
  F[Files] --> R[Producer: LineReader]
  R -->|batches| W[(work queue)]
  W --> P1[Worker: parse, filter, count, format]
  W --> P2[Worker N]
  R -->|futures, in input order| O[(ordered queue)]
  P1 -.result.-> O
  P2 -.result.-> O
  O --> C[Main thread: merge stats, write output]
```

`logforge_core` holds the logic; the executable, tests and benchmark link it.

## Design decisions
- **Streaming.** Files are read in blocks, never loaded whole.
- **Batches, not lines.** One queue operation per few thousand lines keeps locking cheap.
- **Futures for ordering.** The reader queues each batch's future before the work itself, so the
  main thread receives results in input order without a reorder buffer.
- **Back-pressure.** Both queues are bounded, so a slow output slows the reader instead of
  filling memory.
- **No shared statistics.** Each batch has its own `Stats`, merged on one thread. No locks or
  atomics are needed for counting.
- **Parser never throws on bad input.** It flags the line and carries on.
- **Capped error table.** At most 50,000 distinct messages; the overflow is counted and reported.
- **Only one test dependency.** GoogleTest; the program itself uses the standard library only.

## Known limits
- One producer thread, so very fast storage is limited by reading and allocating lines.
- Each line is copied into the batch and again into the entry.
- Ctrl+C takes effect between lines; a read blocked on a pipe waits for data.
