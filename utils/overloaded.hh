#ifndef OVERLOADED_HH
#define OVERLOADED_HH

namespace Utils {

template <typename... Types>
struct overloaded : Types... {
  using Types::operator()...;
};

}  // namespace Utils

#endif  // OVERLOADED_HH
