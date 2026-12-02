#ifndef ORDER_REPRESENTATION_H
#define ORDER_REPRESENTATION_H

#include <algorithm>
#include <climits>
#include <limits>
#include <ranges>
#include <stack>
#include <stdexcept>
#include <unordered_set>
#include <vector>

#include "include/tree.h"

namespace ksc::oppm {
  using natural_representation = std::vector<int>;
  using prefix_representation = std::vector<int>;
  using exist_table = std::vector<bool>;
  using extended_prefix_represenatation = std::pair<prefix_representation, exist_table>;
  using nearest_neighbor_representation = std::pair<std::vector<int>, std::vector<int>>;

  namespace detail {
    class BIT {
      std::vector<int> tree;

    public:
      explicit BIT(const int size) : tree(size + 2, 0) {
      }

      void update(int idx, const int delta) {
        for (++idx; idx < static_cast<int>(tree.size()); idx += idx & -idx) {
          tree[idx] += delta;
        }
      }

      [[nodiscard]] int query(int idx) const {
        int sum = 0;
        for (++idx; idx > 0; idx -= idx & -idx) {
          sum += tree[idx];
        }
        return sum;
      }
    };

    template <typename RandomIt, typename KeyExtractor>
    void _radix_sort(RandomIt first, RandomIt last, KeyExtractor key) {
      using value_type = typename std::iterator_traits<RandomIt>::value_type;
      using key_type = decltype(key(*first));

      static_assert(std::is_integral_v<key_type>);
      static_assert(std::is_base_of_v<
        std::random_access_iterator_tag,
        typename std::iterator_traits<RandomIt>::iterator_category>);

      constexpr std::size_t bits = 8;
      constexpr std::size_t base = 1 << bits;
      const std::size_t passes = (sizeof(key_type) * 8 + bits - 1) / bits;

      std::vector<value_type> buffer(std::distance(first, last));
      auto* in = &*first;
      auto* out = buffer.data();
      std::size_t size = std::distance(first, last);

      auto normalize = [](key_type x) -> std::make_unsigned_t<key_type> {
        using U = std::make_unsigned_t<key_type>;
        if constexpr (std::is_signed_v<key_type>) {
          return static_cast<U>(x) ^ static_cast<U>(std::numeric_limits<key_type>::min());
        }
        else {
          return static_cast<U>(x);
        }
      };

      for (std::size_t pass = 0; pass < passes; ++pass) {
        std::size_t shift = pass * bits;
        std::vector<std::size_t> count(base + 1, 0);

        for (std::size_t i = 0; i < size; ++i) {
          auto digit = (normalize(key(in[i])) >> shift) & (base - 1);
          ++count[digit + 1];
        }

        for (std::size_t i = 1; i <= base; ++i) {
          count[i] += count[i - 1];
        }

        for (std::size_t i = 0; i < size; ++i) {
          auto digit = (normalize(key(in[i])) >> shift) & (base - 1);
          out[count[digit]++] = std::move(in[i]);
        }

        std::swap(in, out);
      }

      if (in != &*first) {
        std::move(in, in + size, first);
      }
    }

    template <std::ranges::random_access_range Range>
    void _all_nearest_small_values(const Range& input, Range& output) {
      const int n = static_cast<int>(std::ranges::size(input));
      std::stack<int> stk;

      for (int i = 0; i < n; ++i) {
        while (!stk.empty() && stk.top() > input[i])
          stk.pop();

        output[i] = stk.empty() ? -1 : stk.top();
        stk.push(input[i]);
      }
    }

    template <std::ranges::random_access_range Range>
    natural_representation _compute_natural_representation_naive(const Range& str) {
      const int n = static_cast<int>(std::ranges::size(str));
      std::vector<int> result(n);
      for (int i = 0; i < n; ++i) {
        int cnt = 0;
        for (int j = 0; j < n; ++j) {
          cnt += str[j] < str[i];
        }
        result[i] = cnt + 1;
      }

      return result;
    }

    template <std::ranges::random_access_range Range>
    natural_representation _compute_natural_representation_ost(const Range& str) {
      const int n = static_cast<int>(std::ranges::size(str));
      std::vector<int> result;
      result.reserve(n);

      multiset set;
      for (int i = 0; i < n; ++i) {
        set.insert(str[i]);
      }
      for (int i = 0; i < n; ++i) {
        result.push_back(static_cast<int>(set.order_of_key(str[i])) + 1);
      }

      return result;
    }

