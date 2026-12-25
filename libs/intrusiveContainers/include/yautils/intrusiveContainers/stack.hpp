#ifndef YautilsIntrusiveContainersStackHpp
#define YautilsIntrusiveContainersStackHpp

#include <cstddef>

#include "yautils/intrusiveContainers/list.hpp"

namespace yautils::intrusive
{
template <typename ValueT>
class Stack
{
public:
    Stack() noexcept                   = default;
    Stack(const Stack&)                = delete;
    Stack& operator=(const Stack&)     = delete;
    Stack(Stack&&) noexcept            = default;
    Stack& operator=(Stack&&) noexcept = default;
    ~Stack() noexcept                  = default;

    void                        push(ValueT* value) noexcept { values.pushFront(value); }
    [[nodiscard]] ValueT*       pop() noexcept { return values.popFront(); }
    [[nodiscard]] ValueT*       top() noexcept { return values.front(); }
    [[nodiscard]] const ValueT* top() const noexcept { return values.front(); }
    [[nodiscard]] bool          empty() const noexcept { return values.empty(); }
    [[nodiscard]] std::size_t   size() const noexcept { return values.size(); }

private:
    List<ValueT> values {};
};

}  // namespace yautils::intrusive

#endif
