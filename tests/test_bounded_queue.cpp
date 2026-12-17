#include <gtest/gtest.h>

#include <atomic>
#include <thread>
#include <vector>

#include "logforge/bounded_queue.hpp"

using logforge::BoundedQueue;

TEST(BoundedQueueTest, DeliversEveryItemOnceUnderContention) {
    BoundedQueue<int> queue(4);
    std::atomic<long> sum{0};
    {
        std::vector<std::jthread> consumers;
        for (int i = 0; i < 4; ++i) {
            consumers.emplace_back([&] {
                while (auto v = queue.pop()) sum += *v;
            });
        }
        {
            std::vector<std::jthread> producers;
            for (int p = 0; p < 4; ++p) {
                producers.emplace_back([&] {
                    for (int i = 1; i <= 1000; ++i) queue.push(i);
                });
            }
        }
        queue.close();
    }
    EXPECT_EQ(sum.load(), 4L * 500500L);
}

TEST(BoundedQueueTest, CloseReleasesBlockedProducer) {
    BoundedQueue<int> queue(1);
    queue.push(1);
    std::atomic<bool> accepted{true};
    {
        std::jthread producer([&] { accepted = queue.push(2); });
        queue.close();
    }
    EXPECT_FALSE(accepted);
    EXPECT_EQ(queue.pop(), 1);
    EXPECT_FALSE(queue.pop().has_value());
}
