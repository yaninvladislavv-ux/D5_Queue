#include <gtest/gtest.h>
#include "test_cases.hpp"

TEST(ThreadSafeQueueTest, FIFO) { EXPECT_NO_THROW(cases::fifo()); }
TEST(ThreadSafeQueueTest, WaitForPush) { EXPECT_NO_THROW(cases::waitForPush()); }
TEST(ThreadSafeQueueTest, CloseAndDrain) { EXPECT_NO_THROW(cases::closeAndDrain()); }
TEST(ThreadSafeQueueTest, CloseWakesAll) { EXPECT_NO_THROW(cases::closeWakesAll()); }
TEST(ThreadSafeQueueTest, SaveLoad) { EXPECT_NO_THROW(cases::saveLoad()); }
TEST(ThreadSafeQueueTest, BadFile) { EXPECT_NO_THROW(cases::badFile()); }
TEST(ThreadSafeQueueTest, LoadWakesConsumer) { EXPECT_NO_THROW(cases::loadWakesConsumer()); }
TEST(ThreadSafeQueueTest, ManyProducersConsumers) { EXPECT_NO_THROW(cases::manyProducersConsumers()); }
