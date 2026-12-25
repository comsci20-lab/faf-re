// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cassert>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <iterator>
#include <new>
#include <stdexcept>
#include <type_traits>
#include <utility>

#include "legacy/containers/SlabAllocator.h"

// rb_tree has two empty bases (comparator and allocator). The MSVC ABI gives every empty base after the
// first its own storage unless the class is marked empty_bases, which would add 4 bytes to every set and
// map on 32-bit Windows; the Itanium ABI (Linux, macOS) lays both out at offset 0 without it.
#if defined(__has_declspec_attribute)
#if __has_declspec_attribute(empty_bases)
#define FA_RB_TREE_EMPTY_BASES __declspec(empty_bases)
#endif
#endif
#ifndef FA_RB_TREE_EMPTY_BASES
#define FA_RB_TREE_EMPTY_BASES
#endif

/**
 * \file RbTree.h
 * \brief Shared owning red-black tree used by `fa::set` and `fa::map`.
 *
 * The MSVC8 (VS2005) Dinkumware `std::_Tree` is the single associative-container
 * engine behind `std::set`, `std::multiset`, `std::map` and `std::multimap`.
 *
 *   container: header sentinel ("nil") node, element count
 *   node: `_Left`, `_Parent`, `_Right`, the value, then `char` `_Color` (0 = red,
 *         1 = black) and `char` `_Isnil` (1 only for the header)
 *
 * The comparator is empty-base-optimised, so a stateless `std::less` or engine
 * predicate costs nothing.
 *
 * That is what makes the iterators a single pointer wide.
 */

#pragma pack(push, 4)

namespace fa
{
  namespace detail
  {
    /** Red-black node colours, matching the MSVC8 `_Redbl` encoding. */
    inline constexpr std::uint8_t kRbRed = 0;
    inline constexpr std::uint8_t kRbBlack = 1;

    /**
     * One MSVC8 `_Tree::_Node`.
     *
     * Field order is load bearing: the value payload sits between the link
     * triplet and the colour/nil bytes, which is why node size grows with
     * `sizeof(V)` and the colour byte's address is instantiation dependent.
     */
    template <class V>
    struct rb_node
    {
      rb_node* left;
      rb_node* parent;
      rb_node* right;
      V value;
      std::uint8_t color;
      std::uint8_t isNil;
    };

    /** True for the header sentinel (and hence for every "null" child link). */
    template <class V>
    [[nodiscard]] constexpr bool rb_is_nil(
      const rb_node<V>* const n
    ) noexcept
    {
      return n->isNil != 0;
    }

    /**
     * Emitted for the session save-node map - the `map<uint32, string>` whose nodes carry `_Isnil`. Leftmost
     * (smallest) node of the subtree rooted at `n`.
     */
    template <class V>
    /**
     * outer per-parent-bone dedup map's leftmost descent,
     * `fa::map< std::uint32_t, fa::set<uint32_t>>`. Walks `_Left`
     * while `!_Isnil`, matching this member exactly. Reached from
     * `rb_increment`'s `rb_min(n-> right)` call for this same instantiation.
     *
     * One of this instantiation's "own distinct rotate/min/max helper
     * addresses" already named on `erase_node`.
     */
    /**
     */
    /**
     * Leftmost descent for the tree in `WriteArchive.h`'s `mObjRefs`: walks `_Left` while `!_Isnil`,
     * matching this member exactly (no other fields touched). Sole caller is
     * this instantiation's `erase_node` via `rb_min(fix)` when the erased node
     * was `mObjRefs`'s leftmost.
     *
     * NOTE (not yet corrected): `WriteArchive.h` declares `mObjRefs` as
     * `std::map<const void*, TrackedPointerRecord>`, but the archive code treats
     * the same field as a map ordered by the *whole* `RRef` (`mType` then
     * `mObj`), not a bare pointer. `PreCreatedPtr`, `WriteRawPointer` and a third
     * `mObjRefs.find(objectRef.mObj)` reach-in in `ArchiveSerialization.cpp` all
     * use the void*-keyed type and compile. The fix spans `WriteArchive.h`,
     * `WriteArchive.cpp` and `ArchiveSerialization.cpp`.
     */
    /**
     * Register-convention body: walks `*result` (`_Left`) while
     * `!isNil`, matching this member exactly. Sole caller is this
     * instantiation's `erase_node` via `rb_min(x)` when the erased node's
     * replacement needs `header()->left` re-seated -- same
     * "template-instantiated.
     *
     * Walks `->left` from a candidate node until the nil sentinel, matching
     * this member exactly. Two real (now-superseded) callers in the deleted
     * hand-rolled `CWldMap.cpp` implementation: the two-children branch of the
     * node-erase step (matching `erase_node`'s own `rb_min (erased->right)`
     * replacement-search below) and a post-erase `head->left`/`head->right`
     * extrema recompute walking from `head->parent` -- both now folded into
     * this member's callers (`erase_node`, `~rb_tree()`) rather than a bespoke
     * `RecomputeTerrainEnvironmentExtrema` free function.
     */
    /**
     * `fa::set<fa::string>::rb_min` --
     * `moho::AudioEngineImpl:: mPausedCategoryNames` (`AudioEngine.h`). Plain
     * `while (!n->left->isNil) n = n->left;` descent, matching this member
     * exactly. Was previously duplicated as `LeftmostPausedDescendant`
     * (`AudioEngine.cpp`, deleted by this migration).
     */
    /**
     * Plain `while (!n ->left->isNil) n = n->left;` descent, matching this member exactly. Was previously duplicated as
     * `LeftmostCategoryDescendant` (`AudioEngine.cpp`, deleted by this migration).
     */
    [[nodiscard]] rb_node<V>* rb_min(
      rb_node<V>* n
    ) noexcept
    {
      while (!rb_is_nil(n->left)) {
        n = n->left;
      }
      return n;
    }

    /**
     * Emitted for the session save-node map. Rightmost (largest) node of the subtree rooted at `n`. Mirror of `rb_min`,
     * stepping `_Right`. Reached from `erase(const_iterator)` when the erased node was the rightmost one.
     */
    template <class V>
    /**
     * descent for the tree (`WriteArchive.h`'s
     * `mObjRefs`). Walks `_Right` while `!_Isnil`,
     * matching this member exactly. Sole caller is this instantiation's
     * `erase_node` via `rb_max(fix)` when the erased node was `mObjRefs`'s
     * rightmost.
     *
     * Not corrected here; this member's `_Right`/isNil offsets are
     * independently confirmed and unaffected.
     */
    /**
     * `fa::set<fa::string>::rb_max` -- `moho::AudioEngineImpl:: mPausedCategoryNames` (`AudioEngine.h`). Plain
     * `while (!n->right-> isNil) n = n->right;` descent, matching this member exactly.
     */
    [[nodiscard]] rb_node<V>* rb_max(
      rb_node<V>* n
    ) noexcept
    {
      while (!rb_is_nil(n->right)) {
        n = n->right;
      }
      return n;
    }

    /**
     * Steps one tree iterator to its in-order successor. With a real right subtree the successor is that subtree's
     * leftmost node; otherwise it is the nearest ancestor whose left subtree contains the node.
     */
    template <class V>
    /**
     * `fa::map<uint32_t, moho::RUnitBlueprint*>::operator[]`'s hint-validation
     * increment.
     */
    /**
     * `fa::set<fa::string>::rb_increment` --
     * `moho:: AudioEngineImpl::mPausedCategoryNames` (`AudioEngine.h`). Matches
     * this member exactly: nil no-op, `rb_min(n->right)` when the right child
     * is real, else walk up while `n == ancestor->right`. Was previously
     * duplicated as `AdvancePausedCategoryIterator` (`AudioEngine.cpp`, deleted
     * by this migration) -- that free function's own logic was correct (plain
     * iterator stepping carries no rebalancing obligation), it was simply a
     * hand-rolled reimplementation of this member rather than a call to it.
     */
    /**
     * Matches this member exactly: nil no-op (tested by pointer identity against `head_`), `rb_min(n->right)` when the
     * right child is real, else walk up while `n == ancestor->right`.
     */
    rb_node<V>* rb_increment(
      rb_node<V>* n
    ) noexcept
    {
      if (rb_is_nil(n)) {
        return n; // ++end() is a no-op in MSVC8
      }

      if (!rb_is_nil(n->right)) {
        return rb_min(n->right);
      }

      rb_node<V>* ancestor = n->parent;
      while (!rb_is_nil(ancestor) && n == ancestor->right) {
        n = ancestor;
        ancestor = ancestor->parent;
      }
      return ancestor;
    }

