// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <utility>

#include "legacy/containers/RbTree.h"

#pragma pack(push, 4)

namespace fa
{
  /**
   * \brief Owning MSVC8-layout `std::map`.
   *
   * All red-black mechanics live in `detail::rb_tree` (RbTree.h), which this
   * container shares with `fa::set`; the only difference between the two is
   * the traits' key extractor - `set` extracts the value itself, `map` extracts
   * `value_type::first`.
   *
   * The container is the `{_Myhead, _Mysize}` pair with the comparator
   * empty-base-optimised away.
   *
   * Iterator stepping is documented on `detail::rb_increment` /
   * `detail::rb_decrement`.
   *
   * Note: this container used to be a non-owning inspection facade with an
   * `adopt(header, size)` factory. Adopting foreign tree memory is unsound now
   * that the container frees what it holds, so `adopt` and the raw-header
   * constructor are gone; nothing in `src/ **` referenced them.
   */
  template <
    class Key,
    class T,
    class Less = std::less<Key>,
    class Alloc = default_rb_allocator<std::pair<const Key, T>>>
  class map
  {
    using traits = detail::rb_map_traits<Key, T, Less, Alloc>;
    using tree_type = detail::rb_tree<traits, Alloc>;
    using node_type = typename tree_type::node_type;

  public:
    using key_type = Key;
    using mapped_type = T;
    using value_type = std::pair<const Key, T>;
    using key_compare = Less;
    using allocator_type = Alloc;
    using size_type = std::size_t;
    using difference_type = std::ptrdiff_t;
    using reference = value_type&;
    using const_reference = const value_type&;

    using iterator = detail::rb_iterator<traits, false>;
    using const_iterator = detail::rb_iterator<traits, true>;

    // ---- ctor / dtor ------------------------------------------------------

    map() noexcept {}
    explicit map(
      const key_compare& comp,
      const allocator_type& alloc = allocator_type()
    )
      : tree_(comp, alloc)
    {}

    explicit map(
      const allocator_type& alloc
    )
      : tree_(alloc)
    {}

    /**
     * MSVC8 `_Tree::_Tree(const _Myt&)`: a fresh empty tree plus a `_Copy`
     * walk of the source, shared with `fa::set` through `rb_tree`.
     */
    map(
      const map& o
    )
      : tree_(o.tree_)
    {}

    map(
      const map& o,
      const allocator_type& alloc
    )
      : tree_(o.tree_, alloc)
    {}
    map& operator=(
      const map& o
    )
    {
      tree_ = o.tree_;
      return *this;
    }
    map(
      map&& o
    ) noexcept
      : tree_(std::move(o.tree_))
    {}
    map(
      map&& o,
      const allocator_type& alloc
    )
      : tree_(std::move(o.tree_), alloc)
    {}
    map& operator=(
      map&& o
    ) noexcept
    {
      tree_ = std::move(o.tree_);
      return *this;
    }

    template <class InputIt>
    map(
      InputIt first,
      InputIt last,
      const key_compare& comp = key_compare(),
      const allocator_type& alloc = allocator_type()
    )
      : tree_(comp, alloc)
    {
      insert(first, last);
    }

    map(
      std::initializer_list<value_type> init,
      const key_compare& comp = key_compare(),
      const allocator_type& alloc = allocator_type()
    )
      : tree_(comp, alloc)
    {
      insert(init.begin(), init.end());
    }

    // ---- observers --------------------------------------------------------

    [[nodiscard]] key_compare key_comp() const
    {
      return tree_.key_comp();
    }

    [[nodiscard]] size_type size() const noexcept
    {
      return tree_.size();
    }
    [[nodiscard]] bool empty() const noexcept
    {
      return tree_.empty();
    }

    /** Header sentinel pointer (for low-level diagnostics). */
    [[nodiscard]] const void* header_ptr() const noexcept
    {
      return tree_.header();
    }

