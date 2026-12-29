// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Added in our engine implementation (lua_TailDispatch): the lean interpreter with a function for each instruction,
// which ends in a jump to the next one's. The interpreter's state is the arguments, so it stays in registers from one
// handler to the next, and a handler that calls out keeps only what it needs itself. Included by LuaObjectVm.inl after
// LuaExecuteLean.inl. A line or count hook makes the loop take over (LuaExecuteLean), until this call into Lua ends.

#if (SCFA_ARCH_X64 || SCFA_ARCH_ARM64) && __has_cpp_attribute(clang::preserve_none) &&                                 \
  __has_cpp_attribute(clang::musttail)
#define SCFA_LUA_TAIL_DISPATCH 1

extern "C++" {
#define SCFA_LEAN_PARAMS                                                                                               \
  [[maybe_unused]] lua_State *const L, [[maybe_unused]] const Instruction *pc, [[maybe_unused]] StkId base,            \
    [[maybe_unused]] TObject *const k, [[maybe_unused]] LClosure *const cl, [[maybe_unused]] const void *dispatch,     \
    [[maybe_unused]] Instruction i
#define SCFA_LEAN_ARGS L, pc, base, k, cl, dispatch, i
// Never one inside another: a rare handler in a short one makes that keep values on the C stack.
#define SCFA_LEAN_FUNCTION(name)                                                                                       \
  [[clang::preserve_none, gnu::noinline]] static TObject* LeanTail##name(SCFA_LEAN_PARAMS)

SCFA_LEAN_FUNCTION(Move);
SCFA_LEAN_FUNCTION(LoadK);
SCFA_LEAN_FUNCTION(LoadBool);
SCFA_LEAN_FUNCTION(LoadNil);
SCFA_LEAN_FUNCTION(GetUpval);
SCFA_LEAN_FUNCTION(GetGlobal);
SCFA_LEAN_FUNCTION(GetTable);
SCFA_LEAN_FUNCTION(SetGlobal);
SCFA_LEAN_FUNCTION(SetUpval);
SCFA_LEAN_FUNCTION(SetTable);
SCFA_LEAN_FUNCTION(NewTable);
SCFA_LEAN_FUNCTION(Self);
SCFA_LEAN_FUNCTION(Add);
SCFA_LEAN_FUNCTION(Sub);
SCFA_LEAN_FUNCTION(Mul);
SCFA_LEAN_FUNCTION(Div);
SCFA_LEAN_FUNCTION(BAnd);
SCFA_LEAN_FUNCTION(Unm);
SCFA_LEAN_FUNCTION(Not);
SCFA_LEAN_FUNCTION(Concat);
SCFA_LEAN_FUNCTION(Jmp);
SCFA_LEAN_FUNCTION(Eq);
SCFA_LEAN_FUNCTION(Lt);
SCFA_LEAN_FUNCTION(Le);
SCFA_LEAN_FUNCTION(Test);
SCFA_LEAN_FUNCTION(Call);
SCFA_LEAN_FUNCTION(Return);
SCFA_LEAN_FUNCTION(ForLoop);
SCFA_LEAN_FUNCTION(TForLoop);
SCFA_LEAN_FUNCTION(TForPrep);
SCFA_LEAN_FUNCTION(SetList);
SCFA_LEAN_FUNCTION(Close);
SCFA_LEAN_FUNCTION(Closure);
SCFA_LEAN_FUNCTION(Default);
SCFA_LEAN_FUNCTION(ShortGetUpval);
SCFA_LEAN_FUNCTION(ShortGetGlobal);
SCFA_LEAN_FUNCTION(NextGetGlobal);
SCFA_LEAN_FUNCTION(ShortGetTable);
SCFA_LEAN_FUNCTION(NextGetTable);
SCFA_LEAN_FUNCTION(ShortSetTable);
SCFA_LEAN_FUNCTION(ShortSelf);
SCFA_LEAN_FUNCTION(NextSelf);
SCFA_LEAN_FUNCTION(ShortAdd);
SCFA_LEAN_FUNCTION(ShortSub);
SCFA_LEAN_FUNCTION(ShortMul);
SCFA_LEAN_FUNCTION(ShortDiv);
SCFA_LEAN_FUNCTION(ShortEq);
SCFA_LEAN_FUNCTION(ShortLt);
SCFA_LEAN_FUNCTION(ShortLe);
SCFA_LEAN_FUNCTION(ShortCall);
SCFA_LEAN_FUNCTION(ShortReturn);
SCFA_LEAN_FUNCTION(ShortForLoop);
SCFA_LEAN_FUNCTION(Hook);
SCFA_LEAN_FUNCTION(CallEntry);
SCFA_LEAN_FUNCTION(RetEntry);
using LeanTailFunction = decltype(&LeanTailMove);

static constexpr LeanTailFunction kLeanTailTargets[64] = {
  &LeanTailMove,           &LeanTailLoadK,         &LeanTailLoadBool,     &LeanTailLoadNil,  &LeanTailShortGetUpval,
  &LeanTailShortGetGlobal, &LeanTailShortGetTable, &LeanTailSetGlobal,    &LeanTailSetUpval, &LeanTailShortSetTable,
  &LeanTailNewTable,       &LeanTailShortSelf,     &LeanTailShortAdd,     &LeanTailShortSub, &LeanTailShortMul,
  &LeanTailShortDiv,       &LeanTailBAnd,          &LeanTailBAnd,         &LeanTailBAnd,     &LeanTailBAnd,
  &LeanTailBAnd,           &LeanTailUnm,           &LeanTailNot,          &LeanTailConcat,   &LeanTailJmp,
  &LeanTailShortEq,        &LeanTailShortLt,       &LeanTailShortLe,      &LeanTailTest,     &LeanTailShortCall,
  &LeanTailCall,           &LeanTailShortReturn,   &LeanTailShortForLoop, &LeanTailTForLoop, &LeanTailTForPrep,
  &LeanTailSetList,        &LeanTailSetList,       &LeanTailClose,        &LeanTailClosure,  &LeanTailDefault,
  &LeanTailDefault,        &LeanTailDefault,       &LeanTailDefault,      &LeanTailDefault,  &LeanTailDefault,
  &LeanTailDefault,        &LeanTailDefault,       &LeanTailDefault,      &LeanTailDefault,  &LeanTailDefault,
  &LeanTailDefault,        &LeanTailDefault,       &LeanTailDefault,      &LeanTailDefault,  &LeanTailDefault,
  &LeanTailDefault,        &LeanTailDefault,       &LeanTailDefault,      &LeanTailDefault,  &LeanTailDefault,
  &LeanTailDefault,        &LeanTailDefault,       &LeanTailDefault,      &LeanTailDefault,
};
// Every instruction to the loop: what the dispatch reads while a line or count hook is set.
static constexpr LeanTailFunction kLeanTailHookTargets[64] = {
  &LeanTailHook, &LeanTailHook, &LeanTailHook, &LeanTailHook, &LeanTailHook, &LeanTailHook, &LeanTailHook,
  &LeanTailHook, &LeanTailHook, &LeanTailHook, &LeanTailHook, &LeanTailHook, &LeanTailHook, &LeanTailHook,
  &LeanTailHook, &LeanTailHook, &LeanTailHook, &LeanTailHook, &LeanTailHook, &LeanTailHook, &LeanTailHook,
  &LeanTailHook, &LeanTailHook, &LeanTailHook, &LeanTailHook, &LeanTailHook, &LeanTailHook, &LeanTailHook,
  &LeanTailHook, &LeanTailHook, &LeanTailHook, &LeanTailHook, &LeanTailHook, &LeanTailHook, &LeanTailHook,
  &LeanTailHook, &LeanTailHook, &LeanTailHook, &LeanTailHook, &LeanTailHook, &LeanTailHook, &LeanTailHook,
  &LeanTailHook, &LeanTailHook, &LeanTailHook, &LeanTailHook, &LeanTailHook, &LeanTailHook, &LeanTailHook,
  &LeanTailHook, &LeanTailHook, &LeanTailHook, &LeanTailHook, &LeanTailHook, &LeanTailHook, &LeanTailHook,
  &LeanTailHook, &LeanTailHook, &LeanTailHook, &LeanTailHook, &LeanTailHook, &LeanTailHook, &LeanTailHook,
  &LeanTailHook,
};

#define SCFA_LEAN_NEXT()                                                                                               \
  do {                                                                                                                 \
    i = *pc++;                                                                                                         \
    [[clang::musttail]] return static_cast<const LeanTailFunction*>(dispatch)[LuaGetOpcode(i)](SCFA_LEAN_ARGS);        \
  } while (false)
#define SCFA_LEAN_RELOAD()                                                                                             \
  do {                                                                                                                 \
    base = L->base;                                                                                                    \
    dispatch = ((L->l_G->hookmask & (kHookMaskLine | kHookMaskCount)) != 0) ? kLeanTailHookTargets : kLeanTailTargets; \
  } while (false)
#define SCFA_LEAN_SAVEPC() (L->ci->savedpc = pc - 1)
#define SCFA_LEAN_RB() (base + LuaGetArgB(i))
#define SCFA_LEAN_RKB() ((LuaGetArgB(i) >= kLuaMaxStack) ? &k[LuaGetArgB(i) - kLuaMaxStack] : &base[LuaGetArgB(i)])
#define SCFA_LEAN_RKC() ((LuaGetArgC(i) >= kLuaMaxStack) ? &k[LuaGetArgC(i) - kLuaMaxStack] : &base[LuaGetArgC(i)])
#define SCFA_LEAN_LEAVE() ((void)0) // LuaExecuteTail puts `lstate` back
#define SCFA_LEAN_CALLENTRY() [[clang::musttail]] return LeanTailCallEntry(SCFA_LEAN_ARGS)
#define SCFA_LEAN_RETENTRY() [[clang::musttail]] return LeanTailRetEntry(SCFA_LEAN_ARGS)
#define SCFA_LEAN_INDEX(object) LeanTailIndex(L, object, key, pc)
#define SCFA_LEAN_OP(name)                                                                                             \
  SCFA_LEAN_FUNCTION(name)                                                                                             \
  {                                                                                                                    \
    [[maybe_unused]] constexpr bool kCheck = false;                                                                    \
    [[maybe_unused]] const global_State* const G = L->l_G;                                                             \
    [[maybe_unused]] const StkId ra = base + LuaGetArgA(i);
#define SCFA_LEAN_ALSO(name)
#define SCFA_LEAN_END }

/// LuaLeanIndex apart from the handlers, which then keep nothing across a call on their fast path.
[[gnu::noinline]] static const TObject* LeanTailIndex(
  lua_State* const L,
  const TObject* const t,
  const TObject* const key,
  const Instruction* const pc
)
{
  return LuaLeanIndex(L, t, key, [&] {
    SCFA_LEAN_SAVEPC();
  });
}

#include "LuaLeanHandlers.inl"

// ---- the most-run instructions in their usual case, with no call: each tests everything before it writes, and what it
// doesn't take goes to the shared handler, which starts over.

#define SCFA_LEAN_SHORT(name)                                                                                          \
  SCFA_LEAN_FUNCTION(Short##name)                                                                                      \
  {                                                                                                                    \
    [[maybe_unused]] const StkId ra = base + LuaGetArgA(i);
#define SCFA_LEAN_SHARED(name) [[clang::musttail]] return LeanTail##name(SCFA_LEAN_ARGS)

SCFA_LEAN_SHORT(
  GetUpval
)
const int upIndex = LuaGetArgB(i);
if (upIndex >= static_cast<int>(cl->nupvalues) || cl->upvals[upIndex] == nullptr) [[unlikely]] {
  SCFA_LEAN_SHARED(GetUpval);
}
*ra = *cl->upvals[upIndex]->v;
SCFA_LEAN_NEXT();
}

// A table read: `Short` finds a string key in the table itself, `Next` in its `__index` table or a number key in the
// array, and the shared handler does the rest.
#define SCFA_LEAN_NEXT_STEP(name)                                                                                      \
  SCFA_LEAN_FUNCTION(Next##name)                                                                                       \
  {                                                                                                                    \
    [[maybe_unused]] const StkId ra = base + LuaGetArgA(i);
#define SCFA_LEAN_GO_NEXT(name) [[clang::musttail]] return LeanTailNext##name(SCFA_LEAN_ARGS)

/// The value of a string key that `t` itself lacks, from its `__index` table; null when that takes more steps.
[[clang::always_inline]] static inline const TObject* LeanNextIndex(
  lua_State* const L,
  const TObject* const t,
  const TObject* const key
)
{
  const TObject* next = nullptr;
  return moho::lua_LeanIndex ? LuaLeanIndexString(L, t, key, &next) : nullptr;
}

SCFA_LEAN_SHORT(
  GetGlobal
)
const TObject* const value =
  luaH_getstr(static_cast<Table*>(cl->g.value.p), static_cast<TString*>(k[LuaGetArgBx(i)].value.p));
if (value->tt == LUA_TNIL) {
  SCFA_LEAN_GO_NEXT(GetGlobal);
}
*ra = *value;
SCFA_LEAN_NEXT();
}

SCFA_LEAN_NEXT_STEP(
  GetGlobal
)
const TObject* const value = LeanNextIndex(L, &cl->g, &k[LuaGetArgBx(i)]);
if (value == nullptr) [[unlikely]] {
  SCFA_LEAN_SHARED(GetGlobal);
}
*ra = *value;
SCFA_LEAN_NEXT();
}

SCFA_LEAN_SHORT(
  GetTable
)
const TObject* const table = SCFA_LEAN_RB();
const TObject* const key = SCFA_LEAN_RKC();
if (table->tt != LUA_TTABLE || key->tt != LUA_TSTRING) {
  SCFA_LEAN_GO_NEXT(GetTable);
}
const TObject* const value = luaH_getstr(static_cast<Table*>(table->value.p), static_cast<TString*>(key->value.p));
if (value->tt == LUA_TNIL) {
  SCFA_LEAN_GO_NEXT(GetTable);
}
*ra = *value;
SCFA_LEAN_NEXT();
}

SCFA_LEAN_NEXT_STEP(
  GetTable
)
const TObject* const table = SCFA_LEAN_RB();
const TObject* const key = SCFA_LEAN_RKC();
if (table->tt != LUA_TTABLE) [[unlikely]] {
  SCFA_LEAN_SHARED(GetTable);
}
const TObject* const value =
  (key->tt == LUA_TSTRING) ? LeanNextIndex(L, table, key) : LuaArraySlot(static_cast<Table*>(table->value.p), key);
if (value == nullptr || (value->tt == LUA_TNIL && key->tt != LUA_TSTRING)) {
  SCFA_LEAN_SHARED(GetTable);
}
*ra = *value;
SCFA_LEAN_NEXT();
}

SCFA_LEAN_SHORT(
  Self
)
const TObject* const object = SCFA_LEAN_RB();
const TObject* const key = SCFA_LEAN_RKC();
if (object->tt != LUA_TTABLE || key->tt != LUA_TSTRING) {
  SCFA_LEAN_SHARED(Self);
}
const TObject* const value = luaH_getstr(static_cast<Table*>(object->value.p), static_cast<TString*>(key->value.p));
if (value->tt == LUA_TNIL) {
  SCFA_LEAN_GO_NEXT(Self);
}
ra[1] = *object;
*ra = *value;
SCFA_LEAN_NEXT();
}

