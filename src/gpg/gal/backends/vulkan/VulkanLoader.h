// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. No license is granted; see LEGAL.md.
#pragma once

// FAF addition, not in the shipped binary.
//
// The Vulkan entry points the Vulkan gal backend uses, loaded at run time
// from vulkan-1.dll (installed with the GPU driver), so the executable links
// no Vulkan import library and starts where there is none.

#ifndef VK_NO_PROTOTYPES
#define VK_NO_PROTOTYPES
#endif
#include <vulkan/vulkan.h>

#include <Windows.h>

// Exported by the loader; resolved first.
#define SCFA_VK_GLOBAL_FUNCTIONS(X)                                                                                    \
  X(vkCreateInstance)                                                                                                  \
  X(vkEnumerateInstanceExtensionProperties)                                                                            \
  X(vkEnumerateInstanceLayerProperties)                                                                                \
  X(vkEnumerateInstanceVersion)

#define SCFA_VK_INSTANCE_FUNCTIONS(X)                                                                                  \
  X(vkDestroyInstance)                                                                                                 \
  X(vkEnumeratePhysicalDevices)                                                                                        \
  X(vkGetPhysicalDeviceProperties)                                                                                     \
  X(vkGetPhysicalDeviceProperties2)                                                                                    \
  X(vkGetPhysicalDeviceFeatures2)                                                                                      \
  X(vkGetPhysicalDeviceQueueFamilyProperties)                                                                          \
  X(vkGetPhysicalDeviceMemoryProperties)                                                                               \
  X(vkGetPhysicalDeviceMemoryProperties2)                                                                              \
  X(vkGetPhysicalDeviceFormatProperties)                                                                               \
  X(vkEnumerateDeviceExtensionProperties)                                                                              \
  X(vkCreateDevice)                                                                                                    \
  X(vkGetDeviceProcAddr)                                                                                               \
  X(vkDestroySurfaceKHR)                                                                                               \
  X(vkGetPhysicalDeviceSurfaceSupportKHR)                                                                              \
  X(vkGetPhysicalDeviceSurfaceCapabilitiesKHR)                                                                         \
  X(vkGetPhysicalDeviceSurfaceFormatsKHR)                                                                              \
  X(vkGetPhysicalDeviceSurfacePresentModesKHR)

// The debug-utils messenger is optional (only with /vulkandebug).
#define SCFA_VK_DEBUG_FUNCTIONS(X)                                                                                     \
  X(vkCreateDebugUtilsMessengerEXT)                                                                                    \
  X(vkDestroyDebugUtilsMessengerEXT)