    /** Checks the header self-link invariants (non-exhaustive). */
    [[nodiscard]] bool basic_sanity() const noexcept
    {
      const node_type* const head = tree_.header();
      if (head == nullptr || head->isNil == 0) {
        return false;
      }
      const bool emptyTree = head->parent == head && head->left == head && head->right == head;
      return emptyTree ? tree_.size() == 0 : tree_.size() != 0;
    }

    // ---- iteration --------------------------------------------------------

    /**
     * The map-header initialisers for the seven `RRuleGameRulesImpl` blueprint
     * tables: seat the sentinel head, self-link it and zero the size.
     */
    [[nodiscard]] iterator begin() noexcept
    {
      return iterator(tree_.leftmost());
    }
    [[nodiscard]] const_iterator begin() const noexcept
    {
      return const_iterator(tree_.leftmost());
    }
    [[nodiscard]] const_iterator cbegin() const noexcept
    {
      return begin();
    }

    [[nodiscard]] iterator end() noexcept
    {
      return iterator(tree_.header());
    }
    [[nodiscard]] const_iterator end() const noexcept
    {
      return const_iterator(tree_.header());
    }
    [[nodiscard]] const_iterator cend() const noexcept
    {
      return end();
    }

    // ---- lookup -----------------------------------------------------------

    /**
     * `UiKeyActionMap`/`fa::map<UiKeyMask, fa::string>::find` --
     * `gUiKeyActionMap` (`moho/ui/UiRuntimeTypes.cpp:1394`). Sole confirmed
     * caller in this sweep is `moho::CUIKeyHandler::OnKeyDown`
     * (`moho/ui/UiRuntimeTypes.h`/`.cpp`), which looks up the packed
     * shift/ctrl/alt/keycode chord and runs the bound command string through
     * `moho::CON_Execute` on a hit.
     */
    /**
     * `fa::map<fa::string, float>::find` -- `Unit:: ArmorMultipliers` in `moho/unit/core/Unit.h`.
     */
    [[nodiscard]] iterator find(
      const key_type& k
    )
    {
      return iterator(tree_.find_node(k));
    }
    [[nodiscard]] const_iterator find(
      const key_type& k
    ) const
    {
      return const_iterator(tree_.find_node(k));
    }

    /**
     * `rb_tree::count` (RbTree.h) carries this method's real address (a `fa::set<fa::string>` instantiation -- the same
     * shared `_Tree::count` member `map` and `set` both compile down to).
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
    )
    {
      return iterator(tree_.lower_bound_node(k));
    }
    [[nodiscard]] const_iterator lower_bound(
      const key_type& k
    ) const
    {
      return const_iterator(tree_.lower_bound_node(k));
    }

    [[nodiscard]] iterator upper_bound(
      const key_type& k
    )
    {
      return iterator(tree_.upper_bound_node(k));
    }
    [[nodiscard]] const_iterator upper_bound(
      const key_type& k
    ) const
    {
      return const_iterator(tree_.upper_bound_node(k));
    }

    /**
     * `rb_tree::equal_range` (RbTree.h) carries this method's real addresses (a `fa::set<std::uint32_t>` instantiation
     * -- the same shared `_Tree::equal_range` member `map` and `set` both compile down to).
     */
    [[nodiscard]] std::pair<iterator, iterator> equal_range(
      const key_type& k
    )
    {
      const std::pair<node_type*, node_type*> range = tree_.equal_range(k);
      return {iterator(range.first), iterator(range.second)};
    }
    [[nodiscard]] std::pair<const_iterator, const_iterator> equal_range(
      const key_type& k
    ) const
    {
      const std::pair<node_type*, node_type*> range = tree_.equal_range(k);
      return {const_iterator(range.first), const_iterator(range.second)};
    }

