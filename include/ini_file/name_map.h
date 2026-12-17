#pragma once

#include <algorithm>
#include <cstddef>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

namespace ini_file {

namespace detail {

/// Приводит ASCII-буквы имени к нижнему регистру; прочие байты остаются без изменений.
inline std::string fold_ascii_case(std::string_view name) {
    std::string folded(name);
    std::transform(folded.begin(), folded.end(), folded.begin(), [](char c) {
        return (c >= 'A' && c <= 'Z') ? static_cast<char>(c - 'A' + 'a') : c;
    });
    return folded;
}

}  // namespace detail

/**
 * @brief Набор значений по имени: порядок добавления и поиск без учёта регистра.
 * @details Имена сравниваются без учёта регистра ASCII-букв, как в INI-файлах
 * Windows. Запись хранит написание имени, с которым она была добавлена впервые.
 * Обход идёт в порядке добавления.
 * @tparam T Тип значения; должен иметь конструктор по умолчанию и `operator==`.
 */
template <typename T>
class NameMap {
   public:
    using value_type = std::pair<std::string, T>;
    using const_iterator = typename std::vector<value_type>::const_iterator;
    using size_type = std::size_t;

    /// Возвращает значение по имени либо `nullptr`.
    const T* find(std::string_view name) const {
        const auto it = index_.find(detail::fold_ascii_case(name));
        return it == index_.end() ? nullptr : &entries_[it->second].second;
    }

    T* find(std::string_view name) {
        return const_cast<T*>(std::as_const(*this).find(name));
    }

    /// Возвращает значение по имени, добавляя запись со значением по умолчанию, если её нет.
    T& get_or_add(std::string_view name) {
        std::string folded = detail::fold_ascii_case(name);
        const auto it = index_.find(folded);
        if (it != index_.end()) {
            return entries_[it->second].second;
        }
        index_.emplace(std::move(folded), entries_.size());
        entries_.emplace_back(std::string(name), T{});
        return entries_.back().second;
    }

    /// Удаляет запись; возвращает `false`, если её не было.
    bool erase(std::string_view name) {
        const auto it = index_.find(detail::fold_ascii_case(name));
        if (it == index_.end()) {
            return false;
        }
        entries_.erase(entries_.begin() + static_cast<std::ptrdiff_t>(it->second));
        rebuild_index();
        return true;
    }

    void clear() {
        entries_.clear();
        index_.clear();
    }

    bool empty() const { return entries_.empty(); }
    size_type size() const { return entries_.size(); }
    const_iterator begin() const { return entries_.begin(); }
    const_iterator end() const { return entries_.end(); }

    /// Наборы равны, если содержат те же имена (без учёта регистра) с равными значениями; порядок не важен.
    friend bool operator==(const NameMap& lhs, const NameMap& rhs) {
        if (lhs.size() != rhs.size()) {
            return false;
        }
        return std::all_of(lhs.begin(), lhs.end(), [&rhs](const value_type& entry) {
            const T* other = rhs.find(entry.first);
            return other != nullptr && *other == entry.second;
        });
    }

   private:
    void rebuild_index() {
        index_.clear();
        for (std::size_t i = 0; i < entries_.size(); ++i) {
            index_.emplace(detail::fold_ascii_case(entries_[i].first), i);
        }
    }

    std::vector<value_type> entries_;
    std::unordered_map<std::string, std::size_t> index_;  ///< Имя в нижнем регистре -> позиция в entries_.
};

}  // namespace ini_file