SCFA_LEAN_NEXT_STEP(
  Self
)
const TObject* const object = SCFA_LEAN_RB();
const TObject* const value = LeanNextIndex(L, object, SCFA_LEAN_RKC());
if (value == nullptr) {
  SCFA_LEAN_SHARED(Self);
}
ra[1] = *object;
*ra = *value;
SCFA_LEAN_NEXT();
}

#undef SCFA_LEAN_NEXT_STEP
#undef SCFA_LEAN_GO_NEXT

SCFA_LEAN_SHORT(
  SetTable
)
const TObject* const key = SCFA_LEAN_RKB();
if (ra->tt == LUA_TTABLE) [[likely]] {
  Table* const h = static_cast<Table*>(ra->value.p);
  TObject* const slot = (key->tt == LUA_TSTRING)
    ? const_cast<TObject*>(luaH_getstr(h, static_cast<TString*>(key->value.p)))
    : LuaArraySlot(h, key);
  // Nothing to tell a collector: LuaTableWritten and LuaGcBarrierTable would do nothing.
  if (slot != nullptr && slot->tt != LUA_TNIL && (h->gcFlags & 1u) != 0u && (h->marked & lua::igc::kBlack) == 0u)
    [[likely]] {
    h->flags = 0;
    *slot = *SCFA_LEAN_RKC();
    SCFA_LEAN_NEXT();
  }
}
SCFA_LEAN_SHARED(SetTable);
}

