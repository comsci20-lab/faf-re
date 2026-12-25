// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "moho/math/AxisAlignedBox3.h"
#include "moho/math/Box3.h"
#include "moho/math/Sphere3.h"
#include "moho/math/Vector3.h"

namespace scfa
{
  class ReadArchive;
  class RRef;
  class SerConstructResult;
  class SerSaveConstructArgsResult;
  class WriteArchive;
} // namespace scfa

namespace moho
{
  class Entity;

  class VTransform;

  /**
   * Common pair-shape collision output. The first 0x08 bytes are not written by
   * these methods in observed call paths.
   */
  struct CollisionResult
  {
    std::uint32_t reserved00;
    Entity* sourceEntity;
    moho::math::Vector3f direction;
    float penetrationDepth;
  };

  /**
   * Segment-shape collision output, `moho::CollisionSegmentResult` in the
   * `Entity::Intersects(lineStart, lineEnd, ...)` mangling. That call stamps
   * the owning source entity into `sourceEntity` on hit.
   */
  struct CollisionSegmentResult
  {
    Entity* sourceEntity;
    moho::math::Vector3f direction;
    moho::math::Vector3f position;
    float distanceFromLineStart;
  };

  /**
   * Common virtual interface for collision primitive instances
   * (`moho::CColPrimitiveBase`).
   *
   * Every one of these ten virtuals is **pure**.
   *
   * The addresses annotated on each method below are the **overrides**, and
   * they come in pairs because the implementer is a template with exactly two
   * instantiations -- `moho::CColPrimitive<moho::math::Box3f>` and
   * `moho::CColPrimitive<moho::math::Sphere3f>`, both deriving from this class
   * with matching 10-slot tables. The first address in each pair is the Box3f
   * instantiation, the second the Sphere3f one.
   *
   * The primitive bodies sit interleaved with the
   * `DColPrimBox`/`DColPrimSphere` reflection code, which is why they live in
   * this folder rather than beside `Entity`.
   */
  class CColPrimitiveBase
  {
  public:
    /**
     * Initializes one collision-primitive base runtime lane.
     */
    CColPrimitiveBase();

    /**
     * Returns the primitive's world-space axis-aligned bounds by value.
     */
    virtual moho::math::AxisAlignedBox3f GetBoundingBox() const = 0;

    /**
     * Returns a typed view to sphere payload for sphere primitive or null for box primitive.
     */
    virtual const moho::math::Sphere3f* GetSphere() const = 0;

    /**
     * Returns a typed view to box payload for box primitive or null for sphere primitive.
     */
    virtual const moho::math::Box3f* GetBox() const = 0;

    /**
     * Applies world transform payload to local primitive state.
     */
    virtual void SetTransform(const VTransform& transform) = 0;

    /**
     * Copies current world-space center into `outCenter` and returns it.
     */
    virtual moho::math::Vector3f* GetCenter(moho::math::Vector3f* outCenter) const = 0;

    /**
     * Copies `*center` into primitive world-space center and returns `center`.
     */
    virtual const moho::math::Vector3f* SetCenter(const moho::math::Vector3f* center) = 0;

    /**
     * Tests segment-vs-shape and fills direction/contact position/travel distance.
     */
    virtual bool CollideLine(
      const moho::math::Vector3f* lineStart,
      const moho::math::Vector3f* lineEnd,
      CollisionSegmentResult* outResult
    ) const = 0;

    /**
     * moho::math::Box3<float> const*, CollisionResult*
     *
     * Tests box-vs-shape overlap and fills penetration direction/depth on hit.
     */
    virtual bool CollideBox(const moho::math::Box3f* box, CollisionResult* outResult) const = 0;

    /**
     * Tests sphere-vs-shape overlap and fills penetration direction/depth on hit.
     */
    virtual bool CollideSphere(const moho::math::Sphere3f* sphere, CollisionResult* outResult) const = 0;

    /**
     * Returns whether point lies inside primitive volume.
     */
    virtual bool PointInShape(const moho::math::Vector3f* point) const = 0;

  protected:
    ~CColPrimitiveBase() = default;
  };

  /**
   * `moho::CColPrimitive<T>`, the implementer of `CColPrimitiveBase`.
   */
  template <class TShape>
  class CColPrimitive;

  /**
   * Box primitive (`moho::CColPrimitive<moho::math::Box3<float>>`).
   */
  template <>
  class CColPrimitive<moho::math::Box3f> final : public CColPrimitiveBase
  {
  public:
    /**
     * Nothing: the construct arguments carry the whole shape.
     * `scfa::SerSaveLoadHelper<CColPrimitive<moho::math::Box3f>>::Deserialize` and `Serialize` are a bare `ret`.
     */
    void MemberDeserialize(
      scfa::ReadArchive*
    )
    {}
    void MemberSerialize(
      scfa::WriteArchive*
    ) const
    {}

