#include <chrono>
#include <fstream>
#include <iostream>
#include <vector>
#include <ranges>

#include "include/order_representation.h"
#include "include/oppm_z_function.h"

struct result {
  int64_t preprocessing_time;
  int64_t search_time;
  int occurs;
};

namespace ksc::oppm {

template <
  std::ranges::random_access_range XRange,
  std::ranges::random_access_range YRange
> requires std::same_as<
  std::ranges::range_value_t<XRange>,
  std::ranges::range_value_t<YRange>
>
std::vector<int> _compute_L(const XRange& text, const YRange& pattern,
                            const nearest_neighbor_representation& nn_rep, const z_function& Z) {
  const int n = static_cast<int>(std::ranges::size(text));
  const int m = static_cast<int>(std::ranges::size(pattern));
  std::vector<int> L(n - m + 1);

  int l = -1, r = -1;
  for (int i = 0; i <= n - m; ++i) {
    if (i >= r) {
      L[i] = oppm::detail::_compute_loip(pattern, text | std::views::drop(i), -1, nn_rep);
      l = i;
      r = i + L[i] - 1;
    }
    else {
      int z = Z[i - l];
      if (int remain_box_size = r - i + 1; z >= remain_box_size) {
        L[i] = oppm::detail::_compute_loip(pattern, text | std::views::drop(i), remain_box_size - 1, nn_rep);
        l = i;
        r = i + L[i] - 1;
      }
      else {
        L[i] = z;
      }
    }
  }

  return L;
}

template <
  std::ranges::random_access_range Text,
  std::ranges::random_access_range Pattern
> requires std::same_as<
  std::ranges::range_value_t<Text>,
  std::ranges::range_value_t<Pattern>
>
result PartitionZ(const Text& T, const Pattern&P) {
  std::chrono::system_clock::time_point start, end;
  int64_t preprocessing_time, search_time;

  start = std::chrono::high_resolution_clock::now();
  int N = static_cast<int>(T.size());
  int M = static_cast<int>(P.size());

  auto nn_rep = compute_nearest_neighbor_representation(P);
  auto nn_rep_rev = compute_nearest_neighbor_representation(P | std::views::reverse);

  auto Z = compute_z(P, nn_rep);
  auto Z_rev = compute_z(P | std::views::reverse, nn_rep_rev);

  end = std::chrono::high_resolution_clock::now();
  preprocessing_time = (end - start).count();
  
  start = std::chrono::high_resolution_clock::now();
  auto L = _compute_L(T, P, nn_rep, Z);
  auto R = _compute_L(T | std::views::reverse, P | std::views::reverse, nn_rep_rev, Z_rev)
      | std::views::reverse;

  int occur{0};

  for (int i{0}; i <= N - M; ++i) {
    if (L[i] == M) occur += M;
    else if (M - R[i] <= L[i]) occur += L[i] - (M - R[i]) + 1;
  }
  end = std::chrono::high_resolution_clock::now();

  search_time = (end - start).count();
  
  return {
    preprocessing_time,
    search_time,
    occur
  };
}

};

std::vector<int> read_vector_from_stream(std::istream& IN) {
  std::vector<int> ret;
  int N; IN >> N;
  while (IN >> N) {
    ret.push_back(N);
  }
  return ret;
}

int main(int argc, char* argv[]) {
  if (argc < 2) {
    std::cerr << "Usage: " << argv[0] << "<text.txt> < <pattern.in>\n";
    return 1;
  }

  std::ios_base::sync_with_stdio(0);
  std::cin.tie(0); std::cout.tie(0);

  std::ifstream file1(argv[1]);
  if (!file1) {
    std::cerr << "Error: Cannot open file '" << argv[1] << "'\n";
    return 1;
  }

  auto T = read_vector_from_stream(file1);
  auto P = read_vector_from_stream(std::cin);

  auto [preprocessing_time, search_time, occurs] =
      ksc::oppm::PartitionZ(T, P);
  
  std::cout << "{\"implementation\":\"PartitionZ\""
            << ",\"total_time\":" << preprocessing_time + search_time
            << ",\"candidates\":null"
            << ",\"occurs\":" << occurs
            << "}\n";
}