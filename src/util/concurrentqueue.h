#ifndef BEASTNODE_UTIL_CONCURRENTQUEUE_H_
#define BEASTNODE_UTIL_CONCURRENTQUEUE_H_

#include <queue>
#include <mutex>
#include <condition_variable>

namespace beastnode::util
{
    /**
     * Reference:
     *  https://en.cppreference.com/w/cpp/language/cv
     *  https://en.cppreference.com/w/cpp/thread/condition_variable
     */
    template <class T>
    class ConcurrentQueue
    {
    public:
        ConcurrentQueue() {}

        void enqueue(T _queueItem) {
            std::lock_guard<std::mutex> lock(this->mMutex);
            this->mQueueContainer.push(_queueItem);
            this->mConditionVariable.notify_one();
        }

        T dequeue() {
            std::unique_lock<std::mutex> lock(this->mMutex);

            // If queue is empty we need to wait till a element is available.
            mConditionVariable.wait(lock, [&] {
                return !this->mQueueContainer.empty();
            });

            T queueItem = mQueueContainer.front();
            this->mQueueContainer.pop();

            return queueItem;
        }

        bool empty() const {
            return this->mQueueContainer.empty();
        }

    private:
        mutable std::mutex mMutex;
        std::queue<T> mQueueContainer;
        std::condition_variable mConditionVariable;
    };
}

#endif // BEASTNODE_UTIL_CONCURRENTQUEUE_H_
