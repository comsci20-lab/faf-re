// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include <cstddef>
#include <cstdint>
#include <functional>
#include <utility>

#include "legacy/containers/RbTree.h"

#ifndef MSVC8_SET_NOEXCEPT
#define MSVC8_SET_NOEXCEPT noexcept
#endif

#pragma pack(push, 4)

namespace fa
{
  /**
   * \brief Owning MSVC8-layout `std::set`.
   *
   * All red-black mechanics live in `detail::rb_tree` (RbTree.h), which this
   * container shares with `fa::map`; the key extractor is the identity, so
   * `value_type` is the key itself.
   *
   * The container is the `{_Myhead, _Mysize}` pair with the comparator
   * empty-base-optimised away.
   */
  template <class Key, class Less = std::less<Key>, class Alloc = default_rb_allocator<Key>>
  class set
  {
    using traits = detail::rb_set_traits<Key, Less, Alloc>;
    using tree_type = detail::rb_tree<traits, Alloc>;

  public:
    // -------- public aliases --------
    using key_type = Key;
    using value_type = Key;
    using allocator_type = Alloc;
    using size_type = std::uint32_t;
    using difference_type = std::ptrdiff_t;
    using key_compare = Less;
    using value_compare = Less;
    using reference = const value_type&;
    using const_reference = const value_type&;

    /** Set elements are immutable, so both cursors are the const iterator. */
    using const_iterator = detail::rb_iterator<traits, true>;
    using iterator = const_iterator;

    // -------- ctor/dtor --------
    set() MSVC8_SET_NOEXCEPT {}
    explicit set(
      const key_compare& comp,
      const allocator_type& alloc = allocator_type()
    )
      : tree_(comp, alloc)
    {}
    explicit set(
      const allocator_type& alloc
    )
      : tree_(alloc)
    {}

    /**
     * VC8's `_Tree(_Iter _First, _Iter _Last)`: an empty tree, then
     * `insert(_First, _Last)`.
     */
    template <class InputIt>
    set(
      InputIt first,
      InputIt last,
      const key_compare& comp = key_compare(),
      const allocator_type& alloc = allocator_type()
    )
      : tree_(comp, alloc)
    {
      insert(first, last);
    }

    set(
      std::initializer_list<value_type> init,
      const key_compare& comp = key_compare(),
      const allocator_type& alloc = allocator_type()
    )
      : tree_(comp, alloc)
    {
      insert(init.begin(), init.end());
    }

    /**
     * Stands a fresh empty tree up and copies every key across through `_Copy`. `UserUnit::AddToSelectionSet` uses it
     * to snapshot a unit's selection-set names before mutating the target's.
     */
    set(
      const set& o
    )
      : tree_(o.tree_)
    {}
    set(
      const set& o,
      const allocator_type& alloc
    )
      : tree_(o.tree_, alloc)
    {}
    set& operator=(
      const set& o
    )
    {
      tree_ = o.tree_;
      return *this;
    }
    set(
      set&& o
    ) MSVC8_SET_NOEXCEPT :
      tree_(
        std::move(o.tree_)
      )
    {}
    set(
      set&& o,
      const allocator_type& alloc
    )
      : tree_(std::move(o.tree_), alloc)
    {}
    set& operator=(
      set&& o
    ) MSVC8_SET_NOEXCEPT
    {
      tree_ = std::move(o.tree_);
      return *this;
    }

    // -------- iterators --------
    [[nodiscard]] iterator begin() const MSVC8_SET_NOEXCEPT
    {
      return iterator(tree_.leftmost());
    }
    [[nodiscard]] iterator end() const MSVC8_SET_NOEXCEPT
    {
      return iterator(tree_.header());
    }
    [[nodiscard]] iterator cbegin() const MSVC8_SET_NOEXCEPT
    {
      return begin();
    }
    [[nodiscard]] iterator cend() const MSVC8_SET_NOEXCEPT
    {
      return end();
    }

    // -------- capacity --------
    [[nodiscard]] bool empty() const MSVC8_SET_NOEXCEPT
    {
      return tree_.empty();
    }
    [[nodiscard]] size_type size() const MSVC8_SET_NOEXCEPT
    {
      return tree_.size();
    }

    [[nodiscard]] key_compare key_comp() const
    {
      return tree_.key_comp();
    }
    [[nodiscard]] value_compare value_comp() const
    {
      return tree_.key_comp();
    }

