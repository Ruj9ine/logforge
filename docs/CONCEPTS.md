# C++ concepts in this code (with where to look)

| Concept | Where | Why it is used |
|---|---|---|
| RAII | `LineReader`, `TempFile`, `std::jthread`, `Closer` in `pipeline.cpp` | Cleanup happens in destructors, also when an exception is thrown |
| `std::string_view` | `parser.cpp` | Looks at text without copying. It must not outlive the string it views, so `LogEntry` owns `std::string` |
| `std::optional` | `parse_level`, `parse_timestamp` | "No value" is part of the type, not a magic number |
| `std::chrono` calendar types | `timestamp.cpp` | Date validation and arithmetic without C time functions |
| Mutex and condition variable | `bounded_queue.hpp` | Threads sleep until there is room or work. `wait` takes a predicate to handle spurious wake-ups |
| `std::promise` / `std::future` | `pipeline.cpp` | Moves a result, or an exception, from a worker to the main thread |
| Move semantics | batches and jobs | Hands over ownership of large buffers without copying |
| `std::atomic` and signals | `main.cpp` | A signal handler may only do very limited things, such as set a lock-free flag |
| `const` references and members | throughout | States what a function will not change |

Exercise ideas: add an `--exclude` filter (start with a failing test), or add syslog timestamps.