    /**
     * Reads the shape and the local centre and builds a primitive from them for an archive load, handed back unowned.
     * Inlined into `SerConstructHelper<CColPrimitive<moho::math::Box3f>>::Construct`.
     */
    static void MemberConstruct(
      scfa::ReadArchive& archive,
      int version,
      const scfa::RRef& ownerRef,
      scfa::SerConstructResult& result
    );

    /**
     * Saves the shape and the local centre through the primitive accessors.
     */
    void MemberSaveConstructArgs(
      scfa::WriteArchive& archive,
      int version,
      const scfa::RRef& ownerRef,
      scfa::SerSaveConstructArgsResult& result
    );

    explicit CColPrimitive(const moho::math::Box3f& localBox);

    [[nodiscard]] moho::math::AxisAlignedBox3f GetBoundingBox() const override;

    [[nodiscard]] const moho::math::Sphere3f* GetSphere() const override;

    [[nodiscard]] const moho::math::Box3f* GetBox() const override;

    void SetTransform(const VTransform& transform) override;

    [[nodiscard]] moho::math::Vector3f* GetCenter(moho::math::Vector3f* outCenter) const override;

    [[nodiscard]] const moho::math::Vector3f* SetCenter(const moho::math::Vector3f* center) override;

    [[nodiscard]] bool CollideLine(
      const moho::math::Vector3f* lineStart,
      const moho::math::Vector3f* lineEnd,
      CollisionSegmentResult* outResult
    ) const override;

    /**
     * Face-axis contacts fill normal/depth; edge-axis contacts keep both zero.
     */
    [[nodiscard]] bool CollideBox(const moho::math::Box3f* box, CollisionResult* outResult) const override;

    [[nodiscard]] bool CollideSphere(const moho::math::Sphere3f* sphere, CollisionResult* outResult) const override;

    [[nodiscard]] bool PointInShape(const moho::math::Vector3f* point) const override;

  public:
    moho::math::Box3f mShape;
    moho::math::Vector3f mLocalCenter;
  };

  /**
   * Sphere primitive (`moho::CColPrimitive<moho::math::Sphere3<float>>`).
   */
  template <>
  class CColPrimitive<moho::math::Sphere3f> final : public CColPrimitiveBase
  {
  public:
    /**
     * Nothing: the construct arguments carry the whole shape.
     * `scfa::SerSaveLoadHelper<CColPrimitive<moho::math::Sphere3f>>::Deserialize` and `Serialize` are a bare `ret`.
     */
    void MemberDeserialize(
      scfa::ReadArchive*
    )
    {}
    void MemberSerialize(
      scfa::WriteArchive*
    ) const
    {}

    /**
     * Reads the shape and the local centre and builds a primitive from them for an archive load, handed back unowned.
     * Inlined into `SerConstructHelper<CColPrimitive<moho::math::Sphere3f>>::Construct`.
     */
    static void MemberConstruct(
      scfa::ReadArchive& archive,
      int version,
      const scfa::RRef& ownerRef,
      scfa::SerConstructResult& result
    );

    /**
     * Saves the shape and the local centre through the primitive accessors.
     */
    void MemberSaveConstructArgs(
      scfa::WriteArchive& archive,
      int version,
      const scfa::RRef& ownerRef,
      scfa::SerSaveConstructArgsResult& result
    );

    CColPrimitive(const moho::math::Vector3f& localCenter, float radius);

    [[nodiscard]] moho::math::AxisAlignedBox3f GetBoundingBox() const override;

    [[nodiscard]] const moho::math::Sphere3f* GetSphere() const override;

    [[nodiscard]] const moho::math::Box3f* GetBox() const override;

    void SetTransform(const VTransform& transform) override;

    [[nodiscard]] moho::math::Vector3f* GetCenter(moho::math::Vector3f* outCenter) const override;

    [[nodiscard]] const moho::math::Vector3f* SetCenter(const moho::math::Vector3f* center) override;

    [[nodiscard]] bool CollideLine(
      const moho::math::Vector3f* lineStart,
      const moho::math::Vector3f* lineEnd,
      CollisionSegmentResult* outResult
    ) const override;

    [[nodiscard]] bool CollideBox(const moho::math::Box3f* box, CollisionResult* outResult) const override;

    [[nodiscard]] bool CollideSphere(const moho::math::Sphere3f* sphere, CollisionResult* outResult) const override;

    [[nodiscard]] bool PointInShape(const moho::math::Vector3f* point) const override;

  public:
    moho::math::Sphere3f mShape;
    moho::math::Vector3f mLocalCenter;
  };

} // namespace moho