    template <std::ranges::random_access_range Range>
    natural_representation _compute_natural_representation_sort(const Range& str) {
      using value_type = std::ranges::range_value_t<Range>;
      const int n = static_cast<int>(std::ranges::size(str));
      std::vector<int> result(n);

      std::vector<std::pair<value_type, int>> sorted_with_index(n);
      for (int i = 0; i < n; ++i) {
        sorted_with_index[i] = {str[i], i};
      }
      std::ranges::sort(sorted_with_index);

      int less_count = 0;
      for (int i = 0; i < n; ++i) {
        if (i > 0 && sorted_with_index[i].first != sorted_with_index[i - 1].first) {
          less_count = i;
        }
        result[sorted_with_index[i].second] = less_count + 1;
      }

      return result;
    }

    template <std::ranges::random_access_range Range>
    prefix_representation _compute_prefix_representation_naive(const Range& str) {
      const int n = static_cast<int>(std::ranges::size(str));
      std::vector<int> result(n);
      for (int i = 0; i < n; ++i) {
        int cnt = 0;
        for (int j = 0; j < i; ++j) {
          cnt += str[j] < str[i];
        }
        result[i] = cnt + 1;
      }

      return result;
    }

    template <std::ranges::random_access_range Range>
    prefix_representation _compute_prefix_representation_ost(const Range& str) {
      const int n = static_cast<int>(std::ranges::size(str));
      std::vector<int> result;
      result.reserve(n);

      multiset set;
      for (int i = 0; i < n; ++i) {
        set.insert(str[i]);
        result.push_back(static_cast<int>(set.order_of_key(str[i])) + 1);
      }

      return result;
    }

    template <std::ranges::random_access_range Range>
    prefix_representation _compute_prefix_representation_sort(const Range& str) {
      using value_type = std::ranges::range_value_t<Range>;
      const int n = static_cast<int>(std::ranges::size(str));
      std::vector<int> result(n);

      std::vector<value_type> all(str.begin(), str.end());
      std::vector<value_type> sorted = all;
      std::sort(sorted.begin(), sorted.end());
      sorted.erase(std::unique(sorted.begin(), sorted.end()), sorted.end());

      auto compress = [&](const value_type& val) {
        return std::lower_bound(sorted.begin(), sorted.end(), val) - sorted.begin();
      };

      BIT bit(n);

      for (int i = 0; i < n; ++i) {
        int idx = compress(str[i]);
        result[i] = bit.query(idx - 1) + 1;
        bit.update(idx, 1);
      }

      return result;
    }

    template <std::ranges::random_access_range Range>
    exist_table _compute_exist_table(const Range& str) {
      using value_type = std::ranges::range_value_t<Range>;
      const int n = static_cast<int>(std::ranges::size(str));
      std::vector<bool> result(n);

      std::unordered_set<value_type> exist_before;

      for (int i = 0; i < n; ++i) {
        result[i] = exist_before.contains(str[i]);
        exist_before.insert(str[i]);
      }

      return result;
    }

    template <std::ranges::random_access_range Range>
    nearest_neighbor_representation _compute_nearest_neighbor_representation_naive(const Range& str) {
      const int n = static_cast<int>(std::ranges::size(str));
      std::vector<int> LMax(n);
      std::vector<int> LMin(n);

      LMax[0] = -1;
      LMin[0] = -1;
      for (int k = 1; k < n; k++) {
        int max_value = INT_MIN, min_value = INT_MAX;
        int max_idx = -1, min_idx = -1;
        for (int i = 0; i < k; i++) {
          if (str[i] <= str[k]) {
            if (max_value <= str[i]) {
              max_value = str[i];
              max_idx = i;
            }
          }
          if (str[i] >= str[k]) {
            if (min_value >= str[i]) {
              min_value = str[i];
              min_idx = i;
            }
          }
        }
        LMax[k] = max_idx;
        LMin[k] = min_idx;
      }

      return std::make_pair(LMax, LMin);
    }

    template <std::ranges::random_access_range Range>
    nearest_neighbor_representation _compute_nearest_neighbor_representation_ost(const Range& str) {
      const int n = static_cast<int>(std::ranges::size(str));
      std::vector<int> LMax(n);
      std::vector<int> LMin(n);

      multimap T;
      for (int i = 0; i < n; i++) {
        T.insert({str[i], i});

        const int curOrderMin = static_cast<int>(T.order_of_key(str[i]));
        const int curOrder = static_cast<int>(T.order_of_key(str[i] + 1)) - 1;

        if (curOrder != curOrderMin) {
          LMax[i] = T.find_by_order(curOrder - 1)->second;
          LMin[i] = T.find_by_order(curOrder - 1)->second;
          continue;
        }

        if (curOrder == 0) {
          LMax[i] = -1;
        }
        else {
          LMax[i] = T.find_by_order(curOrder - 1)->second;
        }

        if (curOrder == i) {
          LMin[i] = -1;
        }
        else {
          const int value = T.find_by_order(curOrder + 1)->first;
          const int maxOrder = static_cast<int>(T.order_of_key(value + 1)) - 1;
          LMin[i] = T.find_by_order(maxOrder)->second;
        }
      }

      return std::make_pair(LMax, LMin);
    }