    /**
     * Steps one tree iterator to its in-order predecessor. From the header this yields the rightmost element
     * (`--end()`); with a real left subtree it yields that subtree's rightmost node.
     */
    template <class V>
    /**
     * lookup half of `insert_unique` for the local
     * `fa::rb_tree< moho::Resolution>` dedup tree. Standard three-way shape
     * (right-child predecessor via `rb_max`-equivalent inline walk, ancestor
     * climb, or direct left-child descent) matching this member exactly.
     */
    /**
     * `fa::map<CSndParams*, HSndEntityLoop*>`. A thin `_Node**` slot-pointer
     * wrapper adapter around this member --
     * `if(isNil(*slot)) *slot=(*slot)->right; else if(!isNil((*slot)->left)) *slot=rb_max((*slot)->left); else {
     * ancestor-walk }`
     * -- advancing `*slot` in place and returning the new node. Reached from
     * `CSndParams.cpp`'s `_Insert_lower_bound` (the per-T canonical-
     * template-helper binding for this map), which uses the predecessor check
     * during hinted/unique insert.
     */
    /**
     * `moho::CAiBrain::mBuildStructureMap`'s predecessor lookup --
     * `fa::map<moho::math::Vector2i, SBuildReserveInfo>`. A thin `_Node**`
     * slot-pointer wrapper adapter around this member; the nil (header) case
     * writes `slot->right`; the real-left-subtree case inlines the
     * `rb_max(n->left)` walk directly instead of calling out, and always
     * writes; the no-left-subtree case climbs `parent` while
     * `n == ancestor->left`, writing `*slot` only when the walked-to node is
     * not nil -- exactly this member's `rb_is_nil(n) ? n: ancestor` guard. Both
     * insert paths are reached from this map's `operator[]`:
     * `moho::func_ ScheduleBuildStructure`'s `brain->mBuildStructureMap[where]`
     * (`CAiBrain.cpp`) and `BuildReserveMapTypeInfo:: SerLoad`'s
     * `(*mapObject)[key]` (`CAiBrain.cpp`) -- the two real `operator[]` use
     * sites for this map.
     */
    /**
     * lookup for the tree (`WriteArchive.h`'s
     * `mObjRefs`).
     */
    /**
     * `fa::set<fa::string>::rb_decrement` --
     * `moho:: AudioEngineImpl::mPausedCategoryNames` (`AudioEngine.h`). Matches
     * this member exactly: nil case returns `n->right` (rightmost),
     * `rb_max(n->left)` when the left child is real, else walk up while
     * `n == ancestor->left`, keeping the walked-to node when the walk falls off
     * the front. Was previously duplicated as `RetreatPausedCategoryIterator`
     * (`AudioEngine.cpp`, deleted by this migration) -- like `rb_increment`
     * above, that logic was correct, just a hand-rolled reimplementation of
     * this member.
     */
    /**
     * Matches this member exactly: nil case returns `n->right` (rightmost), `rb_max (n->left)` when the left child is
     * real, else walk up while `n == ancestor->left`.
     */
    rb_node<V>* rb_decrement(
      rb_node<V>* n
    ) noexcept
    {
      if (rb_is_nil(n)) {
        return n->right; // --end() -> rightmost
      }

      if (!rb_is_nil(n->left)) {
        return rb_max(n->left);
      }

      rb_node<V>* ancestor = n->parent;
      while (!rb_is_nil(ancestor) && n == ancestor->left) {
        n = ancestor;
        ancestor = ancestor->parent;
      }
      // MSVC8 keeps the walked-to node when the walk fell off the front.
      return rb_is_nil(n) ? n : ancestor;
    }

    /**
     * Empty-base carrier for the key comparator.
     *
     * MSVC8 stores the predicate in an empty base of `_Tree_nod`, so a
     * stateless comparator adds nothing to the container's size.
     */
    template <class Compare, bool = std::is_empty_v<Compare> && !std::is_final_v<Compare>>
    class rb_compare_carrier;

    template <class Compare>
    // Public inheritance, deliberately: the empty-base optimisation that keeps
    // the tree at 12 bytes works either way, but a private base makes the
    // derived-to-base conversion in comp() inaccessible whenever Compare is a
    // private nested type of the owning class (e.g.
    // CD3DTextureBatcher::TextureAtlasEntryLess).
    class rb_compare_carrier<Compare, true> : public Compare
    {
    public:
      rb_compare_carrier() = default;
      explicit rb_compare_carrier(
        const Compare& c
      )
        : Compare(c)
      {}

      [[nodiscard]] const Compare& comp() const noexcept
      {
        return *this;
      }
      [[nodiscard]] Compare& comp() noexcept
      {
        return *this;
      }
    };

    template <class Compare>
    class rb_compare_carrier<Compare, false>
    {
    public:
      rb_compare_carrier() = default;
      explicit rb_compare_carrier(
        const Compare& c
      )
        : comp_(c)
      {}

      [[nodiscard]] const Compare& comp() const noexcept
      {
        return comp_;
      }
      [[nodiscard]] Compare& comp() noexcept
      {
        return comp_;
      }

    private:
      Compare comp_{};
    };

    /** Empty-base carrier for the tree node allocator. */
    template <class Alloc, bool = std::is_empty_v<Alloc> && !std::is_final_v<Alloc>>
    class rb_alloc_carrier;

    template <class Alloc>
    class rb_alloc_carrier<Alloc, true> : public Alloc
    {
    public:
      rb_alloc_carrier() = default;
      explicit rb_alloc_carrier(
        const Alloc& a
      )
        : Alloc(a)
      {}

      [[nodiscard]] const Alloc& alloc() const noexcept
      {
        return *this;
      }
      [[nodiscard]] Alloc& alloc() noexcept
      {
        return *this;
      }

      void swap_alloc(
        rb_alloc_carrier& other
      ) noexcept
      {
        std::swap(static_cast<Alloc&>(*this), static_cast<Alloc&>(other));
      }
    };

    template <class Alloc>
    class rb_alloc_carrier<Alloc, false>
    {
    public:
      rb_alloc_carrier() = default;
      explicit rb_alloc_carrier(
        const Alloc& a
      )
        : alloc_(a)
      {}

      [[nodiscard]] const Alloc& alloc() const noexcept
      {
        return alloc_;
      }
      [[nodiscard]] Alloc& alloc() noexcept
      {
        return alloc_;
      }

      void swap_alloc(
        rb_alloc_carrier& other
      ) noexcept
      {
        std::swap(alloc_, other.alloc_);
      }

    private:
      Alloc alloc_{};
    };

    /**
     * Bidirectional iterator over an MSVC8 tree.
     *
     * A minority of instantiations (see
     * `operator++`/`operator--`/`operator!=`/the constructor below) compile as
     * the real Dinkumware `_SECURE_SCL=1` *checked* iterator instead: two words
     * wide, `{_Mycont, _Ptr}`, with a validated-but-inert container
     * back-pointer used only to fail fast on iterator misuse.
     * The checked shape's validation never alters the computed result on any
     * valid input -- proven per-member below, not assumed -- so this one-word
     * member models both shapes' success-path behavior exactly; only the
     * fail-fast-on-misuse crash is left unmodeled, matching this project's
     * fidelity contract (observable behavior on well-formed usage, not
     * crash-on-misuse).
     */
    template <class Traits, bool IsConst>
    class rb_iterator
    {
    public:
      using iterator_category = std::bidirectional_iterator_tag;
      using value_type = typename Traits::value_type;
      using difference_type = std::ptrdiff_t;
      using node_type = rb_node<value_type>;
      using reference = std::conditional_t<IsConst, const value_type&, value_type&>;
      using pointer = std::conditional_t<IsConst, const value_type*, value_type*>;

      rb_iterator() noexcept = default;
      explicit rb_iterator(
        node_type* const n
      ) noexcept
        : node_(n)
      {}

      /** Implicit non-const to const conversion, as in the standard containers. */
      template <bool OtherConst>
        requires(IsConst && !OtherConst)
      rb_iterator(
        const rb_iterator<Traits, OtherConst>& other
      ) noexcept
        : node_(other.node())
      {}

      [[nodiscard]] reference operator*() const noexcept
      {
        assert(node_ != nullptr && !rb_is_nil(node_) && "fa tree iterator: dereferencing end()");
        return node_->value;
      }
      [[nodiscard]] pointer operator->() const noexcept
      {
        return std::addressof(**this);
      }

      /**
       * Owning field not pinned to a named
       * `StateCache<d3d9::RenderState, unsigned int>` instance.
       * pair, one `StateCache` specialisation over:
       * `scfa::gal:: StateCache<_D3DSAMPLERSTATETYPE, unsigned int>::tree_`'s
       * `operator++()`. Same zero-caller status.
       * pair for the third specialisation:
       * `scfa::gal::StateCache< _D3DTEXTURESTAGESTATETYPE, unsigned int>::tree_`'s
       * `operator++()`.
       */
      /**
       * All four are real two-word checked iterators (`{_Mycont, _Ptr}`): `this[0]` is the owning-container pointer,
       * `this[1]` is the node.
       */
      rb_iterator& operator++() noexcept
      {
        node_ = rb_increment(node_);
        return *this;
      }
      /**
       * Owning field not pinned to a named `StateCache<_D3DSAMPLERSTATETYPE, unsigned int>` instance. shape one
       * `StateCache` specialisation over: `scfa::gal:: StateCache<_D3DTEXTURESTAGESTATETYPE, unsigned int>::tree_`'s.
       */
      rb_iterator operator++(
        int
      ) noexcept
      {
        const rb_iterator copy = *this;
        ++*this;
        return copy;
      }

      /**
       * `this[1]` (the node) is then checked for nil *first*: if nil, this is the `--end()` case and the result is
       * `node->right` (matching this member's `rb_is_nil(n) ? n->right : ...` special case).
       */
      rb_iterator& operator--() noexcept
      {
        node_ = rb_decrement(node_);
        return *this;
      }
      rb_iterator operator--(
        int
      ) noexcept
      {
        const rb_iterator copy = *this;
        --*this;
        return copy;
      }

      [[nodiscard]] node_type* node() const noexcept
      {
        return node_;
      }

      template <bool OtherConst>
      [[nodiscard]] bool operator==(
        const rb_iterator<Traits, OtherConst>& other
      ) const noexcept
      {
        return node_ == other.node();
      }
      template <bool OtherConst>
      [[nodiscard]] bool operator!=(
        const rb_iterator<Traits, OtherConst>& other
      ) const noexcept
      {
        return node_ != other.node();
      }

    private:
      node_type* node_ = nullptr;
    };

    /** `fa::set` traits: the key is the stored value. */
    template <class Key, class Less = std::less<Key>, class Alloc = default_rb_allocator<Key>>
    struct rb_set_traits
    {
      using key_type = Key;
      using value_type = Key;
      using key_compare = Less;
      using allocator_type = Alloc;

      [[nodiscard]] static const key_type& key_of(
        const value_type& v
      ) noexcept
      {
        return v;
      }
    };

    /** `fa::map` traits: the key is `value_type::first`. */
    template <
      class Key,
      class T,
      class Less = std::less<Key>,
      class Alloc = default_rb_allocator<std::pair<const Key, T>>>
    struct rb_map_traits
    {
      using key_type = Key;
      using mapped_type = T;
      using value_type = std::pair<const Key, T>;
      using key_compare = Less;
      using allocator_type = Alloc;

      [[nodiscard]] static const key_type& key_of(
        const value_type& v
      ) noexcept
      {
        return v.first;
      }
    };

