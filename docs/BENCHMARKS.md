# Benchmarks

    build/release/bin/generate_logs 2000000 big.log
    build/release/bin/logforge_bench big.log 7

The benchmark prints the median of the runs. Use a Release build.

## One recorded run
GCC 13, Release, Linux container with **1 CPU**, 2,000,000 generated lines (111 MiB).

```
read     threads=1        40.0 ms   2778.0 MiB/s
stats    threads=1       311.8 ms    356.8 MiB/s
stats    threads=2       343.4 ms    324.0 MiB/s
stats    threads=4       356.2 ms    312.3 MiB/s
hardware threads: 1
```

With one CPU, extra threads cannot run in parallel and only add overhead, so these numbers say
nothing about multi-core scaling. Run it on your own machine and record what you see.
The block reader change measured the read-only pass at 52.2 ms before and 40.0 ms after.