    template <std::ranges::random_access_range Range>
    nearest_neighbor_representation _compute_nearest_neighbor_representation_sort(const Range& str) {
      using value_type = std::ranges::range_value_t<Range>;
      const int n = static_cast<int>(std::ranges::size(str));
      std::vector<int> LMax(n);
      std::vector<int> LMin(n);

      std::vector<std::pair<value_type, int>> sorted_with_index(n);
      for (int i = 0; i < n; ++i) {
        sorted_with_index[i] = {str[i], i};
      }

      std::vector<int> input(n);
      std::vector<int> output(n);

      std::ranges::sort(sorted_with_index,
                        [](const std::pair<value_type, int>& l, const std::pair<value_type, int>& r) {
                          return l.first < r.first || (l.first == r.first && l.second < r.second);
                        });
      for (int i = 0; i < n; ++i) input[i] = sorted_with_index[i].second;
      _all_nearest_small_values(input, output);
      for (int i = 0; i < n; ++i) LMax[input[i]] = output[i];

      std::ranges::sort(sorted_with_index,
                        [](const std::pair<value_type, int>& l, const std::pair<value_type, int>& r) {
                          return l.first > r.first || (l.first == r.first && l.second < r.second);
                        });
      for (int i = 0; i < n; ++i) input[i] = sorted_with_index[i].second;
      _all_nearest_small_values(input, output);
      for (int i = 0; i < n; ++i) LMin[input[i]] = output[i];

      return std::make_pair(LMax, LMin);
    }

    template <std::ranges::random_access_range Range>
    nearest_neighbor_representation _compute_nearest_neighbor_representation_n(const Range& str) {
      using value_type = std::ranges::range_value_t<Range>;
      const int n = static_cast<int>(std::ranges::size(str));
      std::vector<int> LMax(n);
      std::vector<int> LMin(n);

      std::vector<std::pair<value_type, int>> sorted_with_index(n);
      for (int i = 0; i < n; ++i) {
        sorted_with_index[i] = {str[i], i};
      }

      std::vector<int> input(n);
      std::vector<int> output(n);

      _radix_sort(sorted_with_index.begin(), sorted_with_index.end(), [](const auto& x) { return x.first; });
      std::stable_sort(sorted_with_index.begin(), sorted_with_index.end(), [](const auto& a, const auto& b) {
        return a.first == b.first && a.second < b.second;
      });
      for (int i = 0; i < n; ++i) input[i] = sorted_with_index[i].second;
      _all_nearest_small_values(input, output);
      for (int i = 0; i < n; ++i) LMax[input[i]] = output[i];

      _radix_sort(sorted_with_index.begin(), sorted_with_index.end(), [](const auto& x) { return -x.first; });
      std::stable_sort(sorted_with_index.begin(), sorted_with_index.end(), [](const auto& a, const auto& b) {
        return a.first == b.first && a.second < b.second;
      });
      for (int i = 0; i < n; ++i) input[i] = sorted_with_index[i].second;
      _all_nearest_small_values(input, output);
      for (int i = 0; i < n; ++i) LMin[input[i]] = output[i];

      return std::make_pair(LMax, LMin);
    }

    template <
      std::ranges::random_access_range XRange,
      std::ranges::random_access_range YRange
    > requires std::same_as<
      std::ranges::range_value_t<XRange>,
      std::ranges::range_value_t<YRange>
    >
    bool _match(const XRange& x, const YRange& y, const nearest_neighbor_representation& rep_x, const int check_idx) {
      auto& [LMax, LMin] = rep_x;

      int j1 = LMax[check_idx], j2 = LMin[check_idx];
      const bool p = j1 == -1 || y[j1] < y[check_idx];
      const bool q = j2 == -1 || y[check_idx] < y[j2];

      return !(p ^ q);
    }

    inline bool _match(const int& rank_x, const int& exist_x, const int& rank_y, const int& exist_y) {
      return rank_x == rank_y && exist_x == exist_y;
    }

