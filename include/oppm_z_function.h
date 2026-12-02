#ifndef ORDER_Z_FUNCTION_H
#define ORDER_Z_FUNCTION_H

#include "include/concat_view.h"
#include "order_representation.h"
#include <algorithm>
#include <ranges>
#include <vector>

namespace ksc::oppm {
  using z_function = std::vector<int>;

  namespace detail {
    template <std::ranges::random_access_range Range>
    z_function _compute_z(const Range& str, const nearest_neighbor_representation& nn_rep) {
      const int n = static_cast<int>(std::ranges::size(str));
      auto& [LMax, LMin] = nn_rep;
      std::vector<int> Z(n);

      Z[0] = n;
      int l = 0, r = 0;
      for (int i = 1; i < n; ++i) {
        if (i < r) {
          Z[i] = std::min(r - i, Z[i - l]);
        }

        while (i + Z[i] < n && _match(str, str | std::views::drop(i), nn_rep, Z[i])) {
          ++Z[i];
        }

        if (i + Z[i] > r) {
          l = i;
          r = i + Z[i];
        }
      }

      return Z;
    }

    inline std::vector<int> _z_order_matcher(const z_function& Z, const int n, const int m) {
      std::vector<int> result;

      for (int i = m; i < m + n; ++i) {
        if (Z[i] >= m) {
          result.push_back(i - m);
        }
      }

      return result;
    }
  }

  template <std::ranges::random_access_range Range>
  z_function compute_z(const Range& str, const nearest_neighbor_representation& nn_rep) {
    const int n = static_cast<int>(std::ranges::size(str));

    if (n == 0) throw std::invalid_argument("str size is 0.");

    return detail::_compute_z<Range>(str, nn_rep);
  }

  template <
    std::ranges::random_access_range XRange,
    std::ranges::random_access_range YRange
  > requires std::same_as<
    std::ranges::range_value_t<XRange>,
    std::ranges::range_value_t<YRange>
  >
  std::vector<int> z_order_matcher(const XRange& text, const YRange& pattern) {
    const int n = static_cast<int>(std::ranges::size(text));
    const int m = static_cast<int>(std::ranges::size(pattern));

    if (n == 0) throw std::invalid_argument("text size is 0.");
    if (m == 0) throw std::invalid_argument("pattern size is 0.");
    if (n < m) return {};

    concat_view S(pattern, text);
    auto nn_rep = compute_nearest_neighbor_representation(S);
    auto Z = detail::_compute_z(S, nn_rep);

    return detail::_z_order_matcher(Z, n, m);
  }
}

#endif
