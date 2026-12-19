#ifndef BINARY_TREE_H
#define BINARY_TREE_H
#include "Validation.h"
#include <algorithm>
#include <iostream>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

template <typename T>
class BinaryTree {
private:
    int _depth = -1;
    std::vector<std::vector<T>> _tree;

    void checkNode(int n, int i) const
    {
        if (n < 0 || n > _depth || i < 0 || i > n)
            throw std::out_of_range("Invalid tree node.");
    }
private:
    template <typename V>
    static constexpr bool invalid_value =
        std::is_same_v<T, bool> ? !std::is_same_v<std::decay_t<V>, bool> :
        (std::is_arithmetic_v<T> && !finance_detail::is_character<T>
            ? finance_detail::invalid_number<V>
            : !std::is_convertible_v<V, T>);

public:
    BinaryTree() = default;
    BinaryTree(const BinaryTree&) = default;
    BinaryTree& operator=(const BinaryTree& other)
    {
        if (this != &other) {
            BinaryTree copy(other);
            _tree.swap(copy._tree);
            _depth = copy._depth;
        }
        return *this;
    }
    BinaryTree(BinaryTree&& other) noexcept
        : _depth(std::exchange(other._depth, -1)), _tree(std::move(other._tree))
    {
        other._tree.clear();
    }
    BinaryTree& operator=(BinaryTree&& other) noexcept
    {
        if (this != &other) {
            _tree = std::move(other._tree);
            _depth = std::exchange(other._depth, -1);
            other._tree.clear();
        }
        return *this;
    }

    void setDepth(int depth)
    {
        if (depth < 0)
            throw std::invalid_argument("Depth must be non-negative.");
        const std::size_t rows = static_cast<std::size_t>(depth) + 1;
        if (rows < _tree.size()) {
            // Release discarded rows and excess outer capacity without copying nodes.
            std::vector<std::vector<T>> compact;
            compact.reserve(rows);
            for (std::size_t n = 0; n < rows; ++n)
                compact.push_back(std::move(_tree[n]));
            _tree.swap(compact);
        } else if (rows > _tree.size()) {
            const std::size_t oldRows = _tree.size();
            _tree.resize(rows);
            try {
                for (std::size_t n = oldRows; n < rows; ++n)
                    _tree[n].resize(n + 1);
            } catch (...) {
                _tree.resize(oldRows);
                throw;
            }
        }
        _depth = depth;
    }

    void setNode(int n, int i, T value)
    {
        checkNode(n, i);
        if constexpr (std::is_floating_point_v<T>) {
            if (!std::isfinite(value))
                throw std::invalid_argument("Node value must be finite.");
        }
        _tree[static_cast<std::size_t>(n)][static_cast<std::size_t>(i)] = std::move(value);
    }
    T getNode(int n, int i) const
    {
        checkNode(n, i);
        return _tree[static_cast<std::size_t>(n)][static_cast<std::size_t>(i)];
    }

    void display() const
    {
        if (_tree.empty())
            return;
        std::size_t maxWidth = 1;
        for (const auto& row : _tree)
            for (const auto& value : row) {
                std::ostringstream text;
                text << value;
                maxWidth = std::max(maxWidth, text.str().size());
            }
        const std::size_t depth = _tree.size() - 1;
        const std::size_t step = std::max(std::size_t{2}, (maxWidth + 2) / 2);
        const std::size_t margin = maxWidth / 2;
        if (depth > (std::string().max_size() - maxWidth) / (2 * step))
            throw std::length_error("Tree display is too wide.");
        const std::size_t width = 2 * depth * step + maxWidth;

        for (std::size_t n = 0; n <= depth; ++n) {
            std::string nodes(width, ' ');
            for (std::size_t i = 0; i < _tree[n].size(); ++i) {
                std::ostringstream text;
                text << _tree[n][i];
                const std::string label = text.str();
                const std::size_t center = margin + (depth - n + 2 * i) * step;
                nodes.replace(center - label.size() / 2, label.size(), label);
            }
            std::cout << nodes << '\n';
            if (n == depth)
                break;
            std::string branches(width, ' ');
            for (std::size_t i = 0; i < _tree[n].size(); ++i) {
                const std::size_t center = margin + (depth - n + 2 * i) * step;
                branches[center - 1] = '/';
                branches[center + 1] = '\\';
            }
            std::cout << branches << '\n';
        }
    }

    template <typename N, std::enable_if_t<finance_detail::invalid_index<N>, int> = 0>
    void setDepth(N) = delete;
    template <typename N, typename I, typename V,
        std::enable_if_t<finance_detail::invalid_index<N> ||
                         finance_detail::invalid_index<I> || invalid_value<V>, int> = 0>
    void setNode(N, I, V) = delete;
    template <typename N, typename I,
        std::enable_if_t<finance_detail::invalid_index<N> ||
                         finance_detail::invalid_index<I>, int> = 0>
    T getNode(N, I) const = delete;
};
#endif


