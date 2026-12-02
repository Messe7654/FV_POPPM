#ifndef _NEAREST_REPRESENTATION__HPP_
#define _NEAREST_REPRESENTATION__HPP_ 1

#include <cstddef>
#include <iterator>
#include <utility>
#include <vector>

constexpr int kInf = 0x7FFFFFFF;

template <typename InputIt>
std::pair<std::vector<int>, std::vector<int>> compute_nearest_rep(
    InputIt first, InputIt last) {
  using Tp = typename std::iterator_traits<InputIt>::value_type;
  std::size_t M = std::distance(first, last);

  std::vector<int> nearest_prev(M), nearest_next(M);

  int k{0};
  for (InputIt kit{first}; kit != last; ++kit, ++k) {
    Tp max_value{}, min_value{};
    int max_idx{-kInf}, min_idx{kInf};

    InputIt it{kit};
    int i{k};
    while (it != first) {
      --it, --i;

      if (*it == *kit) {
        max_idx = i;
        min_idx = i;
        break;
      }

      if (*it < *kit) {
        if (max_idx == -kInf || max_value < *it) {
          max_value = *it;
          max_idx = i;
        }
      }
      else {
        if (min_idx ==  kInf || min_value > *it) {
          min_value = *it;
          min_idx = i;
        }
      }
    }

    nearest_prev[k] = max_idx;
    nearest_next[k] = min_idx;
  }

  return {nearest_prev, nearest_next};
}

template <typename Container>
std::pair<std::vector<int>, std::vector<int>> compute_nearest_rep(
    const Container& P) {
  return compute_nearest_rep(std::cbegin(P), std::cend(P));
}

template <typename Container>
std::vector<int> compute_failure_function(const Container& P,
                                          const std::vector<int>& nearest_prev,
                                          const std::vector<int>& nearest_next) {
  int M = static_cast<int>(P.size());
  std::vector<int> PI(M);

  int j = 0;
  for (std::size_t i{1}; i < M; ++i) {
    while (j > 0) {
      auto j1 = nearest_prev[j];
      auto j2 = nearest_next[j];

      bool cond1 = (j1 == -kInf || (i - j + j1 >= 0 && i - j + j1 < M && P[i - j + j1] < P[i]));
      bool cond2 = (j2 ==  kInf || (i - j + j2 >= 0 && i - j + j2 < M && P[i] < P[i - j + j2]));
      
      if ((cond1 ^ cond2) == 0) break;
      j = PI[j - 1];
    }

    PI[i] = ++j;
  }
  return PI;
}

#endif