// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "moho/math/VMatrix4.h"

namespace scfa::gal
{
  using Matrix = moho::VMatrix4;

  namespace Math
  {
    /**
     * Multiplies two matrices through the D3DX matrix-multiply lane and
     * returns `outMatrix`.
     */
    Matrix* mul(Matrix* outMatrix, const Matrix* lhs, const Matrix* rhs);

    /**
     * Computes matrix inverse through D3DX inverse lane and returns
     * `outMatrix`.
     */
    Matrix* invert(Matrix* outMatrix, const Matrix* sourceMatrix);

    /**
     * Builds one translation matrix through the D3DX lane and returns
     * `outMatrix`.
     */
    Matrix* translation(Matrix* outMatrix, float x, float y, float z);

    /**
     * Builds one scale matrix through the D3DX lane and returns `outMatrix`.
     */
    Matrix* scaling(Matrix* outMatrix, float x, float y, float z);

    /**
     * Builds an X-axis rotation matrix through the D3DX lane and returns
     * `outMatrix`.
     */
    Matrix* rotationAxisX(Matrix* outMatrix, float angle);

    /**
     * Builds a Y-axis rotation matrix through the D3DX lane and returns
     * `outMatrix`.
     */
    Matrix* rotationAxisY(Matrix* outMatrix, float angle);

    /**
     * Builds a Z-axis rotation matrix through the D3DX lane and returns
     * `outMatrix`.
     */
    Matrix* rotationAxisZ(Matrix* outMatrix, float angle);

    /**
     * Builds one axis-angle rotation matrix through the D3DX lane and
     * returns `outMatrix`.
     */
    Matrix* rotationAxis(Matrix* outMatrix, const moho::math::Vector3f* axis, float angle);

    /**
     * Builds one quaternion rotation matrix through the D3DX lane and
     * returns `outMatrix`.
     */
    Matrix* rotationQuaternion(Matrix* outMatrix, const moho::math::Quaternionf* rotation);
  } // namespace Math
} // namespace scfa::gal
