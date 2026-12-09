// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. No license is granted; see LEGAL.md.
#pragma once

#include <memory>

namespace gpg::gal
{
  class DepthStencilTarget;
}

namespace moho
{
  class ID3DDepthStencil
  {
  public:
    using SurfaceHandle = std::shared_ptr<gpg::gal::DepthStencilTarget>;

    /**
     * Address: 0x0043F090 (FUN_0043F090, sub_43F090)
     *
     * What it does:
     * Initializes the base interface vftable lane for derived depth stencils.
     */
    ID3DDepthStencil();

    /**
     * Address: 0x0043CCC0 (FUN_0043CCC0, sub_43CCC0)
     *
     * What it does:
     * Resets base vftable state and owns the deleting-destructor entrypoint.
     */
    virtual ~ID3DDepthStencil();

    /**
     * Address: 0x00A82547 (_purecall slot)
     *
     * What it does:
     * Virtual release contract implemented by concrete depth-stencil wrappers.
     */
    virtual void Destroy() = 0;

    /**
     * Address: 0x00A82547 (_purecall slot)
     *
     * What it does:
     * Copies one concrete depth-stencil surface handle into caller storage.
     */
    virtual SurfaceHandle& GetSurface(SurfaceHandle& outSurface) = 0;
  };

  SCFA_LAYOUT_ASSERT(sizeof(ID3DDepthStencil) == 0x04, "ID3DDepthStencil size must be 0x04");
} // namespace moho