    template <
      std::ranges::random_access_range XRange,
      std::ranges::random_access_range YRange
    > requires std::same_as<
      std::ranges::range_value_t<XRange>,
      std::ranges::range_value_t<YRange>
    >
    bool _match_range(const XRange& x, const YRange& y, const nearest_neighbor_representation& rep_x,
                      const int start_idx, const int end_idx) {
      for (int j = start_idx; j < end_idx; ++j) {
        if (!_match(x, y, rep_x, j)) {
          return false;
        }
      }

      return true;
    }

    template <
      std::ranges::random_access_range XRange,
      std::ranges::random_access_range YRange
    > requires std::same_as<
      std::ranges::range_value_t<XRange>,
      std::ranges::range_value_t<YRange>
    >
    int _compute_loip(const XRange& x, const YRange& y, const int k, const nearest_neighbor_representation& rep_x) {
      const int n = static_cast<int>(std::ranges::size(x));
      for (int i = k + 1; i < n; ++i) {
        if (!_match(x, y, rep_x, i)) {
          return i;
        }
      }

      return n;
    }
  }

  template <std::ranges::random_access_range Range>
  natural_representation compute_natural_representation(const Range& str) {
    const int n = static_cast<int>(std::ranges::size(str));

    if (n == 0) throw std::invalid_argument("pattern size is 0.");

    if (n <= 300)
      return detail::_compute_natural_representation_naive<Range>(str);

    return detail::_compute_natural_representation_sort<Range>(str);
  }

  template <std::ranges::random_access_range Range>
  prefix_representation compute_prefix_representation(const Range& str) {
    const int n = static_cast<int>(std::ranges::size(str));

    if (n == 0) throw std::invalid_argument("pattern size is 0.");

    if (n <= 1300)
      return detail::_compute_prefix_representation_naive<Range>(str);

    return detail::_compute_prefix_representation_sort<Range>(str);
  }

  template <std::ranges::random_access_range Range>
  extended_prefix_represenatation compute_extended_prefix_representation(const Range& str) {
    const int n = static_cast<int>(std::ranges::size(str));

    if (n == 0) throw std::invalid_argument("pattern size is 0.");

    prefix_representation p_rep = compute_prefix_representation(str);
    exist_table exist = detail::_compute_exist_table<Range>(str);

    return {p_rep, exist};
  }

  template <std::ranges::random_access_range Range>
  nearest_neighbor_representation compute_nearest_neighbor_representation(const Range& str, const int option = 0) {
    const int n = static_cast<int>(std::ranges::size(str));

    if (n == 0) throw std::invalid_argument("pattern size is 0.");

    if (option == 1) {
      return detail::_compute_nearest_neighbor_representation_n<Range>(str);
    }

    if (option == 2) {
      if (n <= 50)
        return detail::_compute_nearest_neighbor_representation_naive<Range>(str);

      return detail::_compute_nearest_neighbor_representation_sort<Range>(str);
    }

    if (option == 0) {
      if (n <= 50)
        return detail::_compute_nearest_neighbor_representation_naive<Range>(str);

      if (n <= 100)
        return detail::_compute_nearest_neighbor_representation_sort<Range>(str);

      return detail::_compute_nearest_neighbor_representation_n<Range>(str);
    }

    throw std::runtime_error("Not support option: " + option);
  }

  template <
    std::ranges::random_access_range XRange,
    std::ranges::random_access_range YRange
  > requires std::same_as<
    std::ranges::range_value_t<XRange>,
    std::ranges::range_value_t<YRange>
  >
  bool is_order_isomorphic(const XRange& x, const YRange& y) {
    const int n = static_cast<int>(std::ranges::size(x));
    const int m = static_cast<int>(std::ranges::size(y));

    if (n == 0) throw std::invalid_argument("str size is 0.");
    if (n != m) throw std::invalid_argument("size of two strings are different.");

    auto rep_x = compute_nearest_neighbor_representation(x);

    return detail::_match_range(x, y, rep_x, 0, n);;
  }

  template <
    std::ranges::random_access_range XRange,
    std::ranges::random_access_range YRange
  > requires std::same_as<
    std::ranges::range_value_t<XRange>,
    std::ranges::range_value_t<YRange>
  >
  int compute_loip(const XRange& x, const YRange& y, const int k, const nearest_neighbor_representation& rep_x) {
    const int n = static_cast<int>(std::ranges::size(x));
    const int m = static_cast<int>(std::ranges::size(y));

    if (n != m) throw std::invalid_argument("size of two strings are different.");
    if (n == 0) return 0;
    if (k < -1 || k > n - 1) throw std::invalid_argument("k is out of range.");

    return detail::_compute_loip<XRange, YRange>(x, y, k, rep_x);
  }
}

#endif
