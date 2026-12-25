// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/sim/SimPrivate.h"

/**
 * Initializes all debug-geometry/text/decal buffers to empty.
 */
CDebugCanvas::CDebugCanvas()
  : lines()
  , worldText()
  , screenText()
  , decals()
{}

void CDebugCanvas::DebugDrawLine(
  const SDebugLine& line
)
{
  lines.push_back(line);
}

/**
 * Builds one world-space text entry from position/text/style/depth lanes
 * and appends it to the debug world-text buffer.
 */
void CDebugCanvas::AddText(
  const moho::math::Vector3f& position,
  const char* const text,
  const std::int32_t style,
  const std::uint32_t depth
)
{
  SDebugWorldText entry{};
  entry.position = position;
  entry.text.assign_owned(text != nullptr ? text : "");
  entry.style = style;
  entry.depth = depth;
  AddWorldText(entry);
}

void CDebugCanvas::AddWorldText(
  const SDebugWorldText& text
)
{
  worldText.push_back(text);
}

void CDebugCanvas::AddWireCircle(
  const moho::math::Vector3f& normal,
  const moho::math::Vector3f& center,
  const float radius,
  const std::uint32_t depth,
  const std::uint32_t precision
)
{
  moho::math::Quaternionf orientation{};
  QuatCrossAdd(&orientation, {0.0f, 0.0f, 1.0f}, normal, {1.0f, 0.0f, 0.0f});

  moho::math::Vector3f axis2Input{0.0f, radius, 0.0f};
  moho::math::Vector3f axis2{};
  MultQuadVec(&axis2, &axis2Input, &orientation);

  moho::math::Vector3f axis1Input{radius, 0.0f, 0.0f};
  moho::math::Vector3f axis1{};
  MultQuadVec(&axis1, &axis1Input, &orientation);

  AddWireOval(center, axis1, axis2, depth, precision);
}

void CDebugCanvas::AddLine(
  const moho::math::Vector3f& p0,
  const moho::math::Vector3f& p1,
  const std::uint32_t depth
)
{
  SDebugLine line{};
  line.p0 = p0;
  line.p1 = p1;
  line.depth0 = static_cast<std::int32_t>(depth);
  line.depth1 = static_cast<std::int32_t>(depth);
  DebugDrawLine(line);
}

void CDebugCanvas::AddContouredLine(
  const moho::math::Vector2f& p0,
  const moho::math::Vector2f& p1,
  const std::uint32_t depth,
  const CHeightField& heightField
)
{
  const float stepX = (p0.x - p1.x) * 0.1f;
  const float stepZ = (p0.y - p1.y) * 0.1f;

  float prevX = p1.x;
  float prevZ = p1.y;
  float prevY = heightField.GetElevation(p1.x, p1.y);

  for (int i = 0; i < 10; ++i) {
    const float nextX = prevX + stepX;
    const float nextZ = prevZ + stepZ;

    if (static_cast<int>(nextX) > (heightField.width - 1)) {
      break;
    }
    if (static_cast<int>(nextZ) > (heightField.height - 1)) {
      break;
    }

    const float nextY = heightField.GetElevation(nextX, nextZ);
    AddLine({prevX, prevY, prevZ}, {nextX, nextY, nextZ}, depth);

    prevX = nextX;
    prevY = nextY;
    prevZ = nextZ;
  }
}

void CDebugCanvas::AddWireOval(
  const moho::math::Vector3f& center,
  const moho::math::Vector3f& axis1,
  const moho::math::Vector3f& axis2,
  const std::uint32_t depth,
  const std::uint32_t precision
)
{
  constexpr float kTwoPi = 6.2831855f;

  float prevX = center.x + axis1.x;
  float prevY = center.y + axis1.y;
  float prevZ = center.z + axis1.z;

  for (std::uint32_t i = 1; i <= precision; ++i) {
    const float angle = (static_cast<float>(i) * kTwoPi) / static_cast<float>(precision);
    const float sinAngle = static_cast<float>(fa::sin(angle));
    const float cosAngle = static_cast<float>(fa::cos(angle));

    const float nextX = center.x + (axis1.x * cosAngle) + (axis2.x * sinAngle);
    const float nextY = center.y + (axis1.y * cosAngle) + (axis2.y * sinAngle);
    const float nextZ = center.z + (axis1.z * cosAngle) + (axis2.z * sinAngle);

    AddLine({prevX, prevY, prevZ}, {nextX, nextY, nextZ}, depth);

    prevX = nextX;
    prevY = nextY;
    prevZ = nextZ;
  }
}