#define SCFA_LEAN_SHORT_MATH(name, ...)                                                                                \
  SCFA_LEAN_SHORT(name)                                                                                                \
  const TObject* const b = SCFA_LEAN_RKB();                                                                            \
  const TObject* const c = SCFA_LEAN_RKC();                                                                            \
  if (b->tt != LUA_TNUMBER || c->tt != LUA_TNUMBER) [[unlikely]] {                                                     \
    SCFA_LEAN_SHARED(name);                                                                                            \
  }                                                                                                                    \
  ra->value.n = platform::ScriptResult(__VA_ARGS__);                                                                   \
  ra->tt = LUA_TNUMBER;                                                                                                \
  SCFA_LEAN_NEXT();                                                                                                    \
  }
SCFA_LEAN_SHORT_MATH(
  Add,
  c->value.n + b->value.n,
  c->value.n,
  b->value.n
)
SCFA_LEAN_SHORT_MATH(
  Sub,
  b->value.n - c->value.n,
  b->value.n,
  c->value.n
)
SCFA_LEAN_SHORT_MATH(
  Mul,
  c->value.n * b->value.n,
  c->value.n,
  b->value.n
)
SCFA_LEAN_SHORT_MATH(
  Div,
  b->value.n / c->value.n,
  b->value.n,
  c->value.n
)
#undef SCFA_LEAN_SHORT_MATH

