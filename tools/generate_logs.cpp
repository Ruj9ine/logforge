// Writes synthetic, reproducible log data: generate_logs <lines> <file>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <random>

int main(int argc, char** argv) {
    if (argc != 3) {
        std::fprintf(stderr, "usage: generate_logs <lines> <output-file>\n");
        return 2;
    }
    const unsigned long long lines = std::strtoull(argv[1], nullptr, 10);
    std::ofstream out(argv[2], std::ios::binary);
    std::mt19937 random(42);  // fixed seed: same input on every run
    const char* levels[] = {"DEBUG", "INFO", "INFO", "INFO", "WARN", "ERROR", "FATAL"};
    const char* parts[] = {"api", "db", "auth", "cache"};
    const char* messages[] = {"request completed in", "connection timeout after",
                              "retrying job", "user logged in with id"};
    for (unsigned long long i = 0; i < lines; ++i) {
        char line[200];
        std::snprintf(line, sizeof line, "2026-01-%02llu %02llu:%02llu:%02llu %s [%s] %s %u\n",
                      1 + (i / 86400) % 28, (i / 3600) % 24, (i / 60) % 60, i % 60,
                      levels[random() % 7], parts[random() % 4], messages[random() % 4],
                      static_cast<unsigned>(random() % 100000));
        out << line;
    }
    return out ? 0 : 1;
}
