// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Part of LuaObject.cpp, included from LuaObjectVm.inl: the reference mark behind `lua_GcCheck`.

/**
 * Added in our engine implementation, debugging aid: `lua_GcCheck` (default off). At every sim
 * collection it records every object and its mark byte before the mark, then, after the mark and
 * the weak-table clears and before the sweep, computes which objects the shipped collector keeps
 * with a separate walk that changes nothing: the roots `markroot` marks, the edges `traversetable`,
 * `traverselclosure`, `traversecclosure`, `traverseproto` and `traversestack` follow, the userdata
 * `luaC_separateudata` sets aside and what they reach, and the strings the weak-table clears mark.
 * It compares that with what the sweep is about to keep (`KeptBySweep`) object by object, and the
 * set-aside userdata with `tmudata`. Mismatches are logged as `[GCCHECK]` warnings (at most 200 per
 * process); every 50th collection logs a `[GCCHECK-OK]` line with its counts. It reads the heap and
 * allocates only host memory, so `nblocks` and the collection schedule stay as without it.
 *
 * Every faster way to compute the marks (`lua_GcSideMarks`) is checked against this walk.
 */
extern "C++" {
namespace gc_reference
{
  [[nodiscard]] bool Enabled() noexcept
  {
    return moho::lua_GcCheck;
  }

  struct Snapshot
  {
    std::vector<GCObject*> objects;  // sorted by address
    std::vector<lu_byte> before;     // mark bytes before the mark
    long collection = 0;
    long reported = 0;
  };

  Snapshot sSnapshot; // the sim thread's
  long sCollections = 0;
  /// The state whose collection this thread is checking, or null. Per thread, as other threads collect meanwhile.
  constinit thread_local const global_State* tChecked = nullptr;

  [[nodiscard]] std::int64_t IndexOf(
    const Snapshot& snapshot,
    const GCObject* const object
  ) noexcept
  {
    const auto found = std::lower_bound(snapshot.objects.begin(), snapshot.objects.end(), object);
    if (found == snapshot.objects.end() || *found != object) {
      return -1;
    }
    return found - snapshot.objects.begin();
  }

  void Compute(lua_State* state);

  /// Before the mark of a sim collection.
  void Begin(
    lua_State* const state
  )
  {
    Snapshot& snapshot = sSnapshot;
    tChecked = nullptr;
    if (!Enabled() || !moho::IsSimThread()) {
      return;
    }
    global_State* const g = state->l_G;
    tChecked = g;
    snapshot.collection = ++sCollections;
    gc_verify::CollectObjects(g, snapshot.objects);
    // Host order only: the sorted copy is searched by address and never feeds the sim.
    std::sort(snapshot.objects.begin(), snapshot.objects.end());
    snapshot.objects.erase(std::unique(snapshot.objects.begin(), snapshot.objects.end()), snapshot.objects.end());
    gc_verify::ReadMarks(snapshot.objects, snapshot.before);
    Compute(state);
  }

  struct Walk
  {
    const Snapshot& snapshot;
    const global_State* g;
    std::vector<std::uint8_t> reached;
    std::vector<GCObject*> pending;
    struct Weak
    {
      Table* h;
      bool key;
      bool value;
    };
    std::vector<Weak> weakTables; // in the order the walk found them
    std::size_t unknown = 0;      // edges to objects on no list (should not happen)

    void Mark(
      GCObject* const object
    )
    {
      if (object == nullptr) {
        return;
      }
      const std::int64_t index = IndexOf(snapshot, object);
      if (index < 0) {
        ++unknown;
        return;
      }
      if (reached[static_cast<std::size_t>(index)] != 0u) {
        return;
      }
      reached[static_cast<std::size_t>(index)] = 1u;
      // A fixed object (0x10, strings only) is never traversed; strings have nothing to traverse.
      if (object->gch.tt != LUA_TSTRING) {
        pending.push_back(object);
      }
    }

    void MarkValue(
      const TObject& slot
    )
    {
      if (slot.tt >= LUA_TSTRING) {
        Mark(static_cast<GCObject*>(slot.value.p));
      }
    }

    [[nodiscard]] lu_byte Before(
      const GCObject* const object
    ) const noexcept
    {
      const std::int64_t index = IndexOf(snapshot, object);
      return index < 0 ? lu_byte{0} : snapshot.before[static_cast<std::size_t>(index)];
    }

    /// LuaPlusGCFunction's walk, for a thread whose LuaState is the root one.
    void MarkLuaPlusObjects(
      lua_State* const thread
    )
    {
      if (thread->l_G->userGCFunction != &LuaPlusGCFunction) {
        return;
      }
      auto* const rootState = static_cast<LuaState*>(thread->stateUserData);
      if (rootState == nullptr || rootState != rootState->m_rootState) {
        return;
      }
      LuaObject* const tail = reinterpret_cast<LuaObject*>(&rootState->m_tailObject);
      for (LuaObject* node = rootState->m_headObject.m_next; node != tail; node = node->m_next) {
        MarkValue(node->m_object);
      }
    }

    void Traverse(
      GCObject* const object
    )
    {
      switch (object->gch.tt) {
      case LUA_TTABLE: {
        constexpr int kLuaTagMethodMode = 2;
        Table* const h = &object->h;
        Table* const metatable = h->metatable;
        Mark(valtogco(metatable));
        bool weakkey = false;
        bool weakvalue = false;
        if ((metatable->flags & 4) == 0 && sKeepWeakTablesOf.load(std::memory_order_relaxed) != g) {
          const TObject* const mode = luaH_getstr(metatable, g->tmname[kLuaTagMethodMode]);
          if (mode != nullptr && mode->tt == LUA_TSTRING) {
            const char* const modeText = static_cast<TString*>(mode->value.p)->str;
            weakkey = std::strchr(modeText, 'k') != nullptr;
            weakvalue = std::strchr(modeText, 'v') != nullptr;
          }
        }
        if (weakkey || weakvalue) {
          weakTables.push_back(Weak{h, weakkey, weakvalue});
        }
        if (!weakvalue) {
          for (int index = 0; index < h->sizearray; ++index) {
            MarkValue(h->array[index]);
          }
        }
        for (int index = 0; index < (1 << h->lsizenode); ++index) {
          const Node& node = h->node[index];
          if (node.i_val.tt == LUA_TNIL) {
            continue;
          }
          if (!weakkey) {
            MarkValue(node.Key());
          }
          if (!weakvalue) {
            MarkValue(node.i_val);
          }
        }
        break;
      }
      case LUA_CFUNCTION: {
        CClosure* const cl = &object->cl.c;
        for (int index = 0; index < cl->nupvalues; ++index) {
          MarkValue(cl->upvalue[index]);
        }
        break;
      }
      case LUA_TFUNCTION: {
        LClosure* const cl = &object->cl.l;
        MarkValue(cl->g);
        if (cl->p != nullptr) {
          Mark(valtogco(cl->p));
        }
        for (int index = 0; index < cl->nupvalues; ++index) {
          UpVal* const upvalue = cl->upvals[index];
          if (upvalue == nullptr) {
            continue;
          }
          // traverselclosure follows an upvalue's value only while its mark byte is 0: an open
          // upvalue, or one closed since the last sweep, carries 1 and keeps itself.
          const std::int64_t upIndex = IndexOf(snapshot, valtogco(upvalue));
          if (upIndex >= 0 && reached[static_cast<std::size_t>(upIndex)] == 0u) {
            reached[static_cast<std::size_t>(upIndex)] = 1u;
            if (snapshot.before[static_cast<std::size_t>(upIndex)] == 0u) {
              MarkValue(upvalue->value);
            }
          } else if (upIndex < 0) {
            ++unknown;
          }
        }
        break;
      }
      case LUA_TUSERDATA:
        if (object->u.metatable != nullptr) {
          Mark(valtogco(object->u.metatable));
        }
        break;
      case LUA_TTHREAD: {
        lua_State* const thread = &object->th;
        MarkValue(thread->_gt);
        for (TObject* slot = thread->stack; slot < thread->top; ++slot) {
          MarkValue(*slot);
        }
        MarkLuaPlusObjects(thread);
        break;
      }
      case LUA_TPROTO: {
        Proto* const f = &object->p;
        Mark(valtogco(f->source));
        for (int index = 0; index < f->sizek; ++index) {
          if (f->k[index].tt == LUA_TSTRING) {
            MarkValue(f->k[index]);
          }
        }
        for (int index = 0; index < f->sizeupvalues; ++index) {
          Mark(valtogco(f->upvalues[index]));
        }
        for (int index = 0; index < f->sizep; ++index) {
          Mark(valtogco(f->p[index]));
        }
        for (int index = 0; index < f->sizelocvars; ++index) {
          TString* const varname = f->locvars[index].varname;
          const auto nameBits = reinterpret_cast<std::uintptr_t>(varname);
          if (nameBits >= 0x00100000u && (nameBits & 3u) == 0u) { // as traverseproto skips bad names
            Mark(valtogco(varname));
          }
        }
        break;
      }
      default:
        break;
      }
    }

    void Drain()
    {
      while (!pending.empty()) {
        GCObject* const object = pending.back();
        pending.pop_back();
        Traverse(object);
      }
    }
  };

  struct Reference
  {
    std::vector<std::uint8_t> keep;   // by snapshot index: what the shipped collector keeps
    std::vector<GCObject*> separated; // the userdata it sets aside, sorted
    std::size_t unknown = 0;
  };
  Reference sReference;

  /**
   * The reference, from the heap as it is before the mark: `mark` step by step, the weak-table clears simulated on a
   * side set of cleared slots (the heap is not touched).
   */
  void Compute(
    lua_State* const state
  )
  {
    Snapshot& snapshot = sSnapshot;
    global_State* const g = state->l_G;
    Walk walk{snapshot, g, {}, {}, {}, 0};
    walk.reached.assign(snapshot.objects.size(), 0u);

    // markroot
    walk.MarkValue(g->_defaultmeta);
    for (const TObject& slot : g->_defaultmetatypes) {
      walk.MarkValue(slot);
    }
    walk.MarkValue(g->_registry);
    walk.Traverse(valtogco(g->mainthread)); // traversestack(mainthread) without marking it
    if (state != g->mainthread) {
      walk.Mark(valtogco(state));
    }
    if (g->userGCFunction != nullptr) {
      walk.MarkLuaPlusObjects(g->mainthread);
    }
    walk.Drain();
    const std::size_t firstPassWeak = walk.weakTables.size();

    std::unordered_set<const void*> cleared; // array slots and nodes a clear emptied
    const auto marked = [&walk](const TObject& slot) {
      const std::int64_t index = IndexOf(walk.snapshot, static_cast<GCObject*>(slot.value.p));
      return index < 0 || walk.reached[static_cast<std::size_t>(index)] != 0u;
    };
    const auto clearValues = [&](Table* const h) {
      for (int index = 0; index < h->sizearray; ++index) {
        const TObject& slot = h->array[index];
        if (cleared.count(&slot) != 0u || slot.tt < LUA_TSTRING || slot.value.p == nullptr) {
          continue;
        }
        if (slot.tt == LUA_TSTRING) {
          walk.MarkValue(slot);
        } else if (!marked(slot)) {
          cleared.insert(&slot);
        }
      }
      for (int index = 0; index < (1 << h->lsizenode); ++index) {
        const Node& node = h->node[index];
        const TObject& value = node.i_val;
        if (cleared.count(&node) != 0u || value.tt < LUA_TSTRING || value.value.p == nullptr) {
          continue;
        }
        if (value.tt == LUA_TSTRING) {
          walk.MarkValue(value);
        } else if (!marked(value)) {
          cleared.insert(&node);
        }
      }
    };
    const auto clearKeys = [&](Table* const h) {
      for (int index = 0; index < (1 << h->lsizenode); ++index) {
        const Node& node = h->node[index];
        const TObject key = node.Key();
        if (cleared.count(&node) != 0u || key.tt < LUA_TSTRING || key.value.p == nullptr) {
          continue;
        }
        if (key.tt == LUA_TSTRING) {
          walk.MarkValue(key);
        } else if (!marked(key)) {
          cleared.insert(&node);
        }
      }
    };
    const auto mode = [](const Walk::Weak& weak) {
      return (weak.key ? 1 : 0) | (weak.value ? 2 : 0);
    };

    // cleartablevalues(st.wkv); cleartablevalues(st.wv)
    for (std::size_t index = 0; index < firstPassWeak; ++index) {
      if (mode(walk.weakTables[index]) == 3) {
        clearValues(walk.weakTables[index].h);
      }
    }
    for (std::size_t index = 0; index < firstPassWeak; ++index) {
      if (mode(walk.weakTables[index]) == 2) {
        clearValues(walk.weakTables[index].h);
      }
    }

    // luaC_separateudata
    Reference& reference = sReference;
    reference.separated.clear();
    for (std::size_t index = 0; index < snapshot.objects.size(); ++index) {
      GCObject* const object = snapshot.objects[index];
      const lu_byte before = snapshot.before[index];
      if (
        object->gch.tt == LUA_TUSERDATA && walk.reached[index] == 0u && (before & 0x11u) == 0u && (before & 0x02u) != 0u
      ) {
        reference.separated.push_back(object);
      }
    }
    for (GCObject* const udata : reference.separated) {
      walk.Mark(udata);
    }
    walk.Drain();

    // cleartablekeys(first pass wkv); cleartablekeys(st.wk, both passes); cleartablevalues(st.wv);
    // cleartablekeys(st.wkv); cleartablevalues(st.wkv) - the last three of the second pass.
    const auto pass = [&](const bool second, const int wanted, const bool keys) {
      const std::size_t begin = second ? firstPassWeak : 0u;
      const std::size_t end = second ? walk.weakTables.size() : firstPassWeak;
      for (std::size_t index = begin; index < end; ++index) {
        if (mode(walk.weakTables[index]) == wanted) {
          if (keys) {
            clearKeys(walk.weakTables[index].h);
          } else {
            clearValues(walk.weakTables[index].h);
          }
        }
      }
    };
    pass(false, 3, true);
    pass(false, 1, true);
    pass(true, 1, true);
    pass(true, 2, false);
    pass(true, 3, true);
    pass(true, 3, false);

    reference.keep.assign(snapshot.objects.size(), 0u);
    for (std::size_t index = 0; index < snapshot.objects.size(); ++index) {
      reference.keep[index] = (walk.reached[index] != 0u || (snapshot.before[index] & 0xF9u) != 0u) ? 1u : 0u;
    }
    reference.unknown = walk.unknown;
  }

  /**
   * After the mark (weak tables cleared, finalizable userdata set aside), before the sweep.
   * `keptBySweep(object)` is the sweep's live test.
   */
  template <class KeptBySweep>
  void Finish(
    lua_State* const state,
    KeptBySweep&& keptBySweep
  )
  {
    Snapshot& snapshot = sSnapshot;
    if (tChecked != state->l_G) {
      return;
    }
    tChecked = nullptr;
    global_State* const g = state->l_G;
    const Reference& reference = sReference;

    std::vector<GCObject*> queued;
    for (GCObject* udata = g->tmudata; udata != nullptr; udata = udata->gch.next) {
      queued.push_back(udata);
    }
    std::sort(queued.begin(), queued.end()); // host order only, compared as a set
    std::size_t mismatches = 0;
    if (queued != reference.separated) {
      ++mismatches;
      if (++snapshot.reported <= 200) {
        scfa::Warnf(
          "[GCCHECK] collection %ld: %zu userdata set aside for finalizing, the reference sets aside %zu",
          snapshot.collection,
          queued.size(),
          reference.separated.size()
        );
      }
    }

    // Compare with what the sweep keeps.
    std::size_t kept = 0;
    std::size_t objectMismatches = 0;
    for (std::size_t index = 0; index < snapshot.objects.size(); ++index) {
      GCObject* const object = snapshot.objects[index];
      if (object == valtogco(g->mainthread) || std::binary_search(queued.begin(), queued.end(), object)) {
        continue; // never swept / set aside
      }
      const bool expected = reference.keep[index] != 0u;
      const bool real = keptBySweep(object);
      kept += expected ? 1u : 0u;
      if (expected == real) {
        continue;
      }
      ++objectMismatches;
      if (++snapshot.reported <= 200) {
        scfa::Warnf(
          "[GCCHECK] collection %ld: %s %p before=%02X now=%02X reference %s, sweep %s",
          snapshot.collection,
          gc_verify::TypeName(object->gch.tt),
          static_cast<void*>(object),
          snapshot.before[index],
          object->gch.marked,
          expected ? "keeps" : "frees",
          real ? "keeps" : "frees"
        );
      }
    }
    mismatches += objectMismatches;
    if (mismatches != 0u && snapshot.reported <= 200) {
      scfa::Warnf(
        "[GCCHECK] collection %ld: %zu mismatches (%zu objects, %zu unknown edges)",
        snapshot.collection,
        mismatches,
        objectMismatches,
        reference.unknown
      );
    }
    if (snapshot.collection % 50 == 1) {
      scfa::Logf(
        "[GCCHECK-OK] collection %ld: %zu objects, %zu kept, %zu set aside, %zu mismatches so far in this collection",
        snapshot.collection,
        snapshot.objects.size(),
        kept,
        reference.separated.size(),
        mismatches
      );
    }
  }
} // namespace gc_reference
} // extern "C++"
