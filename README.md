# Order-preserving pattern matching with partition

This repository contains the `OPART_Z` and `OPART_RK` implementations and their experiment inputs.

## Build and run

Run the following commands from the repository root with GCC and its C++20 standard library.

```sh
mkdir -p build
g++ -std=c++20 -O3 -march=native -I. src/OPART_Z.cc -o build/OPART_Z
g++ -std=c++20 -O3 -march=native -I. src/OPART_RK.cc -o build/OPART_RK

./build/OPART_Z data/PM/text.txt < data/PM/pattern_6/1.in
./build/OPART_RK data/PM/text.txt < data/PM/pattern_6/1.in
```

The program takes the text path as its first argument and reads the pattern from standard input. Each file starts with a sequence length, followed by that many whitespace-separated integers.

Each run prints one JSON object.

| Field | Meaning |
| --- | --- |
| `implementation` | `z` or `rk`. |
| `total_time` | Sum of the measured phases, in nanoseconds. For Z this covers preprocessing and search. For RK this covers preprocessing and a single search pass that filters windows and verifies candidates. File reading is outside these measurements. |
| `candidates` | Number of text windows that pass the RK filter. Z reports `null`. |
| `occurs` | Total number of matching partition positions across the text windows, using the implementations' counting convention. |

## Experiment inputs

Each dataset has one `text.txt` and 1,000 patterns per length (6, 8, 10, 12, and 14).
Patterns are stored as `data/<dataset>/pattern_<length>/<case>.in`.

| Dataset | Text length | Source |
| --- | ---: | --- |
| [PM](data/PM/info.txt) | 41,757 | Song Chen (2015), [Beijing PM2.5](https://doi.org/10.24432/C5JS49), UCI Machine Learning Repository. |
| [Voltage](data/Voltage/info.txt) | 2,049,280 | Georges Hebrail and Alice Berard (2006), [Individual Household Electric Power Consumption](https://doi.org/10.24432/C58K54), UCI Machine Learning Repository. |
| [WT](data/WT/info.txt) | 15,890 | Coastal water temperatures from Incheon, obtained from the [Korea Meteorological Administration Data Portal](https://data.kma.go.kr/data/sea/selectBuoyRltmList.do?pgmNo=52#). A free account is required to sign in and download the source data. |
| [RANDOM](data/RANDOM/info.txt) | 500,000 | Synthetic sequence of random integers from 1 through 64. |

The two UCI source datasets are available under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/).