// A comparison's jump, which follows it, when `result` is what A asks for; else past it.
#define SCFA_LEAN_COMPARED(result)                                                                                     \
  do {                                                                                                                 \
    pc += ((result) == (LuaGetArgA(i) != 0)) ? LuaGetArgSBx(*pc) + 1 : 1;                                              \
    SCFA_LEAN_NEXT();                                                                                                  \
  } while (false)

SCFA_LEAN_SHORT(
  Eq
)
const TObject* const b = SCFA_LEAN_RKB();
const TObject* const c = SCFA_LEAN_RKC();
bool equal = false;
if (b->tt == c->tt) {
  switch (b->tt) { // luaV_equalval; tables and userdata that differ may have an __eq
  case LUA_TNIL:
    equal = true;
    break;
  case LUA_TBOOLEAN:
    equal = b->value.b == c->value.b;
    break;
  case LUA_TNUMBER:
    equal = b->value.n == c->value.n;
    break;
  default:
    equal = b->value.p == c->value.p;
    if (!equal && (b->tt == LUA_TTABLE || b->tt == LUA_TUSERDATA)) {
      SCFA_LEAN_SHARED(Eq);
    }
    break;
  }
}
SCFA_LEAN_COMPARED(equal);
}

SCFA_LEAN_SHORT(
  Lt
)
const TObject* const b = SCFA_LEAN_RKB();
const TObject* const c = SCFA_LEAN_RKC();
if (b->tt != LUA_TNUMBER || c->tt != LUA_TNUMBER) [[unlikely]] {
  SCFA_LEAN_SHARED(Lt);
}
SCFA_LEAN_COMPARED(c->value.n > b->value.n);
}