    /** Reference to the mapped value; asserts when the key is missing. */
    [[nodiscard]] mapped_type& at(
      const key_type& k
    )
    {
      node_type* const n = tree_.find_node(k);
      assert(!detail::rb_is_nil(n) && "fa::map::at: key not found");
      return n->value.second;
    }
    [[nodiscard]] const mapped_type& at(
      const key_type& k
    ) const
    {
      const node_type* const n = tree_.find_node(k);
      assert(!detail::rb_is_nil(n) && "fa::map::at: key not found");
      return n->value.second;
    }

    /** Mapped value pointer, or nullptr when the key is absent. */
    [[nodiscard]] mapped_type* try_get(
      const key_type& k
    ) noexcept
    {
      node_type* const n = tree_.find_node(k);
      return detail::rb_is_nil(n) ? nullptr : std::addressof(n->value.second);
    }
    [[nodiscard]] const mapped_type* try_get(
      const key_type& k
    ) const noexcept
    {
      const node_type* const n = tree_.find_node(k);
      return detail::rb_is_nil(n) ? nullptr : std::addressof(n->value.second);
    }

    // ---- modifiers --------------------------------------------------------

    /** Destroys every node and restores the empty header links. */
    void clear() noexcept
    {
      tree_.clear();
    }

    /**
     * Links a copy of `v` into the tree when its key is absent and reports
     * `true`; otherwise returns a cursor on the colliding node and `false`.
     */
    std::pair<iterator, bool> insert(
      const value_type& v
    )
    {
      const std::pair<node_type*, bool> result = tree_.insert_unique(v);
      return {iterator(result.first), result.second};
    }

    /** Hinted unique insert; a useless hint costs one extra comparison. */
    iterator insert(
      const_iterator hint,
      const value_type& v
    )
    {
      return iterator(tree_.insert_hint(hint, v));
    }

    template <class... Args>
    std::pair<iterator, bool> emplace(
      Args&&... args
    )
    {
      const std::pair<node_type*, bool> result = tree_.emplace_unique(std::forward<Args>(args)...);
      return {iterator(result.first), result.second};
    }

    /**
     * Locates the lower bound for `k`; when that cursor is `end()` or holds a
     * greater key, inserts `value_type(k, mapped_type())` at the located gap.
     * Returns a reference to the mapped value either way.
     */
    /**
     * Matches this member's find-then-conditional-insert-then-return-reference shape exactly: `where = lower_bound(k)`,
     * `where == end() || comp(k, where->first)` miss test, `insert(hint, value_type(k, mapped_type()))` on a miss.
     */
    mapped_type& operator[](
      const key_type& k
    )
    {
      iterator where = lower_bound(k);
      if (where == end() || tree_.key_comp()(k, where->first)) {
        where = insert(const_iterator(where), value_type(k, mapped_type()));
      }
      return where->second;
    }

    /** Unlinks the node under `pos`, frees it and returns a cursor on the following element. */
    iterator erase(
      const_iterator pos
    )
    {
      return iterator(tree_.erase_node(pos.node()));
    }

    /**
     * This is NOT actually `UiKeyRepeatMap::erase(const key_type&)`'s own Kept here only as a record of that fact; it
     * is not evidence for this method's own code shape.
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
      const_iterator first,
      const_iterator last
    )
    {
      return iterator(tree_.erase_range(first.node(), last.node()));
    }

    void swap(
      map& other
    ) noexcept
    {
      tree_.swap(other.tree_);
    }

  private:
    tree_type tree_;
  };

  /**
   * MSVC8's `std::multimap`: the same `_Tree` as `map`, instantiated with
   * `_Multi = true`, so the only differences are the insert (equivalent keys
   * are allowed and land in insertion order) and the absence of `operator[]`
   * and `at`. Same head, same node.
   *
   * `CAiReconDBImpl::mBlipMap` (`multimap<moho::SReconKey, moho::ReconBlip*>`,
   * ordered on the key's `sourceEntityId`) is the instantiation this models.
   */
  template <
    class Key,
    class T,
    class Less = std::less<Key>,
    class Alloc = default_rb_allocator<std::pair<const Key, T>>>
  class multimap
  {
    using traits = detail::rb_map_traits<Key, T, Less, Alloc>;
    using tree_type = detail::rb_tree<traits, Alloc>;
    using node_type = typename tree_type::node_type;

