# Architecture

## Plan
A core library (`logforge_core`) holds all logic. The command-line program and the tests
both link it. A correct single-threaded pipeline comes first; concurrency is added after.