SCFA_LEAN_SHORT(
  Le
)
const TObject* const b = SCFA_LEAN_RKB();
const TObject* const c = SCFA_LEAN_RKC();
if (b->tt != LUA_TNUMBER || c->tt != LUA_TNUMBER) [[unlikely]] {
  SCFA_LEAN_SHARED(Le);
}
SCFA_LEAN_COMPARED(c->value.n >= b->value.n);
}

/// The first or next instruction of the running frame, whose function is `running`; no hook is set.
#define SCFA_LEAN_ENTER(running, at)                                                                                   \
  do {                                                                                                                 \
    LClosure* const entered = (running);                                                                               \
    pc = (at);                                                                                                         \
    base = L->base;                                                                                                    \
    i = *pc++;                                                                                                         \
    [[clang::musttail]] return static_cast<const LeanTailFunction*>(dispatch)[LuaGetOpcode(i)](                        \
      L, pc, base, entered->p->k, entered, dispatch, i                                                                 \
    );                                                                                                                 \
  } while (false)

SCFA_LEAN_SHORT(
  Call
)
if (ra->tt != LUA_TFUNCTION || (L->l_G->hookmask & kHookMaskCall) != 0) {
  SCFA_LEAN_SHARED(Call);
}
LClosure* const callee = &static_cast<GCObject*>(ra->value.p)->cl.l;
Proto* const proto = callee->p;
StkId slot = (LuaGetArgB(i) != 0) ? ra + LuaGetArgB(i) : L->top;
CallInfo* const ci = L->ci + 1;
if (proto->is_vararg != 0 || ci == L->end_ci || L->stack_last - slot <= proto->maxstacksize) [[unlikely]] {
  SCFA_LEAN_SHARED(Call);
}
L->ci->state = kFrameCalling;
L->ci->savedpc = pc - 1; // points at this OP_CALL
L->ci = ci;
const StkId top = ra + 1 + proto->maxstacksize;
ci->base = ra + 1;
L->base = ra + 1;
ci->top = top;
ci->savedpc = proto->code;
ci->tailcalls = 0;
ci->state = kFrameRunning;
ci->pc = nullptr;
ci->reserved0 = 0;
ci->reserved1 = 0;
ci->reserved2 = 0;
for (; slot < top; ++slot) {
  slot->tt = LUA_TNIL;
}
L->top = top;
reinterpret_cast<std::uint32_t&>(proto->reserved8) += 1u;
SCFA_LEAN_ENTER(callee, proto->code);
}