    // -------- lookup --------
    /**
     * Runs the `_Lbound` descent and confirms the landed key is not ordered
     * after the probe, returning `end()` when the key is absent.
     */
    [[nodiscard]] iterator find(
      const key_type& k
    ) const
    {
      return iterator(tree_.find_node(k));
    }

    /**
     * `rb_tree::count` (RbTree.h) carries this method's real address
     * (`fa::set<fa::string>`) -- see that citation for the full evidence trail.
     */
    [[nodiscard]] size_type count(
      const key_type& k
    ) const
    {
      return tree_.count(k);
    }

    /** C++20 membership test: the same node walk as `find(k) != end()`. */
    [[nodiscard]] bool contains(
      const key_type& k
    ) const
    {
      return tree_.find_node(k) != tree_.header();
    }

    [[nodiscard]] iterator lower_bound(
      const key_type& k
    ) const
    {
      return iterator(tree_.lower_bound_node(k));
    }
    [[nodiscard]] iterator upper_bound(
      const key_type& k
    ) const
    {
      return iterator(tree_.upper_bound_node(k));
    }

    /**
     * `rb_tree::equal_range` (RbTree.h) carries this method's real addresses (`fa::set<std::uint32_t>`) -- see that
     * citation for the full evidence trail.
     */
    [[nodiscard]] std::pair<iterator, iterator> equal_range(
      const key_type& k
    ) const
    {
      const std::pair<typename tree_type::node_type*, typename tree_type::node_type*> range = tree_.equal_range(k);
      return {iterator(range.first), iterator(range.second)};
    }

    // -------- modifiers --------
    void clear() MSVC8_SET_NOEXCEPT
    {
      tree_.clear();
    }

    std::pair<iterator, bool> insert(
      const value_type& v
    )
    {
      const std::pair<typename tree_type::node_type*, bool> result = tree_.insert_unique(v);
      return {iterator(result.first), result.second};
    }

    std::pair<iterator, bool> insert(
      value_type&& v
    )
    {
      return emplace(std::move(v));
    }

    /**
     * VC8's `_Tree::insert(_Iter _First, _Iter _Last)`: `insert(*_First)` per element. `*first` may convert to
     * `value_type`.
     */
    template <class InputIt>
    void insert(
      InputIt first,
      const InputIt last
    )
    {
      for (; first != last; ++first) {
        const value_type& value = *first;
        insert(value);
      }
    }

    template <class... Args>
    std::pair<iterator, bool> emplace(
      Args&&... args
    )
    {
      const std::pair<typename tree_type::node_type*, bool> result = tree_.emplace_unique(std::forward<Args>(args)...);
      return {iterator(result.first), result.second};
    }

    /**
     * Unlinks the node under `pos`, repairs the black-height deficit, frees the node and returns a cursor on the
     * following element. Emitted via `InfluenceGrid::RemoveEntry`'s `entries.erase(it)`.
     */
    iterator erase(
      iterator pos
    )
    {
      return iterator(tree_.erase_node(pos.node()));
    }

    /**
     * `rb_tree::erase(const key_type&)` (RbTree.h) carries this method's real addresses (`fa::set<std::uint32_t>`) --
     * see that citation for the full evidence trail.
     */
    size_type erase(
      const key_type& k
    )
    {
      return tree_.erase(k);
    }

    /**
     * Erases `[first, last)` and returns a cursor on the first survivor. The whole-tree fast path and the
     * `erase(_First++)` walk both live on `rb_tree::erase_range` - see the address block there.
     */
    iterator erase(
      iterator first,
      iterator last
    )
    {
      return iterator(tree_.erase_range(first.node(), last.node()));
    }

    void swap(
      set& other
    ) MSVC8_SET_NOEXCEPT
    {
      tree_.swap(other.tree_);
    }

  private:
    tree_type tree_;
  };

  /**
   * \brief Owning MSVC8-layout `std::multiset`.
   *
   * The same `_Tree` as `set`, instantiated with `_Multi = true`: equivalent
   * keys are allowed and land in insertion order, and the hinted insert takes
   * the non-strict `_Multi` branch that falls back to `insert_equal`. Same
   * head, same node.
   *
   * Unlike `set`, `iterator` hands out `value_type&`, because VC8's did:
   * Dinkumware's `_Tree::iterator` stayed mutable for the set containers until
   * VC10 made it the const iterator, and engine code wrote the non-key half of
   * an element through it. The spatial database does exactly that -- it stores
   * the moved entry's box and owning leaf lane through the entry's iterator.
   * Changing the key that way is as undefined here as it was then.
   *
   * `moho::SpatialMap<T>` (moho/mesh/SpatialDb.h) is the instantiation this
   * models.
   */
  template <class Key, class Less = std::less<Key>, class Alloc = default_rb_allocator<Key>>
  class multiset
  {
    using traits = detail::rb_set_traits<Key, Less, Alloc>;
    using tree_type = detail::rb_tree<traits, Alloc>;