void CDebugCanvas::AddWireSphere(
  const moho::math::Vector3f& center,
  const moho::math::Vector3f& upAxis,
  const float radius,
  const std::uint32_t depth,
  const int unused0,
  const int unused1,
  const int unused2
)
{
  (void)unused0;
  (void)unused1;
  (void)unused2;

  moho::math::Quaternionf orientation{};
  QuatCrossAdd(&orientation, {0.0f, 0.0f, 1.0f}, upAxis, {1.0f, 0.0f, 0.0f});

  moho::math::Vector3f basisX{};
  const moho::math::Vector3f unitX{1.0f, 0.0f, 0.0f};
  MultQuadVec(&basisX, &unitX, &orientation);

  moho::math::Vector3f basisY{};
  const moho::math::Vector3f unitY{0.0f, 1.0f, 0.0f};
  MultQuadVec(&basisY, &unitY, &orientation);

  constexpr float kPiOver4 = 0.78539819f;
  for (int i = 0; i < 4; ++i) {
    const float angle = static_cast<float>(i) * kPiOver4;
    const float sinAngle = static_cast<float>(fa::sin(angle));
    const float cosAngle = static_cast<float>(fa::cos(angle));

    const moho::math::Vector3f dir{
      (basisX.x * cosAngle) + (basisY.x * sinAngle),
      (basisX.y * cosAngle) + (basisY.y * sinAngle),
      (basisX.z * cosAngle) + (basisY.z * sinAngle),
    };

    AddWireCircle(dir, center, radius, depth, 0x18u);
  }

  for (int i = 1; i <= 3; ++i) {
    const float angle = static_cast<float>(i) * kPiOver4;
    const float centerScale = static_cast<float>(fa::cos(angle)) * radius;
    const moho::math::Vector3f ringCenter{
      center.x + (upAxis.x * centerScale),
      center.y + (upAxis.y * centerScale),
      center.z + (upAxis.z * centerScale),
    };
    const float ringRadius = radius * static_cast<float>(fa::sin(angle));

    AddWireCircle(upAxis, ringCenter, ringRadius, depth, 0x18u);
  }
}

void CDebugCanvas::AddWireCoords(
  const moho::math::Vector3f& origin,
  const moho::math::Quaternionf& orientation,
  const float axisLength
)
{
  moho::math::Vector3f rotatedAxis{};

  moho::math::Vector3f axisX{axisLength, 0.0f, 0.0f};
  MultQuadVec(&rotatedAxis, &axisX, &orientation);
  AddLine(
    origin,
    {origin.x + rotatedAxis.x, origin.y + rotatedAxis.y, origin.z + rotatedAxis.z},
    static_cast<std::uint32_t>(0xFFFF0000u)
  );

  moho::math::Vector3f axisY{0.0f, axisLength, 0.0f};
  MultQuadVec(&rotatedAxis, &axisY, &orientation);
  AddLine(
    origin,
    {origin.x + rotatedAxis.x, origin.y + rotatedAxis.y, origin.z + rotatedAxis.z},
    static_cast<std::uint32_t>(0xFF00FF00u)
  );

  moho::math::Vector3f axisZ{0.0f, 0.0f, axisLength};
  MultQuadVec(&rotatedAxis, &axisZ, &orientation);
  AddLine(
    origin,
    {origin.x + rotatedAxis.x, origin.y + rotatedAxis.y, origin.z + rotatedAxis.z},
    static_cast<std::uint32_t>(0xFF0000FFu)
  );
}

void CDebugCanvas::AddWireCoords(
  const VTransform& transform,
  const float axisLength
)
{
  (void)axisLength;
  AddWireCoords(transform.pos_, transform.orient_, 1.0f);
}

void CDebugCanvas::AddWireBox(
  const moho::math::Box3f& box,
  const std::uint32_t depth
)
{
  const moho::math::Vector3f center{box.Center[0], box.Center[1], box.Center[2]};
  const moho::math::Vector3f axis0{box.Axis[0][0], box.Axis[0][1], box.Axis[0][2]};
  const moho::math::Vector3f axis1{box.Axis[1][0], box.Axis[1][1], box.Axis[1][2]};
  const moho::math::Vector3f axis2{box.Axis[2][0], box.Axis[2][1], box.Axis[2][2]};

  const moho::math::Vector3f e0 = axis0 * box.Extent[0];
  const moho::math::Vector3f e1 = axis1 * box.Extent[1];
  const moho::math::Vector3f e2 = axis2 * box.Extent[2];

  const moho::math::Vector3f c000 = center - e0 - e1 - e2;
  const moho::math::Vector3f c001 = center - e0 - e1 + e2;
  const moho::math::Vector3f c010 = center - e0 + e1 - e2;
  const moho::math::Vector3f c011 = center - e0 + e1 + e2;
  const moho::math::Vector3f c100 = center + e0 - e1 - e2;
  const moho::math::Vector3f c101 = center + e0 - e1 + e2;
  const moho::math::Vector3f c110 = center + e0 + e1 - e2;
  const moho::math::Vector3f c111 = center + e0 + e1 + e2;

  AddLine(c000, c001, depth);
  AddLine(c001, c011, depth);
  AddLine(c011, c010, depth);
  AddLine(c010, c000, depth);

  AddLine(c100, c101, depth);
  AddLine(c101, c111, depth);
  AddLine(c111, c110, depth);
  AddLine(c110, c100, depth);

  AddLine(c000, c100, depth);
  AddLine(c001, c101, depth);
  AddLine(c011, c111, depth);
  AddLine(c010, c110, depth);
}

