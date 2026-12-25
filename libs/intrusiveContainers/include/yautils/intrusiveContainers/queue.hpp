#ifndef YautilsIntrusiveContainersQueueHpp
#define YautilsIntrusiveContainersQueueHpp

#include <cstddef>

#include "yautils/intrusiveContainers/list.hpp"

namespace yautils::intrusive
{
template <typename ValueT>
class Queue
{
public:
    Queue() noexcept                   = default;
    Queue(const Queue&)                = delete;
    Queue& operator=(const Queue&)     = delete;
    Queue(Queue&&) noexcept            = default;
    Queue& operator=(Queue&&) noexcept = default;
    ~Queue() noexcept                  = default;

    void                        push(ValueT* value) noexcept { values.pushBack(value); }
    [[nodiscard]] ValueT*       pop() noexcept { return values.popFront(); }
    [[nodiscard]] ValueT*       front() noexcept { return values.front(); }
    [[nodiscard]] const ValueT* front() const noexcept { return values.front(); }
    [[nodiscard]] ValueT*       back() noexcept { return values.back(); }
    [[nodiscard]] const ValueT* back() const noexcept { return values.back(); }
    [[nodiscard]] bool          empty() const noexcept { return values.empty(); }
    [[nodiscard]] std::size_t   size() const noexcept { return values.size(); }

private:
    List<ValueT> values {};
};
}  // namespace yautils::intrusive

#endif
