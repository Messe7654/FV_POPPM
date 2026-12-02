#ifndef CONCAT_VIEW_H
#define CONCAT_VIEW_H

#include <ranges>
#include <cstddef>
#include <iterator>

namespace ksc {
  template <std::ranges::random_access_range R1, std::ranges::random_access_range R2>
    requires std::same_as<std::ranges::range_value_t<R1>, std::ranges::range_value_t<R2>>
  class concat_view : public std::ranges::view_interface<concat_view<R1, R2>> {
    const R1* r1_;
    const R2* r2_;

  public:
    using value_type = std::ranges::range_value_t<R1>;
    using size_type = std::size_t;

    concat_view() = default;

    concat_view(const R1& r1, const R2& r2) : r1_(&r1), r2_(&r2) {
    }

    [[nodiscard]] size_type size() const {
      return std::ranges::size(*r1_) + std::ranges::size(*r2_);
    }

    value_type operator[](size_type i) const {
      size_type size1 = std::ranges::size(*r1_);
      if (i < size1) return (*r1_)[i];
      return (*r2_)[i - size1];
    }

  private:
    class iterator {
      const concat_view* view_;
      size_type pos_{};

    public:
      using iterator_category = std::random_access_iterator_tag;
      using value_type = concat_view::value_type;
      using difference_type = std::ptrdiff_t;
      using reference = value_type;
      using pointer = void;

      iterator() = default;

      iterator(const concat_view* view, size_type pos) : view_(view), pos_(pos) {
      }

      reference operator*() const { return (*view_)[pos_]; }
      reference operator[](difference_type n) const { return (*view_)[pos_ + n]; }

      iterator& operator++() {
        ++pos_;
        return *this;
      }

      iterator operator++(int) {
        auto tmp = *this;
        ++(*this);
        return tmp;
      }

      iterator& operator--() {
        --pos_;
        return *this;
      }

      iterator operator--(int) {
        auto tmp = *this;
        --(*this);
        return tmp;
      }

      iterator& operator+=(difference_type n) {
        pos_ += n;
        return *this;
      }

      iterator& operator-=(difference_type n) {
        pos_ -= n;
        return *this;
      }

      friend iterator operator+(iterator it, difference_type n) { return iterator(it.view_, it.pos_ + n); }
      friend iterator operator+(difference_type n, iterator it) { return iterator(it.view_, it.pos_ + n); }
      friend iterator operator-(iterator it, difference_type n) { return iterator(it.view_, it.pos_ - n); }

      friend difference_type operator-(iterator lhs, iterator rhs) {
        return static_cast<difference_type>(lhs.pos_) - rhs.pos_;
      }

      friend bool operator==(const iterator& lhs, const iterator& rhs) = default;
      friend bool operator<(const iterator& lhs, const iterator& rhs) { return lhs.pos_ < rhs.pos_; }
      friend bool operator>(const iterator& lhs, const iterator& rhs) { return lhs.pos_ > rhs.pos_; }
      friend bool operator<=(const iterator& lhs, const iterator& rhs) { return lhs.pos_ <= rhs.pos_; }
      friend bool operator>=(const iterator& lhs, const iterator& rhs) { return lhs.pos_ >= rhs.pos_; }
    };

  public:
    iterator begin() const { return iterator(this, 0); }
    iterator end() const { return iterator(this, size()); }
  };
}

#endif
