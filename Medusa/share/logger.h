#ifndef _LOGGER_H_
#define _LOGGER_H_

#include <iostream>
#include <fstream>
#include <string>
#include <mutex>
#include "singleton.hpp"

#include <thread>
#include <condition_variable>
#include <queue>
#include <atomic>
#include <QString>

class CLoggerWithBuffer {
public:
    CLoggerWithBuffer() : CLoggerWithBuffer("./mzkseevision.txt", 1024) {}
    CLoggerWithBuffer(const std::string& filename, size_t bufferSize = 1024)
        : m_filename(filename), m_bufferSize(bufferSize), m_exitFlag(false)
    {
        m_ofstream.open(m_filename, std::ios::out | std::ios::trunc);
        m_workerThread = std::thread(&CLoggerWithBuffer::worker, this);
    }

    ~CLoggerWithBuffer() {
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            m_exitFlag = true;
            m_cv.notify_one();
        }
        if (m_workerThread.joinable()) {
            m_workerThread.join();
        }
        flushBuffer(); // Final flush
        if (m_ofstream.is_open()) {
            m_ofstream.close();
        }
    }

    void log(const QString& message) {
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            m_queue.push(message.toStdString());
        }
        m_cv.notify_one();
    }

    void flush() {
        std::lock_guard<std::mutex> lock(m_mutex);
        flushBuffer();
    }

private:
    void worker() {
        std::unique_lock<std::mutex> lock(m_mutex);
        while (!m_exitFlag || !m_queue.empty()) {
            m_cv.wait(lock, [this] { return m_exitFlag || !m_queue.empty(); });
            while (!m_queue.empty()) {
                m_buffer += m_queue.front() + "\n";
                m_queue.pop();
                if (m_buffer.size() >= m_bufferSize) {
                    flushBuffer();
                }
            }
            if (m_exitFlag) {
                flushBuffer();
            }
        }
    }

    void flushBuffer() {
        if (!m_buffer.empty() && m_ofstream.is_open()) {
            m_ofstream << m_buffer;
            m_ofstream.flush();
            m_buffer.clear();
        }
    }

    std::string m_filename;
    std::ofstream m_ofstream;
    std::string m_buffer;
    size_t m_bufferSize;
    std::mutex m_mutex;
    std::condition_variable m_cv;
    std::queue<std::string> m_queue;
    std::thread m_workerThread;
    bool m_exitFlag;
};

typedef Singleton<CLoggerWithBuffer> LoggerWithBuffer;

#endif // _LOGGER_H_