  public:
    using key_type = Key;
    using value_type = Key;
    using allocator_type = Alloc;
    using size_type = std::uint32_t;
    using difference_type = std::ptrdiff_t;
    using key_compare = Less;
    using value_compare = Less;
    using reference = value_type&;
    using const_reference = const value_type&;

    using iterator = detail::rb_iterator<traits, false>;
    using const_iterator = detail::rb_iterator<traits, true>;

    multiset() {}
    explicit multiset(
      const key_compare& comp,
      const allocator_type& alloc = allocator_type()
    )
      : tree_(comp, alloc)
    {}
    explicit multiset(
      const allocator_type& alloc
    )
      : tree_(alloc)
    {}
    template <class InputIt>
    multiset(
      InputIt first,
      InputIt last,
      const key_compare& comp = key_compare(),
      const allocator_type& alloc = allocator_type()
    )
      : tree_(comp, alloc)
    {
      for (; first != last; ++first) {
        insert(*first);
      }
    }

    multiset(
      std::initializer_list<value_type> init,
      const key_compare& comp = key_compare(),
      const allocator_type& alloc = allocator_type()
    )
      : tree_(comp, alloc)
    {
      for (const auto& item : init) {
        insert(item);
      }
    }

    multiset(
      const multiset& o
    )
      : tree_(o.tree_)
    {}
    multiset(
      const multiset& o,
      const allocator_type& alloc
    )
      : tree_(o.tree_, alloc)
    {}
    multiset& operator=(
      const multiset& o
    )
    {
      tree_ = o.tree_;
      return *this;
    }
    multiset(
      multiset&& o
    ) MSVC8_SET_NOEXCEPT :
      tree_(
        std::move(o.tree_)
      )
    {}
    multiset(
      multiset&& o,
      const allocator_type& alloc
    )
      : tree_(std::move(o.tree_), alloc)
    {}
    multiset& operator=(
      multiset&& o
    ) MSVC8_SET_NOEXCEPT
    {
      tree_ = std::move(o.tree_);
      return *this;
    }

    [[nodiscard]] iterator begin() noexcept
    {
      return iterator(tree_.leftmost());
    }
    [[nodiscard]] const_iterator begin() const noexcept
    {
      return const_iterator(tree_.leftmost());
    }

    [[nodiscard]] iterator end() noexcept
    {
      return iterator(tree_.header());
    }
    [[nodiscard]] const_iterator end() const noexcept
    {
      return const_iterator(tree_.header());
    }

    [[nodiscard]] bool empty() const MSVC8_SET_NOEXCEPT
    {
      return tree_.empty();
    }
    [[nodiscard]] size_type size() const MSVC8_SET_NOEXCEPT
    {
      return tree_.size();
    }
    [[nodiscard]] key_compare key_comp() const
    {
      return tree_.key_comp();
    }

    /**
     * Always inserts; equivalent keys keep insertion order. See `rb_tree::insert_equal`, which carries the
     * `_Tree::insert` body this returns `.first` of.
     */
    iterator insert(
      const value_type& v
    )
    {
      return iterator(tree_.insert_equal(v));
    }

    /**
     * The `_Multi` hinted insert. See `rb_tree::insert_hint_equal`, which
     * carries the body.
     */
    iterator insert(
      const_iterator hint,
      const value_type& v
    )
    {
      return iterator(tree_.insert_hint_equal(hint, v));
    }

    iterator erase(
      const_iterator pos
    )
    {
      return iterator(tree_.erase_node(pos.node()));
    }
    iterator erase(
      const_iterator first,
      const_iterator last
    )
    {
      return iterator(tree_.erase_range(first.node(), last.node()));
    }

    void clear() MSVC8_SET_NOEXCEPT
    {
      tree_.clear();
    }
    void swap(
      multiset& other
    ) MSVC8_SET_NOEXCEPT
    {
      tree_.swap(other.tree_);
    }

  private:
    tree_type tree_;
  };
} // namespace fa

#pragma pack(pop)
