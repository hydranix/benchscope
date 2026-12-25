// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#pragma once

#include "camera/DeviceInfo.h"

#include <QString>
#include <utility>
#include <variant>

namespace benchscope {

struct Error {
    QString message;
    int errorNumber = 0;
};

template <typename T>
class Result {
public:
    Result(T value)
        : m_state(std::move(value))
    {
    }
    Result(Error error)
        : m_state(std::move(error))
    {
    }

    bool hasValue() const { return std::holds_alternative<T>(m_state); }
    explicit operator bool() const { return hasValue(); }
    T &value() { return std::get<T>(m_state); }
    const T &value() const { return std::get<T>(m_state); }
    const Error &error() const { return std::get<Error>(m_state); }

private:
    std::variant<T, Error> m_state;
};

// ioctl() that is not disturbed by signals.
int retryingIoctl(int fd, unsigned long request, void *argument);

Error systemError(const QString &message, int errorNumber);

class V4l2Device {
public:
    V4l2Device(const V4l2Device &) = delete;
    V4l2Device &operator=(const V4l2Device &) = delete;
    V4l2Device(V4l2Device &&other) noexcept;
    V4l2Device &operator=(V4l2Device &&other) noexcept;
    ~V4l2Device();

    static Result<V4l2Device> open(const QString &path);

    const QString &path() const { return m_path; }
    int fd() const { return m_fd; }

    // Reads the capabilities and enumerates formats, frame sizes and frame intervals.
    Result<DeviceInfo> describe() const;

private:
    V4l2Device(QString path, int fd);
    void close();

    QString m_path;
    int m_fd = -1;
};

Result<DeviceInfo> probeDevice(const QString &path);

} // namespace benchscope
