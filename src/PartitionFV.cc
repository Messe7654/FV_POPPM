#include <chrono>
#include <fstream>
#include <iostream>
#include <tuple>
#include <vector>

#include "include/nearest_representation.hpp"

struct result {
  int64_t preprocessing_time;
  int64_t search_time;
  int candidates;
  int false_positives;
  int occurs;
};

result PartitionFV(const std::vector<int>& T, const std::vector<int>&P) {
  if (P.empty() || T.size() < P.size()) {
    return {0, 0, 0, 0, 0};
  }
  std::chrono::system_clock::time_point start, end;


  start = std::chrono::high_resolution_clock::now();
  std::vector<int> KP, KN, RP, RN;
  std::tie(KP, KN) = compute_nearest_rep(P.begin(), P.end());
  std::tie(RP, RN) = compute_nearest_rep(P.rbegin(), P.rend());

  int occur{0}, candidates{0}, false_positive{0};

  int N = static_cast<int>(T.size());
  int M = static_cast<int>(P.size());

  unsigned decoded_pattern     = 0U;
  unsigned decoded_text_window = 0U;
  unsigned mask                = 0U;

  for (int i{0}; i + 1 < M; ++i) {
    decoded_pattern <<= 1;
    decoded_pattern  |= static_cast<unsigned>(P[i] < P[i + 1]);

    decoded_text_window <<= 1;
    decoded_text_window  |= static_cast<unsigned>(T[i] < T[i + 1]);

    mask <<= 1;
    mask  |= 1;
  }
  end = std::chrono::high_resolution_clock::now();

  auto preprocessing_time = (end - start).count();

  start = std::chrono::high_resolution_clock::now();

  for (int i{0}; i + M <= N; ++i) {
    if (__builtin_popcount(decoded_pattern ^ decoded_text_window) <= 1) [[unlikely]] {
      ++candidates;

      int left_idx = 1;
      for (; left_idx < M; ++left_idx) {
        bool cond_prev = (KP[left_idx] == -kInf || T[i + KP[left_idx]] < T[i + left_idx]);
        bool cond_next = (KN[left_idx] ==  kInf || T[i + left_idx] < T[i + KN[left_idx]]);

        if (cond_prev ^ cond_next) break;
      }

      if (left_idx == M) {
        occur += M;
      }
      else {
        int right_idx = 1;
        for (; right_idx < M; ++right_idx) {
          bool cond_prev = (RP[right_idx] == -kInf || T[i + M - 1 - RP[right_idx]] < T[i + M - 1 - right_idx]);
          bool cond_next = (RN[right_idx] ==  kInf || T[i + M - 1 - right_idx] < T[i + M - 1 - RN[right_idx]]);

          if (cond_prev ^ cond_next) break;
        }

        if (M - right_idx <= left_idx) {
          occur += left_idx - (M - right_idx) + 1;
        }
        else {
          ++false_positive;
        }
      }
    }

    decoded_text_window <<= 1;
    decoded_text_window &= mask;
    decoded_text_window |= static_cast<unsigned>(T[i + M - 1] < T[i + M]);
  }

  end = std::chrono::high_resolution_clock::now();
  auto search_time = (end - start).count();

  return {
    preprocessing_time,
    search_time,
    candidates,
    false_positive,
    occur
  };
}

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

  auto [preprocessing_time,
        search_time,
        candidates,
        false_positive,
        occur
        ] = PartitionFV(T, P);

  std::cout << "{\"implementation\":\"PartitionFV\""
            << ",\"total_time\":" << preprocessing_time + search_time
            << ",\"candidates\":" << candidates
            << ",\"occurs\":" << occur
            << "}\n";
  return 0;
}