SCFA_LEAN_SHORT(
  Return
)
CallInfo* const caller = L->ci - 1;
if (L->openupval != nullptr || caller->state != kFrameCalling || L->l_G->hookmask != 0) [[unlikely]] {
  SCFA_LEAN_SHARED(Return);
}
const StkId end = (LuaGetArgB(i) != 0) ? ra + LuaGetArgB(i) - 1 : L->top;
L->ci->savedpc = pc;
const Instruction* const call = caller->savedpc;
// luaD_poscall
const int nresults = LuaGetArgC(*call) - 1;
int wanted = nresults;
StkId to = base - 1;
const TObject* from = ra;
for (; wanted != 0 && from < end; --wanted) {
  *to++ = *from++;
}
for (; wanted > 0; --wanted) {
  (to++)->tt = LUA_TNIL;
}
L->ci = caller;
L->base = caller->base;
L->top = (nresults >= 0) ? caller->top : to;
caller->state = kFrameRunning;
caller->savedpc = call + 1; // step past the OP_CALL
caller->pc = nullptr;
SCFA_LEAN_ENTER(&static_cast<GCObject*>(caller->base[-1].value.p)->cl.l, call + 1);
}

SCFA_LEAN_SHORT(
  ForLoop
)
if (ra->tt != LUA_TNUMBER || ra[1].tt != LUA_TNUMBER || ra[2].tt != LUA_TNUMBER) [[unlikely]] {
  SCFA_LEAN_SHARED(ForLoop);
}
const float step = ra[2].value.n;
const float limit = ra[1].value.n;
const float index = ra->value.n + step;
if ((step > 0.0f) ? (index <= limit) : (index >= limit)) {
  pc += LuaGetArgSBx(i); // jump back to the body
  ra->value.n = index;
}
SCFA_LEAN_NEXT();
}