    /**
     * Owning red-black tree - the single implementation shared by
     * `fa::set` and `fa::map`.
     *
     * Layout: `{_Node*, size_type}`, with
     * the comparator and the (empty) `std::allocator` empty-base-optimised away.
     * 64-bit trees also carry a 32-byte `local_slab_allocator` (SlabAllocator.h) as a base.
     */
    template <class Traits, class Allocator = typename Traits::allocator_type>
    class FA_RB_TREE_EMPTY_BASES rb_tree :
      private rb_compare_carrier<typename Traits::key_compare>,
      private rb_alloc_carrier<
        typename std::allocator_traits<Allocator>::template rebind_alloc<rb_node<typename Traits::value_type>>>
    {
      using carrier = rb_compare_carrier<typename Traits::key_compare>;

    public:
      using key_type = typename Traits::key_type;
      using value_type = typename Traits::value_type;
      using key_compare = typename Traits::key_compare;
      using allocator_type = Allocator;
      using size_type = std::uint32_t;
      using difference_type = std::ptrdiff_t;
      using node_type = rb_node<value_type>;
      using node_allocator_type = typename std::allocator_traits<allocator_type>::template rebind_alloc<node_type>;
      using alloc_carrier = rb_alloc_carrier<node_allocator_type>;
      using iterator = rb_iterator<Traits, false>;
      using const_iterator = rb_iterator<Traits, true>;

      // ---- lifetime ----------------------------------------------------

      /**
       * Buys the header sentinel, marks it nil, self-links its three pointers and zeroes the size. same
       * allocate/self-link split.
       */
      rb_tree()
        : head_(buy_head())
        , size_(0)
      {}

      explicit rb_tree(
        const key_compare& comp
      )
        : carrier(comp)
        , head_(buy_head())
        , size_(0)
      {}

      explicit rb_tree(
        const allocator_type& a
      )
        : alloc_carrier(node_allocator_type(a))
        , head_(buy_head())
        , size_(0)
      {}

      rb_tree(
        const key_compare& comp,
        const allocator_type& a
      )
        : carrier(comp)
        , alloc_carrier(node_allocator_type(a))
        , head_(buy_head())
        , size_(0)
      {}

      /**
       * MSVC8 `_Tree::_Tree(const _Myt&)`: stands a fresh head sentinel up and
       * then runs `_Copy` over `other`. Observed for `fa::set<fa::string>`.
       *
       * `_Copy` clones the source's tree shape node for node; inserting the
       * source in ascending order lands the same ordered contents through
       * the rebalancing path already used by every other insert, so no
       * second tree-building mechanic is introduced here.
       */
      /**
       * constructor for the same `fa::set<std::uint32_t>` instantiation cited throughout this file -- `mapped_type` of
       * `fa::map<std::uint32_t, fa::set<std::uint32_t>>` (`Map.h`'s `operator[]`).
       */
      rb_tree(
        const rb_tree& other
      )
        : carrier(static_cast<const carrier&>(other))
        , alloc_carrier(
            std::allocator_traits<node_allocator_type>::select_on_container_copy_construction(other.alloc())
          )
        , head_(buy_head())
        , size_(0)
      {
        try {
          copy_from(other);
        } catch (...) {
          erase_range(leftmost(), header());
          free_raw(head_);
          head_ = nullptr;
          size_ = 0;
          throw;
        }
      }

      rb_tree(
        const rb_tree& other,
        const allocator_type& a
      )
        : carrier(static_cast<const carrier&>(other))
        , alloc_carrier(node_allocator_type(a))
        , head_(buy_head())
        , size_(0)
      {
        try {
          copy_from(other);
        } catch (...) {
          erase_range(leftmost(), header());
          free_raw(head_);
          head_ = nullptr;
          size_ = 0;
          throw;
        }
      }

      rb_tree& operator=(
        const rb_tree& other
      )
      {
        if (this != &other) {
          clear();
          static_cast<carrier&>(*this) = static_cast<const carrier&>(other);
          if constexpr (std::allocator_traits<node_allocator_type>::propagate_on_container_copy_assignment::value) {
            if (this->alloc() != other.alloc()) {
              free_raw(head_);
              static_cast<alloc_carrier&>(*this) = static_cast<const alloc_carrier&>(other);
              head_ = buy_head();
            }
          }
          copy_from(other);
        }
        return *this;
      }

      rb_tree(
        rb_tree&& other
      ) noexcept
        : carrier(static_cast<carrier&&>(other))
        , alloc_carrier(static_cast<alloc_carrier&&>(other))
        , head_(nullptr)
        , size_(0)
      {
        adopt_from(other);
      }

      rb_tree(
        rb_tree&& other,
        const allocator_type& a
      )
        : carrier(static_cast<carrier&&>(other))
        , alloc_carrier(node_allocator_type(a))
        , head_(nullptr)
        , size_(0)
      {
        if (this->alloc() == other.alloc()) {
          adopt_from(other);
        } else {
          head_ = buy_head();
          copy_from(other);
          other.clear();
        }
      }

      rb_tree& operator=(
        rb_tree&& other
      ) noexcept
      {
        if (this != &other) {
          clear();
          free_raw(head_);
          static_cast<carrier&>(*this) = static_cast<carrier&&>(other);
          if constexpr (std::allocator_traits<node_allocator_type>::propagate_on_container_move_assignment::value) {
            static_cast<alloc_carrier&>(*this) = static_cast<alloc_carrier&&>(other);
          }
          adopt_from(other);
        }
        return *this;
      }

      /**
       * Erases every element, releases the header sentinel and clears the
       * header/size lanes.
       *
       * `erase_range(leftmost(), header())` below *is* that call - the two
       * pushed operands are `head->left` (`begin()`) and `head` (`end()`),
       * so the range always takes the member's whole-tree fast path. Calling
       * `clear()` here instead would collapse to the same stores but would
       * stop the range member from being emitted at all.
       */
      /**
       * Two more SEH-unwind-path duplicates of this same shape, for the *other*
       * real instantiation of this exact node (`fa::set<std::uint32_t>`): the
       * `mapped_type` of
       * `fa::map< std::uint32_t, fa::set<std::uint32_t>>::operator[]` --
       * `CON_ANI_DumpSkeleton`'s per-parent-bone dedup map. That member's
       * `value_type(k, mapped_type())` construction materialises two stack
       * temporaries of this type in sequence -- the bare `mapped_type()`
       * prvalue. If anything downstream throws before both are consumed, each
       * is torn down through its own funclet. Neither has, or needs, a
       * source-level call site of its own -- compiler- generated EH scaffolding
       * with no corresponding source line, citation-only.
       *
       * Both were previously modeled as two of three bespoke
       * "destroy-and-reconstruct" free functions in
       * `moho/sim/SimRecoveryRuntime.cpp` (`ClearTreeStorageLaneC21Runtime`/
       * `ClearEmbeddedSecondaryTreeLaneRuntime`). The two free functions were
       * deleted; this citation (plus the matching one on the copy constructor
       * below, for the third) is their replacement.
       */
      /**
       * `DestroyEntityListRuntime` (`EntityDb.cpp`) previously mis-cited this
       * exact address as `mEntityList`'s node-walk teardown -- corrected there
       * to its real address in the same pass as this citation; this address
       * does not touch `mEntityList` at all.
       */
      /**
       * of `fa::set<fa::string>::~rb_tree()` for
       * `moho:: AudioEngineImpl::mPausedCategoryNames` (`AudioEngine.h`). All
       * three match this member exactly: `erase_range(leftmost(), header())`,
       * `free_raw(head_)`, null `head_`, zero `size_`.
       *
       * `~AudioEngineImpl`'s real instruction stream tears down
       * `mCategoryVolumes` (the sibling `AudioCategoryVolumeNode` tree, `mMap2`
       * in the pre-migration field name -- see this member's own citation for
       * that instantiation below) BEFORE this one -- true reverse-declaration
       * order (`mCategoryVolumes` is declared after `mPausedCategoryNames` in
       * `AudioEngineImpl`, so it destructs first). The
       * previously-`~AudioEngineImpl` body called `ResetMap1(mMap1)` (this
       * member) BEFORE `ResetCategoryMap(mMap2)` -- backwards from the real
       * call order. Now that both `mPausedCategoryNames` and `mCategoryVolumes`
       * are real typed members, this member's destructor runs implicitly at the
       * true end of `~AudioEngineImpl`, strictly after `mCategoryVolumes`'s own
       * implicit destructor. Was previously duplicated as `ResetMap1`/
       * `ResetPausedCategoryMapStorageAliasA`/
       * `ResetPausedCategoryMapStorageAliasB`/
       * `ResetPausedCategoryMapStorageCore` (`AudioEngine.cpp`, deleted by this
       * migration).
       */
      /**
       * Matches this member exactly: `erase_range(leftmost(), header())`, `operator delete(head_)`, null `head_`, zero
       * `size_`. EH-funclet-only reachability -- both SEH/C++ EH unwind funclets, not normal in-line callers.
       */
      ~rb_tree()
      {
        erase_range(leftmost(), header());
        free_raw(head_);
        head_ = nullptr;
        size_ = 0;
      }

      // ---- observers ---------------------------------------------------

      [[nodiscard]] const key_compare& key_comp() const noexcept
      {
        return this->comp();
      }

      /**
       * The `end()` lane -- the sentinel head itself.
       */
      /**
       * `UiKeyRepeatMap`/`fa::map<UiKeyMask, bool>`'s `end()` lane -- `gUiKeyRepeatMap`
       * (`moho/ui/UiRuntimeTypes.cpp:1395`).
       */
      [[nodiscard]] node_type* header() const noexcept
      {
        return head_;
      }
      [[nodiscard]] node_type* root() const noexcept
      {
        return head_->parent;
      }
      /**
       * The `head->left` begin lane, emitted once per blueprint table.
       *
       * All belong to the seven `std::map<std::string, TBlueprint*>` tables on `RRuleGameRulesImpl`.
       */
      /**
       * `UiKeyRepeatMap`/`fa::map<UiKeyMask, bool>`'s `head_->left` begin lane -- `gUiKeyRepeatMap`
       * (`moho/ui/UiRuntimeTypes.cpp: 1395`), out-parameter-store shape like the trail-segment pool's minimum above.
       */
      [[nodiscard]] node_type* leftmost() const noexcept
      {
        return head_->left;
      }
      [[nodiscard]] node_type* rightmost() const noexcept
      {
        return head_->right;
      }

      /**
       * `UiKeyRepeatMap`/`fa::map<UiKeyMask, bool>::size()` --
       * `gUiKeyRepeatMap` (`moho/ui/UiRuntimeTypes.cpp:1395`).
       */
      [[nodiscard]] size_type size() const noexcept
      {
        return size_;
      }
      [[nodiscard]] bool empty() const noexcept
      {
        return size_ == 0;
      }

      /**
       * MSVC8's `allocator<value_type>::max_size()`.
       */
      [[nodiscard]] static constexpr size_type max_size() noexcept
      {
        constexpr std::uint32_t count = 0xFFFFFFFFu / sizeof(value_type);
        return count != 0u ? count : 1u;
      }

      // ---- lookup ------------------------------------------------------

      /**
       * Returns the first node whose key does not order before `k`, or the
       * header when every stored key orders before it.
       */
      /**
       * The blueprint-id descent.
       */
      /**
       * `UiKeyRepeatMap`/`fa::map<UiKeyMask, bool>`'s lower-bound descent
       * (`gUiKeyRepeatMap`, `moho/ui/UiRuntimeTypes.cpp:1395`).
       */
      /**
       * `UiKeyActionMap`/`fa::map<UiKeyMask, fa::string>`'s lower-bound descent
       * (`gUiKeyActionMap`, `moho/ui/UiRuntimeTypes.cpp:1394`), a sibling
       * instantiation of the same map keyed on the same `UiKeyMask` but with a
       * 28-byte `fa::string` mapped value instead of `bool`. The node needs no
       * padding and matches `UiKeyActionMapBase`'s node layout.
       */
      /**
       * `fa::map<fa::string, float>::lower_bound_node` -- `Unit::ArmorMultipliers` in `moho/unit/core/Unit.h`. Plain
       * descent loop comparing the candidate's key lane against the sought key via `std::operator<<char>`.
       */
      [[nodiscard]] node_type* lower_bound_node(
        const key_type& k
      ) const
      {
        node_type* found = head_;
        for (node_type* n = root(); !rb_is_nil(n);) {
          if (this->comp()(Traits::key_of(n->value), k)) {
            n = n->right;
          } else {
            found = n;
            n = n->left;
          }
        }
        return found;
      }

      /** First node whose key orders after `k`, or the header. */
      /**
       * `fa::set<fa::string>::upper_bound_node` -- `moho:: AudioEngineImpl::mPausedCategoryNames` (`AudioEngine.h`).
       * Plain descent loop matching this member's shape exactly.
       */
      [[nodiscard]] node_type* upper_bound_node(
        const key_type& k
      ) const
      {
        node_type* found = head_;
        for (node_type* n = root(); !rb_is_nil(n);) {
          if (this->comp()(k, Traits::key_of(n->value))) {
            found = n;
            n = n->left;
          } else {
            n = n->right;
          }
        }
        return found;
      }

      /**
       * Caller is this instantiation's own `erase(const key_type&)`.
       */
      [[nodiscard]] std::pair<node_type*, node_type*> equal_range(
        const key_type& k
      ) const
      {
        return {lower_bound_node(k), upper_bound_node(k)};
      }

      /** `fa::set<fa::string>::count` -- `moho::AudioEngineImpl:: mPausedCategoryNames` (`AudioEngine.h`). */
      [[nodiscard]] size_type count(
        const key_type& k
      ) const
      {
        const std::pair<node_type*, node_type*> range = equal_range(k);
        size_type result = 0;
        for (node_type* n = range.first; n != range.second; n = rb_increment(n)) {
          ++result;
        }
        return result;
      }

      /** Node holding `k`, or the header when absent. */
      /**
       * The mesh, emitter and trail lookups respectively.
       */
      /**
       * `fa::map<moho::CmdId, moho::UserCommandIssueHelper*>`,
       * `CommandManager::mCommands` in `CommandManager.h`.
       */
      /**
       * `find` for the three `scfa::gal::StateCache<K, unsigned int>` maps
       * (`scfa/gal/StateCache.h`, 8-byte value_type), the first statement of
       * `StateCache::Update`.
       */
      /**
       * `UiKeyRepeatMap`/`fa::map<UiKeyMask, bool>::find` -- `gUiKeyRepeatMap`
       * (`moho/ui/UiRuntimeTypes.cpp:1395`). No confirmed engine caller in this
       * sweep; `incoming_xrefs` is empty and no `CUIKeyHandler` method
       * currently calls `find` directly on this map
       * (`AddUiKeyMapEntries`/`RemoveUiKeyMapEntries` use `operator[]`/`erase`
       * instead).
       */
      /**
       * `IWldTerrainRes::GetEnvLookup` now reaches this member directly as
       * `mEnvLookup.find(key)`.
       */
      /**
       * then-verify shape matching this member exactly (then reject back to `header` if the candidate is the header
       * itself or its key is greater than the search key).
       */
      [[nodiscard]] node_type* find_node(
        const key_type& k
      ) const
      {
        node_type* const found = lower_bound_node(k);
        if (rb_is_nil(found) || this->comp()(k, Traits::key_of(found->value))) {
          return head_;
        }
        return found;
      }

      // ---- modifiers ---------------------------------------------------

      /**
       * Descends to the insertion parent recording the last branch taken,
       * then confirms uniqueness by comparing against the in-order
       * predecessor of the descent result before linking a fresh node.
       * Returns the existing node with `false` when the key is present.
       */
      /**
       * All seven are byte-for-byte the same `insert_unique` shape (descend recording
       * the last branch, confirm uniqueness against the in-order predecessor when the
       * descent bottomed out on a left branch, link via `insert_at`) compiled once
       * per `RRuleGameRulesImpl::Get*Blueprint()` owner even though the map type
       * (`fa::map<fa::string,void*>`) is identical across all seven call sites.
       */
      /**
       * Called once per existing binding from `func_Add__blueprints` -- as
       * `RegisterBlueprintInCategoryMaps` in Sim.cpp, which walks
       * `rules->mMaps` and calls `mPendingBlueprintOrdinals.insert(ordinal)` on
       * each binding.
       *
       * The node's value is 4 bytes (just the ordinal -- see the
       * `buy_node` citation below), not the 8-byte
       * `pair<const uint32_t, RBlueprint*>` a `fa::map` would need,
       * which is what pins the instantiation to `fa::set<uint32_t>`
       * rather than `fa::map<uint32_t, RBlueprint*>`.
       */
      /**
       * `fa::map<moho::CmdId, moho::UserCommandIssueHelper*>`,
       * `CommandManager::mCommands` in `CommandManager.h`.
       */
      /**
       * `fa::rb_tree<moho::Resolution>::insert_unique` (the current source uses a
       * linear-scan dedup instead). The descent compares the 3-int
       * `(width, height, framesPerSecond)` key against the same fields of the
       * `Resolution` being inserted; the `where == leftmost()` fast path
       * tail-calls `insert_at` directly.
       */
      /**
       * `moho::CAiBrain::mBuildStructureMap`'s unique insert --
       * `fa::map<moho::math::Vector2i, SBuildReserveInfo>`. The descent loop
       * inlines the two-`int` `moho::math::Vector2i` field-by-field comparator
       * (x then y, matching `this->comp()` for this key type) directly into the
       * tree walk instead of calling out.
       */
      /**
       * `fa::map<fa::string, float>::insert_unique` -- `Unit::ArmorMultipliers`
       * in `moho/unit/core/Unit.h`. Full descent recording the last branch,
       * leftmost fast path via `rb_decrement`, final uniqueness compare, then
       * tail-calls `insert_at` either way -- matches this member field for
       * field.
       *
       * `moho::CArmyStats`-owned 4-byte-`uint32_t`-value tree's
       * `insert_unique`: full descent tracking the last branch taken, final
       * uniqueness compare, tail-calls `insert_at` on the accepted
       * leftmost-child branch -- matches this member field for field.
       *
       * `fa::map<fa::string, moho::TerrainEnvironmentLookupEntry> ::insert_unique`
       * -- `moho::CWldTerrainRes::mEnvLookup`.
       */
      /**
       * The descent performs exactly one comparison per level (`MeshKey`'s
       * field-lexicographic `blueprint` then `meshMaterial`-pointer-identity
       * ordering, read directly rather than through a named comparator) and
       * tracks only the last branch taken (`addLeft`), not a three-way compare at
       * every level. The `where == leftmost()` fast path tail-calls `insert_at`
       * directly with `addLeft=true`. Not yet routed through this template.
       */
      /**
       * `fa::set<fa::string>::insert_unique` -- `moho:: AudioEngineImpl::mPausedCategoryNames` (`AudioEngine.h`), a
       * set of paused-category names (`value_type == fa::string`, no separate mapped value). Full descent via
       * `fa::string`'s own less-than compare (`std::operator<<char>`) tracking `where`/ `addLeft`,
       * `where == leftmost()` fast path straight to `insert_at`, else `probe = rb_decrement(where)` then the final
       * uniqueness compare deciding between `insert_at` and `{probe, false}` -- matches this member field for
       * field. Previously modelled as a hand-rolled, hand-walked hunt through a duplicate
       * `AudioMap1CategoryNode`/`AudioMapStorage` struct pair (`InsertPausedCategoryName`, `AudioEngine.cpp`) that
       * used this member's own search shape (three-way `strcmp` descent) but then linked the new node directly via
       * `ConstructPausedCategoryNode` with **no rebalancing step at all** -- it never called
       * `insert_at`/`link_and_rebalance`, so every insert degraded into a plain unbalanced BST insert. This is the
       * bug `.memory/project_audiomap1_missing_rebalance_bug.md` diagnosed and this migration onto the real
       * template fixes; the missing- rebalance shape is the same class already found on `CDecalManager`'s
       * `mDecalGroupLookupByDecalIndex`/ `mDecalGroupLookupBySplatIndex` (see the `insert_unique` citations above)
       * and, at the time this paragraph was first written, was flagged as suspected on the sibling
       * `AudioEngineImpl::mMap2` tree (`AudioCategoryVolumeNode`) one level over in the same file -- see this
       * member's own citation for that instantiation below, but a previously-function that was never actually a
       * body of the address it claimed at all.
       *
       * Register- traced field for field: full descent tracking `where`/`addLeft` via the raw `uint16_t` less-than
       * compare, `where == leftmost()` fast path straight to `insert_at(true, where, v)` taking its `.first`, else
       * `probe = rb_decrement (where)` when `addLeft`, else `probe = where` unchanged, then the final uniqueness
       * compare (`probe->category < *key`) deciding between `insert_at(addLeft, where, v)` and returning
       * `{probe, false}` unmodified -- matches this member's `insert_at`/`{probe,false}` branch exactly, including
       * which operand the returned `.first`/`.second` pair reads from on each path.
       */
      /**
       * Equivalent-key insert: descend to the leaf the comparator picks and link there. Unlike `insert_unique` there is
       * no equivalence probe, so equal keys accumulate in insertion order.
       */
      node_type* insert_equal(
        const value_type& v
      )
      {
        node_type* where = head_;
        bool addLeft = true;
        for (node_type* n = root(); !rb_is_nil(n);) {
          where = n;
          addLeft = this->comp()(Traits::key_of(v), Traits::key_of(n->value));
          n = addLeft ? n->left : n->right;
        }

        return insert_at(addLeft, where, v);
      }

      std::pair<node_type*, bool> insert_unique(
        const value_type& v
      )
      {
        node_type* where = head_;
        bool addLeft = true;
        for (node_type* n = root(); !rb_is_nil(n);) {
          where = n;
          addLeft = this->comp()(Traits::key_of(v), Traits::key_of(n->value));
          n = addLeft ? n->left : n->right;
        }

        node_type* probe = where;
        if (addLeft) {
          if (where == leftmost()) {
            return {insert_at(true, where, v), true};
          }
          probe = rb_decrement(where);
        }

        if (this->comp()(Traits::key_of(probe->value), Traits::key_of(v))) {
          return {insert_at(addLeft, where, v), true};
        }
        return {probe, false};
      }

      /**
       * Hinted unique insert (MSVC8 `_Tree::insert(const_iterator, const value_type&)`).
       *
       * `map::operator[]` passes its `lower_bound` result as the hint, so the
       * common "fill the gap we just located" case links without a second
       * descent; a useless hint falls back to the plain unique insert.
       */
      /**
       * `fa::map<fa::string, fa::vector<fa::string>>:: insert(hint, value)` for
       * `USER_GetSpecialFiles`'s `outFilesByProfile` out-param
       * (`StartupHelpers.cpp`). Matches this member's branch structure:
       * empty-tree fast path straight to `insert_at`, `hint == leftmost()` /
       * `hint == end()` checks (this instantiation's `fa::string` `operator<`),
       * decrement/increment straddle checks (`rb_decrement`), each tailing into
       * `insert_at` with the decided `addLeft`, and a final fallback to
       * `insert_unique` taking its `.first`. Reached from
       * `SubscriptStringToStringVectorMap`'s `map[key]` (`operator[]`,
       * `StartupHelpers.cpp`, this instantiation's `Map.h` `operator[]` passing
       * its `lower_bound` result as the hint), so nothing in the tree
       * instantiated this template family; retyped to `fa::` throughout
       * (`StartupHelpers.h`/`.cpp`, `Sim.cpp`'s `cfunc_GetSpecialFilesL`) so
       * the compiler emits it again.
       */
      /**
       * `UiKeyRepeatMap`/`fa::map<UiKeyMask, bool>::insert_hint` --
       * `gUiKeyRepeatMap` (`moho/ui/UiRuntimeTypes.cpp:1395`). Matches this
       * member's full branch structure: empty-tree fast path straight to
       * `insert_at`, `hint == leftmost()` check, `hint == end()` check against
       * `rightmost()`, each falling through to `insert_at` with the decided
       * `addLeft`, and a final fallback to `insert_unique` taking its `.first`.
       */
      /**
       * `moho::CAiBrain::mBuildStructureMap`'s hinted insert --
       * `fa::map<moho::math::Vector2i, SBuildReserveInfo>`. Matches this
       * member's full branch structure against the `.c`: empty-tree fast path
       * (`!size_`) straight to `insert_at`; `at == leftmost()` check with a
       * `comp(v, at->value)` guard, tail-calling `insert_at(true, ...)`,
       * tail-calling `insert_at(false, rightmost(), ...)`; a
       * `comp(v, at->value)` straddle branch calling `rb_decrement` for
       * `before` and re-testing `comp(before->value, v)`; an increment straddle
       * branch calling `rb_increment` (sibling `rb_increment` instantiation for
       * this same map) for `after`; and a final fallback to `insert_unique`
       * taking its `.first` when no fast path applies. Previously `blocked`
       * ("owner_layout", additional evidence needed); this pass supplies the
       * full instantiation, calling-convention, and caller evidence.
       */
      /**
       * `fa::map<fa::string, float>::insert_hint` -- `Unit::ArmorMultipliers` in `moho/unit/core/Unit.h`. Matches this
       * member's branch structure: empty-tree fast path straight to `insert_at`; `hint == leftmost()` check.
       */
      node_type* insert_hint(
        const_iterator hint,
        const value_type& v
      )
      {
        if (size_ == 0) {
          return insert_at(true, head_, v);
        }

        node_type* const at = hint.node();
        if (at == leftmost()) {
          if (this->comp()(Traits::key_of(v), Traits::key_of(at->value))) {
            return insert_at(true, at, v);
          }
        } else if (rb_is_nil(at)) {
          if (this->comp()(Traits::key_of(rightmost()->value), Traits::key_of(v))) {
            return insert_at(false, rightmost(), v);
          }
        } else if (this->comp()(Traits::key_of(v), Traits::key_of(at->value))) {
          node_type* const before = rb_decrement(at);
          if (this->comp()(Traits::key_of(before->value), Traits::key_of(v))) {
            return rb_is_nil(before->right) ? insert_at(false, before, v) : insert_at(true, at, v);
          }
        } else if (this->comp()(Traits::key_of(at->value), Traits::key_of(v))) {
          node_type* const after = rb_increment(at);
          if (rb_is_nil(after) || this->comp()(Traits::key_of(v), Traits::key_of(after->value))) {
            return rb_is_nil(at->right) ? insert_at(false, at, v) : insert_at(true, after, v);
          }
        }

        return insert_unique(v).first;
      }

      /**
       * VC8's hinted insert for the multi containers -- the `if (this->_Multi)` branch of
       * `_Tree::insert(iterator _Where, const value_type& _Val)`.
       */
      node_type* insert_hint_equal(
        const_iterator hint,
        const value_type& v
      )
      {
        if (size_ == 0) {
          return insert_at(true, head_, v);
        }

        node_type* const at = hint.node();
        if (at == leftmost()) {
          if (!this->comp()(Traits::key_of(at->value), Traits::key_of(v))) {
            return insert_at(true, at, v);
          }
        } else if (rb_is_nil(at)) {
          if (!this->comp()(Traits::key_of(v), Traits::key_of(rightmost()->value))) {
            return insert_at(false, rightmost(), v);
          }
        } else {
          if (!this->comp()(Traits::key_of(at->value), Traits::key_of(v))) {
            node_type* const before = rb_decrement(at);
            if (!this->comp()(Traits::key_of(v), Traits::key_of(before->value))) {
              return rb_is_nil(before->right) ? insert_at(false, before, v) : insert_at(true, at, v);
            }
          }

          if (!this->comp()(Traits::key_of(v), Traits::key_of(at->value))) {
            node_type* const after = rb_increment(at);
            if (rb_is_nil(after) || !this->comp()(Traits::key_of(after->value), Traits::key_of(v))) {
              return rb_is_nil(at->right) ? insert_at(false, at, v) : insert_at(true, after, v);
            }
          }
        }

        return insert_equal(v);
      }

      /**
       * Unique emplace. The value is materialised once into a fresh node before the descent (its key is only reachable
       * through the constructed value) and the node is released again when the key turns out to be present.
       */
      template <class... Args>
      std::pair<node_type*, bool> emplace_unique(
        Args&&... args
      )
      {
        node_type* const fresh = buy_node(std::forward<Args>(args)...);
        const key_type& k = Traits::key_of(fresh->value);

        node_type* where = head_;
        bool addLeft = true;
        for (node_type* n = root(); !rb_is_nil(n);) {
          where = n;
          addLeft = this->comp()(k, Traits::key_of(n->value));
          n = addLeft ? n->left : n->right;
        }

        const bool linkAtFront = addLeft && where == leftmost();
        if (!linkAtFront) {
          node_type* const probe = addLeft ? rb_decrement(where) : where;
          if (!this->comp()(Traits::key_of(probe->value), k)) {
            free_node(fresh);
            return {probe, false};
          }
        }

        if (max_size() - 1u <= size_) {
          free_node(fresh);
          throw_too_long();
        }
        link_and_rebalance(addLeft, where, fresh);
        return {fresh, true};
      }

      /**
       * Unlinks and destroys `erased`, returning its in-order successor.
       *
       * This is MSVC8's `_Tree::erase(const_iterator)` transplant plus
       * recolour pass: the successor is lifted into the erased node's slot
       * when both subtrees exist, then the black-height deficit is repaired
       * from the stitched-up child upwards.
       *
       * They close with `if (0 < _Mysize) --_Mysize;`, i.e. the shipped
       * decrement is guarded rather than unconditional.
       */
      /**
       * callers, inside this tree's `erase_range` -- its per-node walk path
       * erases one node and advances via this member, inside
       * `moho::CArmyStats::Delete` (`CArmyStats vtable slot 0`) -- its
       * `for (auto it = mNameIndex.begin(); ...) it = mNameIndex.erase(it);`
       * walk calls this member directly through `fa::map::erase(iterator)`.
       * Both were wrong, the constructor, not a helper `Delete` calls -- it
       * inlines `mNameIndex`'s whole-tree `erase_range` directly, which is a
       * different member of this same class entirely.
       */
      /**
       * `fa::map<moho::CmdId, moho::CUnitCommand*>`,
       * `moho::CCommandDB::commands` in `CCommandDb.h`.
       * Matches this member exactly: `_Isnil` guard throwing
       * `out_of_range("invalid map/set<T> iterator")`, captures the successor
       * via the map's `Iterator::inc` (`rb_increment`) before unlinking.
       */
      /**
       * `IdPool::IdPool()` confirms the same asymmetry from the construction
       * side: it never touches `mData`, only `mUnused.mStart`/`mEnd` (see
       * `IdPool.h`'s ctor citation) -- consistent with `mData` being raw. This
       * citation records the evidence rather than guessing the fix: retyping
       * `SimSubRes2:: mData` to raw storage (with `AsBitSet`-style typed
       * access, as `IdPool.cpp` already does for individual slots) would let a
       * bare `n->value.~value_type()` reproduce this exactly, but that change
       * ripples into `Sim.cpp` (`pool.mSubRes2.mData[retireIndex]` as a named
       * `SimSubRes3&`), `CCommandDb.cpp` and `IdPoolTypeInfo.cpp`
       * (`.mSubRes2.Reset()` call sites) and deserves its own verified pass
       * rather than a rushed edit here. The divergence is behaviourally inert
       * either way (a redundant, always-safe 100x SBO check nothing currently
       * exercises).
       */
      /**
       * The erase path: the `_Isnil` check with its `out_of_range("invalid map/set<T> iterator")`
       * throw, the CLRS transplant with a successor search for the two-children case, the
       * `RB-DELETE-FIXUP` rebalance through this instantiation's rotates, then the value's own
       * destructor, `operator delete` on the node and the size decrement. The value teardown of each
       * instantiation (a `shared_ptr<MeshInstance>`, a `fa::vector<MeshInstance*>`, a raw pointer)
       * comes from its value type, so `free_node` models all of them.
       */
      /**
       * -- `fa::set<fa::string>::erase_node` -- `moho:: AudioEngineImpl::mPausedCategoryNames` (`AudioEngine.h`),
       * Register-traced instruction-by-instruction against this member's C++ body and matches exactly.
       */
      node_type* erase_node(
        node_type* const erased
      )
      {
        assert(erased != nullptr && "fa tree: erasing a null node");
        if (rb_is_nil(erased)) {
          throw std::out_of_range("bad iterator for map/set<T>");
        }

        node_type* const next = rb_increment(erased);

        node_type* lifted = erased;
        node_type* fix = nullptr;
        node_type* fixParent = nullptr;

        if (rb_is_nil(erased->left)) {
          fix = erased->right;
        } else if (rb_is_nil(erased->right)) {
          fix = erased->left;
        } else {
          lifted = next; // in-order successor of a two-child node
          fix = lifted->right;
        }

        if (lifted == erased) {
          // At most one subtree: relink it in place.
          fixParent = erased->parent;
          if (!rb_is_nil(fix)) {
            fix->parent = fixParent;
          }

          if (root() == erased) {
            head_->parent = fix;
          } else if (fixParent->left == erased) {
            fixParent->left = fix;
          } else {
            fixParent->right = fix;
          }

          if (leftmost() == erased) {
            head_->left = rb_is_nil(fix) ? fixParent : rb_min(fix);
          }
          if (rightmost() == erased) {
            head_->right = rb_is_nil(fix) ? fixParent : rb_max(fix);
          }
        } else {
          // Two subtrees: `lifted` (the successor) takes the erased slot.
          erased->left->parent = lifted;
          lifted->left = erased->left;

          if (lifted == erased->right) {
            fixParent = lifted;
          } else {
            fixParent = lifted->parent;
            if (!rb_is_nil(fix)) {
              fix->parent = fixParent;
            }
            fixParent->left = fix;
            lifted->right = erased->right;
            erased->right->parent = lifted;
          }

          if (root() == erased) {
            head_->parent = lifted;
          } else if (erased->parent->left == erased) {
            erased->parent->left = lifted;
          } else {
            erased->parent->right = lifted;
          }

          lifted->parent = erased->parent;
          std::swap(lifted->color, erased->color);
        }

        if (erased->color == kRbBlack) {
          erase_rebalance(fix, fixParent);
        }

        free_node(erased);
        if (size_ > 0) {
          --size_;
        }
        return next;
      }

      /**
       * Erases the half-open node range `[first, last)` and returns a cursor
       * on the first surviving node.
       *
       * MSVC8 splits this in two. When the range is the whole tree it runs
       * `clear()` inline and answers `begin()`: the recursive `_Erase` call followed by
       * `head->parent = head`, `_Mysize = 0`, `head->left = head`,
       * `head->right = head` and a load of `head->left` into the return slot.
       *
       * Otherwise it walks one node at a time as `erase(_First++)`: the
       * post-increment's `_Inc` is inlined ahead of the call, the *old* cursor
       * is passed to `erase(const_iterator)` and that call's returned iterator
       * is discarded.
       */
      /**
       * sampler-state cache's own `erase_range`, following up on the "flagged
       * for whoever next touches `StateCache`" note directly above: a distinct
       * address, because this era's `link.exe` folds identical COMDATs by raw
       * byte comparison, and a body containing a `call` to another
       * per-instantiation address bakes that instantiation's own relative
       * displacement into its bytes -- byte-identical algorithm shapes across
       * sibling node families still occupy separate addresses.
       *
       * - -- `scfa::gal::StateCache<_D3DSAMPLERSTATETYPE, unsigned int>`'s
       *   non-deleting destructor lane
       *   (`RuntimeDestroySamplerStateCacheTreeOnlyLaneA`, `StateCache.cpp`)
       * - -- the same class's real destructor
       *   (`~StateCache<_D3DSAMPLERSTATETYPE, unsigned int>`,
       *   `StateCache.cpp`). Both inline this member's whole
       *   `erase_range(begin(), end())` call directly rather than going
       *   through a separate `~rb_tree()` symbol, not `fa::EmbeddedTree<>` --
       *   `StateCache_D3DSAMPLERSTATETYPE.hpp` is retyped to `fa::map`
       *   alongside this citation, and both dtors above drop their
       *   `tree_.clear()` call in favour of `tree_`'s own implicit member
       *   destruction, which reproduces this exact `erase_range` +
       *   `free_raw(head_)` sequence
       * - , 8-byte- value node shape.
       */
      /**
       * - -- `~StateCache< _D3DTEXTURESTAGESTATETYPE, unsigned int>`
       *   (`StateCache. cpp`), the same inlined-`erase_range`-plus-explicit-
       *   `delete`-the-header shape as the Sampler and RenderState
       *   destructors, and retyped to `fa::map` in the same pass
       */
      /**
       * `fa::set<fa::string>::erase_range` --
       * `moho:: AudioEngineImpl::mPausedCategoryNames` (`AudioEngine.h`).
       * Matches this member exactly: whole-tree fast path
       * (`first==leftmost() && last==header()`) calls `destroy_subtree(root())`
       * then resets the head's self-links and zeroes `size_`; otherwise walks
       * `erase(_First++)` -- advance `first` first (an inlined copy of
       * `rb_increment`'s logic), then erase the *old* cursor via `erase_node`,
       * discarding its returned iterator. Was previously duplicated as
       * `ErasePausedCategoryRangeAndStoreNext`/
       * `ResetPausedCategoryMapStorageCore` (`AudioEngine.cpp`, deleted by this
       * migration).
       */
      /** `moho::AudioEngineImpl:: mCategoryVolumes` (`AudioEngine.h`). */
      node_type* erase_range(
        node_type* const first,
        node_type* const last
      )
      {
        if (first == leftmost() && last == header()) {
          clear();
          return leftmost();
        }

        iterator cursor(first);
        const iterator stop(last);
        while (cursor != stop) {
          // `erase(_First++)`: advance first, then erase the old cursor.
          (void)erase_node((cursor++).node());
        }
        return cursor.node();
      }

      /**
       * `equal_range(k)` locates `[first,last)` -- exactly the classic
       * Dinkumware `_Tree::erase(const key_type&)` shape (necessary because
       * `_Tree` is shared by `set`/`map`/`multiset`/ `multimap` and can't
       * assume at most one match). The count loop below uses `rb_increment`
       * (already canonical here) rather than a separately named helper.
       *
       * Matches this member exactly: `equal_range(k)`, a counting loop
       * advancing via `rb_increment`, then
       * `erase_range(range.first, range.second)` and returns the count.
       */
      /**
       * `fa::set<fa::string>::erase(const key_type&)` -- `moho:: AudioEngineImpl::mPausedCategoryNames`
       * (`AudioEngine.h`).
       */
      size_type erase(
        const key_type& k
      )
      {
        const std::pair<node_type*, node_type*> range = equal_range(k);
        size_type count = 0;
        for (node_type* n = range.first; n != range.second; n = rb_increment(n)) {
          ++count;
        }
        (void)erase_range(range.first, range.second);
        return count;
      }

      /**
       * Destroys every element and restores the empty header links.
       *
       * It returns nothing.
       */
      /**
       * `fa::map<std::uint32_t, moho::IdPool>::clear` --
       * `EntityDB::mIdPoolTree` in `EntityDb.h`. Destroys the subtree from the
       * root then rewires the sentinel head back to self-linked empty form with
       * zero size -- exactly this member's shape.
       */
      /**
       * `scfa::gal::StateCache<_D3DSAMPLERSTATETYPE, unsigned int>`'s tree shape
       * (8-byte value_type). Not reached from any of
       * `StateCache<SamplerState>`'s own methods -- those all go through
       * `erase_range` (above)
       * shape for
       * `scfa::gal::StateCache<_D3DTEXTURESTAGESTATETYPE, unsigned int>`'s tree
       * family.
       */
      /**
       * category-lookup map's constructor calls this member's exact body on the tree it just default-constructed a few
       * instructions earlier: `destroy_subtree(root())` (a no-op on the fresh, still-empty tree) then the same.
       */
      void clear() noexcept
      {
        destroy_subtree(root());
        head_->parent = head_;
        head_->left = head_;
        head_->right = head_;
        size_ = 0;
      }

      void swap(
        rb_tree& other
      ) noexcept
      {
        if (this == &other) {
          return;
        }
        std::swap(static_cast<carrier&>(*this), static_cast<carrier&>(other));
        if constexpr (std::allocator_traits<node_allocator_type>::propagate_on_container_swap::value) {
          this->swap_alloc(other);
        } else if (this->alloc() != other.alloc()) {
          this->swap_alloc(other);
        }
        std::swap(head_, other.head_);
        std::swap(size_, other.size_);
      }

    private:
      // ---- node storage ------------------------------------------------

      [[noreturn]] static void throw_too_long()
      {
        throw std::length_error("map/set<T> overlong");
      }

      /**
       * Allocates storage for `n` nodes, rejecting counts that would
       * overflow the byte size.
       *
       * This is a *sizing* helper.
       */
      /**
       * This instantiation's `alloc_raw` half is a value-initializing variant
       * the compiler fused with the neutral-node init: allocate the node,
       * zero the three link dwords, `color=1` (black), `isNil=0` -- one step
       * further than this member's own plain `operator new`, but the extra
       * stores are exactly what `buy_head()` needs next. Its caller, performs
       * the self-link-to-head and `isNil=1` fixup that finishes the head
       * sentinel (8-byte value_type).
       *
       * Same value-initializing `alloc_raw` shape: allocate, zero the three
       * link dwords (16-byte value_type). Reached from
       * `moho:: ANI_DumpSkeleton` (partial, CAniSkel.cpp), which builds a dedup
       * tree over skeleton bone data while walking the animation hierarchy.
       *
       * Same shape again: allocate, zero the three link dwords (4-byte
       * value_type, e.g. a dedup
       * `set<float>`/`set<uint32_t>`). Reached from
       * `moho:: CDecalManager::RebuildLodHistogram` (CWldSplat.cpp/.h), which
       * dedups the 10-entry decal-area decile histogram.
       *
       * instantiation of this member, 8-byte value_type --
       * allocate, zero the three link dwords, `color=1`/ `isNil=0`,
       * exactly this member's shape.
       *
       * Called by this instantiation's inlined `buy_head()` half at the copy
       * constructor and by the from-range constructor (which performs the
       * self-link/ `isNil=1` fixup itself, the same split-instantiation pattern
       * already documented above).
       *
       * A thin one-line forwarder. Reached from this instantiation's
       * `buy_head()` (below) via the C++20 source's
       * `new (&view.mEnvLookup) TerrainEnvironmentLookupMap();`
       * placement-construction in the terrain-resource constructor
       * (`ConstructTerrainResFields`, `CWldMap.cpp`), which this template's
       * shared `buy_head()` now performs uniformly instead.
       *
       * `Mesh.cpp`'s `CreateMeshCacheNode` does not yet call through either
       * shared symbol -- like this member, it uses a plain
       * `::operator new(sizeof(node))` for its single-node buy, the same
       * behaviorally-equivalent-for-count==1 simplification this member itself
       * makes.
       */
      /**
       * `fa::set<fa::string>`'s checked single-node raw allocator -- `moho::AudioEngineImpl::mPausedCategoryNames`
       * (`AudioEngine.h`).
       */
      [[nodiscard]] node_type* alloc_raw()
      {
        return std::allocator_traits<node_allocator_type>::allocate(this->alloc(), 1);
      }

      /**
       * `fa::map<std::uint32_t, moho::IdPool>`'s bare node-storage
       * release -- `EntityDB::mIdPoolTree` in `EntityDb.h`. Plain
       * `operator delete(n)`, matching this member exactly.
       */
      /**
       * The extra discarded operand matches an allocator-style `deallocate(pointer, size_type)` call left un-inlined at
       * these two call sites rather than a direct `free_raw(node_type*)` call; the observable effect.
       */
      void free_raw(
        node_type* const n
      ) noexcept
      {
        std::allocator_traits<node_allocator_type>::deallocate(this->alloc(), n, 1);
      }

      /**
       * Allocates the header sentinel. MSVC8 buys a full node for the header and leaves `_Myval` unconstructed - the
       * colour/nil bytes live behind the value, so a short allocation would place them out of bounds.
       */
      [[nodiscard]] node_type* buy_head()
      {
        node_type* const h = alloc_raw();
        h->left = h;
        h->parent = h;
        h->right = h;
        h->color = kRbBlack;
        h->isNil = 1;
        return h;
      }

      /**
       * Allocates one node, links both children to the header, marks it red and non-nil, then copy/emplace-constructs
       * the value payload, releasing the storage again if that construction throws.
       */
      template <class... Args>
      /**
       * The per-table head-sentinel allocators: one `operator new` of the 0x30
       * node, then self-linked and flagged as the sentinel.
       */
      /**
       * Each is reached from its own `insert_at` bridge
       */
      /**
       * `fa::map<moho::CmdId, moho::UserCommandIssueHelper*>`,
       * `CommandManager::mCommands` in `CommandManager.h`.
       */
      /**
       * `UiKeyRepeatMap`/`fa::map<UiKeyMask, bool>::buy_node` --
       * `gUiKeyRepeatMap` in `moho/ui/UiRuntimeTypes.cpp:1395`
       * (`moho::CUIKeyHandler`'s per-key "repeat enabled" registry).
       *
       * `fa::map<moho::CSndParams*, moho::HSndEntityLoop*>::buy_node` -- the
       * sound subsystem's shared-ambient-loop cache (not `sSndParamsCache`). It
       * takes the left/parent/right triple and the 8-byte
       * `pair<CSndParams*, HSndEntityLoop*>` value to copy into the fresh node.
       * `EnsureSharedAmbientLoopMapEntry` (`CSndParams.cpp`) does not call it:
       * the modern `unordered_map` find/emplace path with RAII via `unique_ptr`
       * does that job, the same elision the destructor group documents for this
       * tree's erase/clear family.
       *
       * `std::map<moho::EntId, moho::UserEntity*>::_Buynode`, 24-byte node,
       * 8-byte value. Sets Left/Parent/Right/value/Color(red)/Isnil(false)
       * exactly as this member does. Its owning field is not identified yet.
       *
       * An unrelated `<int32, pointer>`-keyed instantiation's `_Buynode`
       * allocates its node with a direct `operator new` and sets the links the
       * same way. Not `EntityDB::mIdPoolTree`.
       *
       * Matches this member exactly. Previously mis-tracked
       * `external_dependency` ("all-external-callees thunk... no engine
       * references"); this is a real engine- instantiated `fa::map` node buy
       * for `Unit`'s own armor data, not third-party/generic runtime
       * (DB-integrity fix).
       *
       * Matches this member exactly.
       *
       * Matches this member exactly. `Mesh.cpp`'s `CreateMeshCacheNode` is the
       * current source for this shape -- generalised over this member's own
       * split-vs-fused difference by taking `left`/`parent`/`right` and
       * `color`/`isSentinel` as explicit parameters. Not yet routed through
       * this template.
       */
      /**
       * `fa::set<fa::string>::buy_node` --
       * `moho:: AudioEngineImpl::mPausedCategoryNames` (`AudioEngine.h`). Was
       * previously duplicated as `ConstructPausedCategoryNode`
       * (`AudioEngine.cpp`, deleted by this migration).
       */
      /**
       * Allocates directly via `func_newS6N(1)` rather than through the two-layer `alloc_raw`-half wrapper `buy_head`
       * uses for this instantiation's sentinel.
       */
      [[nodiscard]] node_type* buy_node(
        Args&&... args
      )
      {
        node_type* const n = alloc_raw();
        n->left = head_;
        n->parent = head_;
        n->right = head_;
        n->color = kRbRed;
        n->isNil = 0;
        try {
          ::new (static_cast<void*>(std::addressof(n->value))) value_type(std::forward<Args>(args)...);
        } catch (...) {
          free_raw(n);
          throw;
        }
        return n;
      }

      /**
       * The two members are torn down in reverse declaration order, exactly matching a plain
       * `~MeshRendererMeshCacheEntry()`: - first.
       */
      void free_node(
        node_type* const n
      ) noexcept
      {
        n->value.~value_type();
        free_raw(n);
      }

      /**
       * Destroys every node of the subtree rooted at `rootNode`.
       *
       * MSVC8 recurses on `_Right` only and unrolls the `_Left` descent into
       * the enclosing loop, destroying the node visited on the *previous* turn.
       */
      /**
       * sibling in this address range:
       * `scfa::gal::StateCache< d3d9::RenderState, unsigned int>::tree_`'s
       * `destroy_subtree`.
       */
      /**
       * (`AudioEngine.h`). Matches this member's iterative-left-spine/recurse-right shape exactly: `for (n=rootNode;
       * !isNil(n); rootNode=n) { destroy_ subtree(n->right); n=n->left; free_node(rootNode); }`.
       */
      void destroy_subtree(
        node_type* rootNode
      ) noexcept
      {
        for (node_type* n = rootNode; !rb_is_nil(n); rootNode = n) {
          destroy_subtree(n->right);
          n = n->left;
          free_node(rootNode);
        }
      }

      /**
       * MSVC8 `_Tree::_Copy`.
       *
       * Walks `other` in ascending key order and re-inserts each value, so
       * the destination ends up with the same ordered contents. Assumes the
       * destination is empty, which both callers guarantee.
       */
      /**
       * The two are behaviorally close (same final elements) but not identical: `insert_unique` re-runs full
       * compare-and-rebalance per element instead of cloning the source's exact shape.
       */
      void copy_from(
        const rb_tree& other
      )
      {
        for (node_type* n = other.leftmost(); !rb_is_nil(n); n = rb_increment(n)) {
          (void)insert_unique(n->value);
        }
      }

      void adopt_from(
        rb_tree& other
      ) noexcept
      {
        head_ = other.head_;
        size_ = other.size_;
        other.head_ = other.buy_head();
        other.size_ = 0;
      }

      // ---- structure ---------------------------------------------------

      /**
       * Rotates `n`'s right child up into `n`'s slot, re-parenting the moved
       * subtree and patching the header's root link when `n` was the root.
       */
      /**
       * These belong to `std::map<std::string, CArmyStatItem*>` -- `CArmyStats::mNameIndex` -- which is what separates
       * them from the blueprint-stat node in the same file.
       */
      /**
       * Reached from `insert_at`'s fixup loop (matches this template's
       * `link_and_rebalance` shape exactly: same `map/set<T> too long` throw,
       * same buy-node-then-fixup structure) through a caller chain that was not
       * traced to a named owning class in this pass -- the class itself is
       * still unidentified, only the tree-algorithm shape is confirmed.
       */
      /**
       * CDecalBuffer's start-tick table is `std::map<unsigned, std::set<CDecalHandle*>>`, so each member is emitted
       * twice -- once for the outer node and once for the inner one.
       */
      /**
       * Reached from `insert_at`'s fixup loop for this instantiation.
       * Reached from `insert_at`'s fixup loop for this instantiation.
       *
       * `fa::rb_tree<moho::Resolution>` dedup tree's left rotate. Reached from
       * both `insert_at`'s fixup loop and `erase_node`'s fixup loop for this
       * same instantiation.
       *
       * for the same "unidentified `fa::map<K,V>`/`fa::set<T>` instantiation
       * with a 24-byte value_type" the `buy_node` catalog above documents --
       * standard `result=n->right; n->right=result->left; ...` shape. Reached from `insert_at`'s fixup loop via a
       * direct `call`.
       *
       * Three left rotates for the `RRuleGameRulesBlueprintMap`
       * (`fa::map<fa::string, void*>`) family already documented on `buy_node`
       * above, matching that family's node size:
       */
      /**
       * `UiKeyRepeatMap`/`fa::map<UiKeyMask, bool>`'s left rotate --
       * `gUiKeyRepeatMap` (`moho/ui/UiRuntimeTypes.cpp:1395`). Matches this
       * member exactly:
       * `pivot=n->right; n->right=pivot->left; ...; pivot->left=n; n->parent=pivot;`.
       */
      /** `fa::set<fa::string>::rotate_left` -- `moho:: AudioEngineImpl::mPausedCategoryNames` (`AudioEngine.h`). */
      void rotate_left(
        node_type* const n
      ) noexcept
      {
        node_type* const pivot = n->right;
        n->right = pivot->left;
        if (!rb_is_nil(pivot->left)) {
          pivot->left->parent = n;
        }
        pivot->parent = n->parent;

        if (n == root()) {
          head_->parent = pivot;
        } else if (n == n->parent->left) {
          n->parent->left = pivot;
        } else {
          n->parent->right = pivot;
        }

        pivot->left = n;
        n->parent = pivot;
      }

      /**
       * Mirror of `rotate_left`: lifts `n`'s left child into `n`'s slot.
       */
      /**
       * One of the "own distinct rotate/min/max helper addresses" this
       * instantiation's `erase_node` citation already names. Reached from
       * `insert_at`'s fixup loop for this same instantiation.
       * Reached from `insert_at`'s fixup loop for this instantiation.
       *
       * `std::map<const scfa::RType*, int>::tree_`'s right rotate
       * (`WriteArchive::mRefCounts`, `WriteArchive.h`) -- a sibling
       * instantiation, not the same map: node allocation is cited (24 bytes,
       * `WriteArchive.cpp`'s ctor comment) matching this offset exactly.
       * Reached from `_Insert`'s (`std::map_RType_int::_Insert`) rebalance
       * fixup loop, itself reached from `insert`/`insert_0`, reached from the
       * real, source-invoked `WriteArchive::WriteRefCounts`'s
       * `mRefCounts.insert(...)` call (`WriteArchive.cpp`). `RType*` is an
       * engine type, so this engine-instantiated `std::map` body stays in this
       * binary per CLAUDE.md's non-external-STL-for-engine-types rule.
       *
       * `fa::rb_tree<moho::Resolution>` dedup tree's right rotate. Reached from
       * both `insert_at`'s fixup loop and `erase_node`'s fixup loop for this
       * same instantiation.
       *
       * rotate, same "unidentified 24-byte value_type" instantiation
       * (`result=n->left; n->left=result->right; ...`).
       * Reached from the same `insert_at` fixup loop.
       */
      /**
       * `UiKeyRepeatMap`/`fa::map<UiKeyMask, bool>`'s right rotate --
       * `gUiKeyRepeatMap` (`moho/ui/UiRuntimeTypes.cpp:1395`).
       */
      /**
       * Called 3x in `erase_node`'s fixup loop: once on the sibling `w` (the "x
       * is left child" branch's case-3) and twice on `parent` (the mirrored "x
       * is right child, sibling red" case and its final rebalancing case) --
       * the exact three `RIGHT-ROTATE` call sites CLRS's `RB-DELETE-FIXUP`
       * makes, confirmed independently against this member's own unambiguous
       * body.
       */
      /** `fa::set<fa::string>::rotate_right` -- `moho:: AudioEngineImpl::mPausedCategoryNames` (`AudioEngine.h`). */
      void rotate_right(
        node_type* const n
      ) noexcept
      {
        node_type* const pivot = n->left;
        n->left = pivot->right;
        if (!rb_is_nil(pivot->right)) {
          pivot->right->parent = n;
        }
        pivot->parent = n->parent;

        if (n == root()) {
          head_->parent = pivot;
        } else if (n == n->parent->right) {
          n->parent->right = pivot;
        } else {
          n->parent->left = pivot;
        }

        pivot->right = n;
        n->parent = pivot;
      }

      /**
       * Rejects the insert when the tree already holds `max_size() - 1` elements, buys the node, links it under `where`
       * on the requested side while maintaining the header's leftmost/rightmost/root links.
       */
      template <class... Args>
      /**
       * `fa::map<moho::CmdId, moho::UserCommandIssueHelper*>`,
       * `CommandManager::mCommands` in `CommandManager.h`.
       */
      /**
       * `fa::rb_tree<moho::Resolution>`'s `insert_at` (dedup tree for
       * `SetupPrimaryAdapterSettings`/`SetupSecondaryAdapterSettings`'s
       * display-mode enumeration, `StartupHelpers.cpp:6841`/`6891` -- see the
       * corrected `buy_head` citation above). `_Mysize >= 0xFFFFFFE` overflow
       * guard (`0xFFFFFFFF/16 - 1`, matching `Resolution`'s `sizeof==0x10`),
       * links under the caller's `where`/`addLeft`.
       *
       * An orphaned, already-evidenced a deleted-overlay reimplementation of
       * this same tree already exists (a deleted overlay family,
       * `StartupHelpers.cpp:~1234-1330`, several `[[maybe_unused]]`); not done
       * in this pass.
       */
      /**
       * `fa::set<fa::string>::insert_at` -- `moho::AudioEngineImpl::mPausedCategoryNames` (`AudioEngine.h`).
       */
      node_type* insert_at(
        const bool addLeft,
        node_type* const where,
        Args&&... args
      )
      {
        if (max_size() - 1u <= size_) {
          throw_too_long();
        }
        node_type* const fresh = buy_node(std::forward<Args>(args)...);
        link_and_rebalance(addLeft, where, fresh);
        return fresh;
      }

      void link_and_rebalance(
        const bool addLeft,
        node_type* const where,
        node_type* const fresh
      ) noexcept
      {
        ++size_;

        if (where == head_) {
          head_->parent = fresh;
          head_->left = fresh;
          head_->right = fresh;
        } else if (addLeft) {
          where->left = fresh;
          if (where == leftmost()) {
            head_->left = fresh;
          }
        } else {
          where->right = fresh;
          if (where == rightmost()) {
            head_->right = fresh;
          }
        }
        fresh->parent = where;

        for (node_type* n = fresh; n->parent->color == kRbRed;) {
          node_type* const parent = n->parent;
          node_type* const grand = parent->parent;

          if (parent == grand->left) {
            node_type* const uncle = grand->right;
            if (uncle->color == kRbRed) {
              parent->color = kRbBlack;
              uncle->color = kRbBlack;
              grand->color = kRbRed;
              n = grand;
            } else {
              if (n == parent->right) {
                n = parent;
                rotate_left(n);
              }
              n->parent->color = kRbBlack;
              n->parent->parent->color = kRbRed;
              rotate_right(n->parent->parent);
            }
          } else {
            node_type* const uncle = grand->left;
            if (uncle->color == kRbRed) {
              parent->color = kRbBlack;
              uncle->color = kRbBlack;
              grand->color = kRbRed;
              n = grand;
            } else {
              if (n == parent->left) {
                n = parent;
                rotate_right(n);
              }
              n->parent->color = kRbBlack;
              n->parent->parent->color = kRbRed;
              rotate_left(n->parent->parent);
            }
          }
        }

        root()->color = kRbBlack;
      }

      /** MSVC8's post-erase black-height repair. */
      void erase_rebalance(
        node_type* fix,
        node_type* fixParent
      ) noexcept
      {
        for (; fix != root() && fix->color == kRbBlack; fixParent = fix->parent) {
          if (fix == fixParent->left) {
            node_type* sibling = fixParent->right;
            if (sibling->color == kRbRed) {
              sibling->color = kRbBlack;
              fixParent->color = kRbRed;
              rotate_left(fixParent);
              sibling = fixParent->right;
            }

            if (rb_is_nil(sibling)) {
              fix = fixParent;
            } else if (sibling->left->color == kRbBlack && sibling->right->color == kRbBlack) {
              sibling->color = kRbRed;
              fix = fixParent;
            } else {
              if (sibling->right->color == kRbBlack) {
                sibling->left->color = kRbBlack;
                sibling->color = kRbRed;
                rotate_right(sibling);
                sibling = fixParent->right;
              }
              sibling->color = fixParent->color;
              fixParent->color = kRbBlack;
              sibling->right->color = kRbBlack;
              rotate_left(fixParent);
              return; // black heights match again; root is still black
            }
          } else {
            node_type* sibling = fixParent->left;
            if (sibling->color == kRbRed) {
              sibling->color = kRbBlack;
              fixParent->color = kRbRed;
              rotate_right(fixParent);
              sibling = fixParent->left;
            }

            if (rb_is_nil(sibling)) {
              fix = fixParent;
            } else if (sibling->right->color == kRbBlack && sibling->left->color == kRbBlack) {
              sibling->color = kRbRed;
              fix = fixParent;
            } else {
              if (sibling->left->color == kRbBlack) {
                sibling->right->color = kRbBlack;
                sibling->color = kRbRed;
                rotate_left(sibling);
                sibling = fixParent->left;
              }
              sibling->color = fixParent->color;
              fixParent->color = kRbBlack;
              sibling->left->color = kRbBlack;
              rotate_right(fixParent);
              return;
            }
          }
        }

        fix->color = kRbBlack;
      }

      /**
       * This project's build targets `_SECURE_SCL=1` (VS2005 default, see this
       * file's opening comment and the `Dbg`/checked-iterator discussion on
       * `~rb_tree()` above), under which the real Dinkumware container proxy
       * also anchors a doubly-linked list of every live `_Iterator_base12`
       * pointing into the container (`_Myfirstiter`/`_Mynextiter`/ `_Mycont`),
       * walked to orphan (invalidate) those iterators when the container is
       * cleared, destroyed, or reallocated. This template deliberately does not
       * model that list (the tree has no proxy at all) for the same reason the
       * checked-erase- per-node debug branch documented on `~rb_tree()` above
       * is not modeled: nothing in this codebase holds a live iterator across a
       * clear/destroy in a way whose behavior would differ, so not modeling it
       * does not change observable behavior.
       *
       * The whole erase/clear family for this tree hangs off the run's
       * compiler-generated destructor group.
       */
      // ---- Members ----
      node_type* head_;
      size_type size_;
    };

  } // namespace detail
} // namespace fa

#pragma pack(pop)