void CDebugCanvas::AddParabolaClosedForm(
  const moho::math::Vector3f& endPoint,
  const moho::math::Vector3f& startPoint,
  const float angle,
  const float speed,
  const float gravity
)
{
  const float dx = endPoint.x - startPoint.x;
  const float dz = endPoint.z - startPoint.z;

  moho::math::Vector3f direction{dx, 0.0f, dz};
  const float horizontalSpeed = static_cast<float>(fa::cos(angle)) * speed;
  const float totalTime = std::sqrt((dx * dx) + (dz * dz)) / horizontalSpeed;
  moho::math::Vector3f::Normalize(&direction);

  const float launchVertical = static_cast<float>(fa::sin(angle)) * speed;
  const float halfGravity = gravity * 0.5f;

  float previousX = startPoint.x;
  float previousY = startPoint.y;
  float previousZ = startPoint.z;
  float t = 0.1f;

  if (totalTime >= 0.1f) {
    while (true) {
      const float yOffset = ((t * halfGravity) + launchVertical) * t;
      const float horizontalDistance = t * horizontalSpeed;

      const float nextX = startPoint.x + (horizontalDistance * direction.x);
      const float nextY = startPoint.y + (horizontalDistance * direction.y) + yOffset;
      const float nextZ = startPoint.z + (horizontalDistance * direction.z);

      AddLine({previousX, previousY, previousZ}, {nextX, nextY, nextZ}, static_cast<std::uint32_t>(0xFFFFFFFFu));

      const float nextT = t + 0.1f;
      previousX = nextX;
      previousY = nextY;
      previousZ = nextZ;
      t = nextT;

      if (totalTime < nextT) {
        break;
      }
    }
  }
}

void CDebugCanvas::AddParabolaStepped(
  const moho::math::Vector3f& velocityStep,
  const moho::math::Vector3f& startPoint,
  const moho::math::Vector3f& endPoint,
  const moho::math::Vector3f& accelerationStep
)
{
  moho::math::Vector3f stepVelocity = velocityStep;

  const float horizontalDistance = std::sqrt(
    ((endPoint.z - startPoint.z) * (endPoint.z - startPoint.z)) +
    ((endPoint.x - startPoint.x) * (endPoint.x - startPoint.x))
  );
  const float horizontalStepLength = std::sqrt((stepVelocity.z * stepVelocity.z) + (stepVelocity.x * stepVelocity.x));
  if (horizontalStepLength <= 0.0f) {
    return;
  }

  const float steps = horizontalDistance / horizontalStepLength;
  if (steps < 1.0f) {
    return;
  }

  float currentX = startPoint.x;
  float currentY = startPoint.y;
  float currentZ = startPoint.z;

  int stepIndex = 1;
  while (true) {
    const float previousVelocityX = stepVelocity.x;
    const float previousVelocityY = stepVelocity.y;
    const float previousVelocityZ = stepVelocity.z;

    stepVelocity.x += accelerationStep.x;
    stepVelocity.y += accelerationStep.y;
    stepVelocity.z += accelerationStep.z;

    const float nextX = currentX + ((previousVelocityX + stepVelocity.x) * 0.5f);
    const float nextY = currentY + ((previousVelocityY + stepVelocity.y) * 0.5f);
    const float nextZ = currentZ + ((previousVelocityZ + stepVelocity.z) * 0.5f);

    SDebugLine line{};
    line.p0 = {currentX, currentY, currentZ};
    line.p1 = {nextX, nextY, nextZ};
    line.depth0 = static_cast<std::int32_t>(0xFF00FFFFu);
    line.depth1 = static_cast<std::int32_t>(0xFF00FFFFu);
    DebugDrawLine(line);

    currentX = nextX;
    currentY = nextY;
    currentZ = nextZ;
    ++stepIndex;
    if (steps < static_cast<float>(stepIndex)) {
      break;
    }
  }
}

void CDebugCanvas::Clear()
{
  lines.clear();
  screenText.clear();
  worldText.clear();
  decals.clear();
}

/**
 * Releases all debug line/text/decal vector storage lanes.
 */
CDebugCanvas::~CDebugCanvas() = default;
