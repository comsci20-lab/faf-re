// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
// Issue #782: a resource whose load throws must fail, not leave its record loading for good.

#include <atomic>
#include <chrono>
#include <future>
#include <memory>
#include <stdexcept>
#include <thread>
#include <tuple>
#include <typeinfo>
#include <utility>
#include <gtest/gtest.h>

#include "moho/resource/ResourceFactory.h"
#include "moho/resource/ResourceManager.h"
#include "moho/serialization/PrefetchHandleBase.h"
#include "scfa/core/reflection/Reflection.h"

namespace
{
  /** The resource types of the test factories: each factory is found by its type. */
  template <class T>
  class ProbeTypeInfo final : public scfa::RType
  {
  public:
    explicit ProbeTypeInfo(
      const char* const name
    )
      : mName(name)
    {
      scfa::PreRegisterRType(typeid(T), this);
    }

    [[nodiscard]] const char* GetName() const override
    {
      return mName;
    }

    void Init() override
    {
      size_ = static_cast<int>(sizeof(T));
      scfa::RType::Init();
      Finish();
    }

  private:
    const char* mName;
  };

  struct ThrowingProbe
  {
    int value;
  };
  struct DecodeProbe
  {
    int value;
  };
  struct DecodeBytes
  {
    int value;
  };
  struct BlockingProbe
  {
    int value;
  };

  ProbeTypeInfo<ThrowingProbe> gThrowingProbeType("scfa::ResourceManagerTestsThrowingProbe");
  ProbeTypeInfo<DecodeProbe> gDecodeProbeType("scfa::ResourceManagerTestsDecodeProbe");
  ProbeTypeInfo<DecodeBytes> gDecodeBytesType("scfa::ResourceManagerTestsDecodeBytes");
  ProbeTypeInfo<BlockingProbe> gBlockingProbeType("scfa::ResourceManagerTestsBlockingProbe");

  /** Every load and preload throws, as the texture factory does for a file its decoder refuses. */
  class ThrowingFactory final : public moho::ResourceFactory<ThrowingProbe>
  {
  public:
    std::shared_ptr<ThrowingProbe> LoadImpl(
      scfa::StrArg
    ) override
    {
      ++loads;
      throw std::runtime_error("this file can't be decoded");
    }

    std::shared_ptr<ThrowingProbe> PreloadImpl(
      scfa::StrArg
    ) override
    {
      ++preloads;
      throw std::runtime_error("this file can't be decoded");
    }

    std::atomic<int> loads{0};
    std::atomic<int> preloads{0};
  };

  /** As the texture factory: the preload reads the bytes, and decoding them (`LoadFrom`) throws. */
  class DecodeFactory final : public moho::ResourceFactoryPreload<DecodeProbe, DecodeBytes>
  {
  public:
    std::shared_ptr<DecodeProbe> LoadImpl(
      scfa::StrArg
    ) override
    {
      ++loads;
      throw std::runtime_error("this file can't be decoded");
    }

    std::shared_ptr<DecodeBytes> PreloadImpl(
      scfa::StrArg
    ) override
    {
      ++preloads;
      return std::make_shared<DecodeBytes>();
    }

    std::shared_ptr<DecodeProbe> LoadFromImpl(
      scfa::StrArg,
      std::shared_ptr<DecodeBytes>
    ) override
    {
      ++decodes;
      throw std::runtime_error("these bytes can't be decoded");
    }

    std::atomic<int> loads{0};
    std::atomic<int> preloads{0};
    std::atomic<int> decodes{0};
  };

  /** The load waits for the test's go, then throws: another request can be waiting on it meanwhile. */
  class BlockingFactory final : public moho::ResourceFactory<BlockingProbe>
  {
  public:
    std::shared_ptr<BlockingProbe> LoadImpl(
      scfa::StrArg
    ) override
    {
      ++loads;
      entered = true;
      go.wait();
      throw std::runtime_error("this file can't be decoded");
    }

    std::atomic<int> loads{0};
    std::atomic<bool> entered{false};
    std::promise<void> release;
    std::shared_future<void> go = release.get_future().share();
  };