  public:
    using key_type = Key;
    using mapped_type = T;
    using value_type = std::pair<const Key, T>;
    using key_compare = Less;
    using allocator_type = Alloc;
    using size_type = std::size_t;
    using difference_type = std::ptrdiff_t;
    using reference = value_type&;
    using const_reference = const value_type&;

    using iterator = detail::rb_iterator<traits, false>;
    using const_iterator = detail::rb_iterator<traits, true>;

    multimap() noexcept {}
    explicit multimap(
      const key_compare& comp,
      const allocator_type& alloc = allocator_type()
    )
      : tree_(comp, alloc)
    {}
    explicit multimap(
      const allocator_type& alloc
    )
      : tree_(alloc)
    {}
    multimap(
      const multimap& o
    )
      : tree_(o.tree_)
    {}
    multimap(
      const multimap& o,
      const allocator_type& alloc
    )
      : tree_(o.tree_, alloc)
    {}
    multimap& operator=(
      const multimap& o
    )
    {
      if (this != &o) {
        tree_ = o.tree_;
      }
      return *this;
    }
    multimap(
      multimap&& o
    ) noexcept
      : tree_(std::move(o.tree_))
    {}
    multimap(
      multimap&& o,
      const allocator_type& alloc
    )
      : tree_(std::move(o.tree_), alloc)
    {}
    multimap& operator=(
      multimap&& o
    ) noexcept
    {
      if (this != &o) {
        tree_ = std::move(o.tree_);
      }
      return *this;
    }

    template <class InputIt>
    multimap(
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

    multimap(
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

    [[nodiscard]] size_type size() const noexcept
    {
      return tree_.size();
    }
    [[nodiscard]] bool empty() const noexcept
    {
      return tree_.empty();
    }
    [[nodiscard]] key_compare key_comp() const
    {
      return tree_.key_comp();
    }

    [[nodiscard]] iterator find(
      const key_type& k
    )
    {
      return iterator(tree_.find_node(k));
    }
    [[nodiscard]] const_iterator find(
      const key_type& k
    ) const
    {
      return const_iterator(tree_.find_node(k));
    }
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
    )
    {
      return iterator(tree_.lower_bound_node(k));
    }
    [[nodiscard]] const_iterator lower_bound(
      const key_type& k
    ) const
    {
      return const_iterator(tree_.lower_bound_node(k));
    }
    [[nodiscard]] iterator upper_bound(
      const key_type& k
    )
    {
      return iterator(tree_.upper_bound_node(k));
    }
    [[nodiscard]] const_iterator upper_bound(
      const key_type& k
    ) const
    {
      return const_iterator(tree_.upper_bound_node(k));
    }
    [[nodiscard]] std::pair<iterator, iterator> equal_range(
      const key_type& k
    )
    {
      const std::pair<node_type*, node_type*> range = tree_.equal_range(k);
      return {iterator(range.first), iterator(range.second)};
    }

    /** Always inserts; equal keys keep insertion order. See `rb_tree::insert_equal`. */
    iterator insert(
      const value_type& v
    )
    {
      return iterator(tree_.insert_equal(v));
    }
    /**
     * The `_Multi` hinted insert (`rb_tree::insert_hint_equal`). This used to route through the unique hint insert,
     * which tests the hint strictly and falls back to `insert_unique`.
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
    size_type erase(
      const key_type& k
    )
    {
      return tree_.erase(k);
    }

    void clear() noexcept
    {
      tree_.clear();
    }
    void swap(
      multimap& other
    ) noexcept
    {
      tree_.swap(other.tree_);
    }

  private:
    tree_type tree_;
  };
} // namespace fa

#pragma pack(pop)