#undef SCFA_LEAN_SHORT
#undef SCFA_LEAN_SHARED
#undef SCFA_LEAN_COMPARED
#undef SCFA_LEAN_ENTER

SCFA_LEAN_FUNCTION(
  Hook
)
{
  SCFA_LEAN_SAVEPC();
  return LuaExecuteLean<false, true, true>(L);
}

/// A fresh call: the call hook sees it before the first instruction.
SCFA_LEAN_FUNCTION(
  CallEntry
)
{
  if ((L->l_G->hookmask & kHookMaskCall) != 0) {
    luaD_callhook(L, kHookEventCall, -1);
  }
  SCFA_LEAN_RETENTRY();
}

/// The frame is set up: its function, its constants and where it goes on.
SCFA_LEAN_FUNCTION(
  RetEntry
)
{
  LClosure* const running = &static_cast<GCObject*>(L->base[-1].value.p)->cl.l;
  pc = L->ci->savedpc;
  SCFA_LEAN_RELOAD();
  L->ci->pc = nullptr; // the crash handler reads savedpc
  i = *pc++;
  [[clang::musttail]] return static_cast<const LeanTailFunction*>(dispatch)[LuaGetOpcode(i)](
    L, pc, base, running->p->k, running, dispatch, i
  );
}

/// luaV_execute by tail calls.
static TObject* LuaExecuteTail(
  lua_State* const L
)
{
  struct ActiveThreadGuard
  {
    global_State* g;
    lua_State* previous;
    ~ActiveThreadGuard()
    {
      g->lstate = previous;
    }
  } const activeThreadGuard{L->l_G, L->l_G->lstate};
  L->l_G->lstate = L;
  return LeanTailCallEntry(L, nullptr, nullptr, nullptr, nullptr, nullptr, 0);
}

#undef SCFA_LEAN_PARAMS
#undef SCFA_LEAN_ARGS
#undef SCFA_LEAN_FUNCTION
#undef SCFA_LEAN_NEXT
#undef SCFA_LEAN_RELOAD
#undef SCFA_LEAN_SAVEPC
#undef SCFA_LEAN_RB
#undef SCFA_LEAN_RKB
#undef SCFA_LEAN_RKC
#undef SCFA_LEAN_LEAVE
#undef SCFA_LEAN_CALLENTRY
#undef SCFA_LEAN_RETENTRY
#undef SCFA_LEAN_INDEX
#undef SCFA_LEAN_OP
#undef SCFA_LEAN_ALSO
#undef SCFA_LEAN_END
} // extern "C++"
#else
#define SCFA_LUA_TAIL_DISPATCH 0
#endif