  // Built before main, as the engine's factories are: they wait in the manager's pending list until activation.
  ThrowingFactory gThrowingFactory;
  DecodeFactory gDecodeFactory;
  BlockingFactory gBlockingFactory;

  struct SRequest
  {
    std::shared_ptr<void> resource;
    bool threw = false;
  };

  /** `RES_GetResource` on its own thread, detached: a request that hangs is reported instead of hanging the test. */
  template <class T>
  std::future<SRequest> Request(
    const char* const path
  )
  {
    auto done = std::make_shared<std::promise<SRequest>>();
    std::future<SRequest> result = done->get_future();
    std::thread([done, path]() {
      SRequest request;
      try {
        request.resource = moho::RES_GetResource(path, nullptr, scfa::RTypeOf<T>());
      } catch (...) {
        request.threw = true;
      }
      done->set_value(request);
    }).detach();
    return result;
  }

  constexpr std::chrono::seconds kHang{10};

  template <class Predicate>
  bool WaitFor(
    Predicate done
  )
  {
    const auto deadline = std::chrono::steady_clock::now() + kHang;
    while (!done()) {
      if (std::chrono::steady_clock::now() > deadline) {
        return false;
      }
      std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    return true;
  }

  /** The game stops the prefetch thread on its way out (`RES_Exit`); a test that started it does the same. */
  class StopPrefetchThread final : public ::testing::Environment
  {
  public:
    void TearDown() override
    {
      moho::RES_Exit();
    }
  };

  [[maybe_unused]] ::testing::Environment* const gStopPrefetchThread =
    ::testing::AddGlobalTestEnvironment(new StopPrefetchThread());

  class ResourceManagerThrowingLoad : public ::testing::Test
  {
  protected:
    void SetUp() override
    {
      moho::RES_ActivatePendingFactories();
    }
  };
} // namespace

TEST_F(
  ResourceManagerThrowingLoad,
  ALoadThatThrowsFailsAndTheNextRequestReturnsAtOnce
)
{
  const char* const path = "resource-manager-tests/foreground.probe";
  const int loadsBefore = gThrowingFactory.loads;

  std::future<SRequest> first = Request<ThrowingProbe>(path);
  ASSERT_EQ(first.wait_for(kHang), std::future_status::ready);
  EXPECT_TRUE(first.get().threw) << "the first request reports the factory's error";

  std::future<SRequest> second = Request<ThrowingProbe>(path);
  ASSERT_EQ(second.wait_for(kHang), std::future_status::ready)
    << "the second request for the file waited for a load that had ended";
  const SRequest again = second.get();
  EXPECT_FALSE(again.threw);
  EXPECT_EQ(again.resource, nullptr);
  EXPECT_EQ(gThrowingFactory.loads - loadsBefore, 1) << "a failed load is kept, not tried on every request";
}

TEST_F(
  ResourceManagerThrowingLoad,
  ARequestWaitingOnAThrowingLoadWakesWithTheFailure
)
{
  const char* const path = "resource-manager-tests/blocking.probe";
  std::future<SRequest> first = Request<BlockingProbe>(path);
  ASSERT_TRUE(WaitFor([] {
    return gBlockingFactory.entered.load();
  }));
  std::future<SRequest> waiting = Request<BlockingProbe>(path);
  std::this_thread::sleep_for(std::chrono::milliseconds(50)); // into its wait for the load in progress
  gBlockingFactory.release.set_value();

  ASSERT_EQ(first.wait_for(kHang), std::future_status::ready);
  EXPECT_TRUE(first.get().threw);
  ASSERT_EQ(waiting.wait_for(kHang), std::future_status::ready) << "a request waiting on the load was never woken";
  const SRequest woken = waiting.get();
  EXPECT_FALSE(woken.threw);
  EXPECT_EQ(woken.resource, nullptr);
  EXPECT_EQ(gBlockingFactory.loads, 1) << "the waiting request takes the failure, it doesn't load again";
}

TEST_F(
  ResourceManagerThrowingLoad,
  APreloadThatThrowsFailsTheFile
)
{
  const char* const path = "resource-manager-tests/preload-soon.probe";
  const int preloadsBefore = gThrowingFactory.preloads;
  const int loadsBefore = gThrowingFactory.loads;
  moho::ResourceManager& manager = *moho::RES_GetResourceManager();
  const moho::PrefetchHandleBase handle = manager.PrefetchResourceSoon(path, scfa::RTypeOf<ThrowingProbe>());

  // A worker preloads it at once; a throw that left the thread ended the process here.
  ASSERT_TRUE(
    WaitFor([&] {
    return manager.IsPrefetched(handle);
  })
  ) << "a preload that threw left the file neither loaded nor failed";
  EXPECT_EQ(gThrowingFactory.preloads - preloadsBefore, 1);

  const moho::PrefetchHandleBase again = manager.PrefetchResourceSoon(path, scfa::RTypeOf<ThrowingProbe>());
  std::future<SRequest> request = Request<ThrowingProbe>(path);
  ASSERT_EQ(request.wait_for(kHang), std::future_status::ready)
    << "the foreground load waited for a preload that had ended";
  const SRequest result = request.get();
  EXPECT_FALSE(result.threw);
  EXPECT_EQ(result.resource, nullptr);
  EXPECT_EQ(gThrowingFactory.loads - loadsBefore, 0) << "the failed preload stands for the file";
  EXPECT_EQ(gThrowingFactory.preloads - preloadsBefore, 1) << "a failed file is not queued again";
}

TEST_F(
  ResourceManagerThrowingLoad,
  APreloadThatThrowsOnThePrefetchThreadFailsTheFile
)
{
  const int activityDelay = moho::res_PrefetcherActivityDelay;
  const int afterDelay = moho::res_AfterPrefetchDelay;
  moho::res_PrefetcherActivityDelay = 0; // the idle prefetcher waits seconds after the last load otherwise
  moho::res_AfterPrefetchDelay = 0;
  const char* const path = "resource-manager-tests/prefetch-thread.probe";
  const int preloadsBefore = gThrowingFactory.preloads;
  moho::ResourceManager& manager = *moho::RES_GetResourceManager();
  const moho::PrefetchHandleBase handle = manager.PrefetchResource(path, scfa::RTypeOf<ThrowingProbe>());

  const bool settled = WaitFor([&] {
    return manager.IsPrefetched(handle);
  });
  moho::res_PrefetcherActivityDelay = activityDelay;
  moho::res_AfterPrefetchDelay = afterDelay;
  ASSERT_TRUE(settled) << "a preload that threw on the prefetch thread left the file neither loaded nor failed";
  EXPECT_EQ(gThrowingFactory.preloads - preloadsBefore, 1);

  std::future<SRequest> request = Request<ThrowingProbe>(path);
  ASSERT_EQ(request.wait_for(kHang), std::future_status::ready);
  EXPECT_EQ(request.get().resource, nullptr);
}

TEST_F(
  ResourceManagerThrowingLoad,
  ADecodeThatThrowsAfterAPreloadFailsAndTheNextRequestReturnsAtOnce
)
{
  const char* const path = "resource-manager-tests/decode.probe";
  moho::ResourceManager& manager = *moho::RES_GetResourceManager();
  const moho::PrefetchHandleBase handle = manager.PrefetchResourceSoon(path, scfa::RTypeOf<DecodeProbe>());
  ASSERT_TRUE(WaitFor([&] {
    return manager.IsPrefetched(handle);
  }));
  EXPECT_EQ(gDecodeFactory.preloads, 1);

  std::future<SRequest> first = Request<DecodeProbe>(path);
  ASSERT_EQ(first.wait_for(kHang), std::future_status::ready);
  EXPECT_TRUE(first.get().threw) << "decoding the preloaded bytes threw, and the caller hears of it";

  std::future<SRequest> second = Request<DecodeProbe>(path);
  ASSERT_EQ(second.wait_for(kHang), std::future_status::ready)
    << "the second request waited for a decode that had ended";
  EXPECT_EQ(second.get().resource, nullptr);
  EXPECT_EQ(gDecodeFactory.decodes, 1);
  EXPECT_EQ(gDecodeFactory.loads, 0) << "the failed decode is kept; the file isn't read again without its bytes";
}
