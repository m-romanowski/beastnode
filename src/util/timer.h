#ifndef BEASTNODE_UTIL_TIMER_H_
#define BEASTNODE_UTIL_TIMER_H_

#include <atomic>
#include <chrono>
#include <thread>
#include <functional>

using namespace std::literals::chrono_literals;

namespace beastnode::util
{
    template <typename Clock = std::chrono::high_resolution_clock>
    class Timer
    {
    public:
        Timer() {
            mExecute.store(false, std::memory_order_release);
        }

        ~Timer() {
            // If someone forget stop timer manually.
            if (mExecute.load(std::memory_order_acquire)) {
                stop();
            }
        }

        bool isRunning() const {
            return mExecute;
        }

        std::chrono::time_point<Clock> startTime() const {
            return mStartPoint;
        }

        void start() {
            if (mExecute.load(std::memory_order_acquire)) {
                return;
            }

            mStartPoint = Clock::now();
        }

        template <typename Rep, typename Period>
        void startInterval(std::chrono::duration<Rep, Period> _interval, std::function<void()> _callback) {
            if (mExecute.load(std::memory_order_acquire)) {
                stop();
            }

            mExecute.store(true, std::memory_order_release);
            mTimerThread = std::thread([&]() {
                while(mExecute.load(std::memory_order_acquire)) {
                    if (_callback) {
                        _callback();
                    }

                    std::this_thread::sleep_for(_interval);
                }
            });
        }

        void stop() {
            mStopPoint = Clock::now();

            // Wait for thread execution.
            mExecute.store(false, std::memory_order_release);
            if (mTimerThread.joinable()) {
                mTimerThread.join();
            }
        }

        template <typename Rep = typename Clock::duration::rep, typename Units = typename Clock::duration>
        Rep elapsedTime() {
            std::atomic_thread_fence(std::memory_order_relaxed);
            auto countedTime = std::chrono::duration_cast<Units>(mStopPoint - mStartPoint).count();
            std::atomic_thread_fence(std::memory_order_relaxed);

            return static_cast<Rep>(countedTime);
        }

    private:
        typename Clock::time_point mStartPoint, mStopPoint;
        std::atomic_bool mExecute;
        std::thread mTimerThread;
        std::function<void()> mCallback;
    };

    using PreciseTimer = Timer<>;
    using SystemTimer = Timer<std::chrono::system_clock>;
    using SteadyTimer = Timer<std::chrono::steady_clock>;
}

#endif // BEASTNODE_UTIL_TIMER_H_
