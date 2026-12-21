#ifndef UTILS_OVERLOADED_HH
#define UTILS_OVERLOADED_HH

namespace Utils {

template <typename... TYPES>
struct Overloaded : TYPES... {
  using TYPES::operator()...;
};

}  // namespace Utils

#endif  // UTILS_OVERLOADED_HH