#define SCFA_VK_DEVICE_FUNCTIONS(X)                                                                                    \
  X(vkDestroyDevice)                                                                                                   \
  X(vkGetDeviceQueue)                                                                                                  \
  X(vkDeviceWaitIdle)                                                                                                  \
  X(vkQueueSubmit2)                                                                                                    \
  X(vkQueueWaitIdle)                                                                                                   \
  X(vkCreateSwapchainKHR)                                                                                              \
  X(vkDestroySwapchainKHR)                                                                                             \
  X(vkGetSwapchainImagesKHR)                                                                                           \
  X(vkAcquireNextImageKHR)                                                                                             \
  X(vkQueuePresentKHR)                                                                                                 \
  X(vkCreateCommandPool)                                                                                               \
  X(vkDestroyCommandPool)                                                                                              \
  X(vkResetCommandPool)                                                                                                \
  X(vkAllocateCommandBuffers)                                                                                          \
  X(vkBeginCommandBuffer)                                                                                              \
  X(vkEndCommandBuffer)                                                                                                \
  X(vkCreateFence)                                                                                                     \
  X(vkDestroyFence)                                                                                                    \
  X(vkWaitForFences)                                                                                                   \
  X(vkResetFences)                                                                                                     \
  X(vkGetFenceStatus)                                                                                                  \
  X(vkCreateSemaphore)                                                                                                 \
  X(vkWaitSemaphores)                                                                                                  \
  X(vkGetSemaphoreCounterValue)                                                                                        \
  X(vkDestroySemaphore)                                                                                                \
  X(vkAllocateMemory)                                                                                                  \
  X(vkFreeMemory)                                                                                                      \
  X(vkMapMemory)                                                                                                       \
  X(vkUnmapMemory)                                                                                                     \
  X(vkCreateBuffer)                                                                                                    \
  X(vkDestroyBuffer)                                                                                                   \
  X(vkGetBufferMemoryRequirements)                                                                                     \
  X(vkBindBufferMemory)                                                                                                \
  X(vkCreateImage)                                                                                                     \
  X(vkDestroyImage)                                                                                                    \
  X(vkGetImageMemoryRequirements)                                                                                      \
  X(vkBindImageMemory)                                                                                                 \
  X(vkCreateImageView)                                                                                                 \
  X(vkDestroyImageView)                                                                                                \
  X(vkCreateSampler)                                                                                                   \
  X(vkDestroySampler)                                                                                                  \
  X(vkCreateShaderModule)                                                                                              \
  X(vkDestroyShaderModule)                                                                                             \
  X(vkCreateDescriptorSetLayout)                                                                                       \
  X(vkDestroyDescriptorSetLayout)                                                                                      \
  X(vkCreatePipelineLayout)                                                                                            \
  X(vkDestroyPipelineLayout)                                                                                           \
  X(vkCreateGraphicsPipelines)                                                                                         \
  X(vkDestroyPipeline)                                                                                                 \
  X(vkCreatePipelineCache)                                                                                             \
  X(vkDestroyPipelineCache)                                                                                            \
  X(vkGetPipelineCacheData)                                                                                            \
  X(vkCreateDescriptorPool)                                                                                            \
  X(vkDestroyDescriptorPool)                                                                                           \
  X(vkResetDescriptorPool)                                                                                             \
  X(vkAllocateDescriptorSets)                                                                                          \
  X(vkUpdateDescriptorSets)                                                                                            \
  X(vkCmdPipelineBarrier2)                                                                                             \
  X(vkCmdBeginRendering)                                                                                               \
  X(vkCmdEndRendering)                                                                                                 \
  X(vkCmdBindPipeline)                                                                                                 \
  X(vkCmdBindDescriptorSets)                                                                                           \
  X(vkCmdBindVertexBuffers)                                                                                            \
  X(vkCmdBindIndexBuffer)                                                                                              \
  X(vkCmdSetViewport)                                                                                                  \
  X(vkCmdSetScissor)                                                                                                   \
  X(vkCmdSetBlendConstants)                                                                                            \
  X(vkCmdSetStencilReference)                                                                                          \
  X(vkCmdDraw)                                                                                                         \
  X(vkCmdDrawIndexed)                                                                                                  \
  X(vkCmdClearAttachments)                                                                                             \
  X(vkCmdCopyBuffer)                                                                                                   \
  X(vkCmdCopyBufferToImage)                                                                                            \
  X(vkCmdCopyImageToBuffer)                                                                                            \
  X(vkCmdCopyImage)                                                                                                    \
  X(vkCmdBlitImage)                                                                                                    \
  X(vkCreateComputePipelines)                                                                                          \
  X(vkCmdDispatch)                                                                                                     \
  X(vkCmdDrawIndirect)                                                                                                 \
  X(vkCreateQueryPool)                                                                                                 \
  X(vkDestroyQueryPool)                                                                                                \
  X(vkCmdResetQueryPool)                                                                                               \
  X(vkCmdWriteTimestamp2)                                                                                              \
  X(vkGetQueryPoolResults)

// Engine addition (ren_RayTracedShadows): loaded only on a device made with the ray query extensions.
#define SCFA_VK_RAY_FUNCTIONS(X)                                                                                       \
  X(vkCreateAccelerationStructureKHR)                                                                                  \
  X(vkDestroyAccelerationStructureKHR)                                                                                 \
  X(vkGetAccelerationStructureBuildSizesKHR)                                                                           \
  X(vkCmdBuildAccelerationStructuresKHR)                                                                               \
  X(vkGetAccelerationStructureDeviceAddressKHR)                                                                        \
  X(vkGetBufferDeviceAddress)                                                                                          \
  X(vkFreeDescriptorSets)

namespace gpg::gal::vulkan
{
  /** The loaded entry points. One instance per process (the backend is a singleton). */
  struct Functions
  {
    HMODULE module = nullptr;
    PFN_vkGetInstanceProcAddr vkGetInstanceProcAddr = nullptr;
#define SCFA_VK_DECLARE(name) PFN_##name name = nullptr;
    SCFA_VK_GLOBAL_FUNCTIONS(
      SCFA_VK_DECLARE
    )
    SCFA_VK_INSTANCE_FUNCTIONS(
      SCFA_VK_DECLARE
    )
    SCFA_VK_DEBUG_FUNCTIONS(
      SCFA_VK_DECLARE
    )
    SCFA_VK_DEVICE_FUNCTIONS(
      SCFA_VK_DECLARE
    )
    SCFA_VK_RAY_FUNCTIONS(
      SCFA_VK_DECLARE
    )
#undef SCFA_VK_DECLARE

    /** Loads vulkan-1.dll and the global functions; false when there is no Vulkan. */
    [[nodiscard]] bool LoadGlobal();
    /** False when a required instance function is missing. */
    [[nodiscard]] bool LoadInstance(VkInstance instance);
    /** False when a required device function is missing (Vulkan 1.3 core). */
    [[nodiscard]] bool LoadDevice(VkDevice device);
    /** Engine addition (ren_RayTracedShadows): false when a ray function is missing. */
    [[nodiscard]] bool LoadRay(VkDevice device);
    void Unload() noexcept;
  };

  /** The process's Vulkan functions. */
  [[nodiscard]] Functions& Vk();
} // namespace gpg::gal::vulkan
