/*
 * Copyright 2016 Józef Kucia for CodeWeavers
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin St, Fifth Floor, Boston, MA 02110-1301, USA
 */

#ifndef __VKD3D_H
#define __VKD3D_H

#include <vkd3d_types.h>

#ifndef VKD3D_NO_WIN32_TYPES
# define COBJMACROS
# include <vkd3d_windows.h>

# define WIDL_C_INLINE_WRAPPERS

# ifdef __MINGW32__
/* Workaround for MinGW-tools WIDL when using inline wrappers.
 * FORCEINLINE is extern which conflicts. It is okay to override it here.
 * All relevant system headers have been included. */
#  undef FORCEINLINE
#  define FORCEINLINE inline
# endif

# include <vkd3d_d3d12.h>
# include <vkd3d_core_interface.h>
# undef WIDL_C_INLINE_WRAPPERS
#endif  /* VKD3D_NO_WIN32_TYPES */

#ifndef VKD3D_NO_VULKAN_H
# ifdef _WIN32
#  define VK_USE_PLATFORM_WIN32_KHR
# endif
# include <vulkan/vulkan.h>
# include "private/vulkan_private_extensions.h"
#endif  /* VKD3D_NO_VULKAN_H */

#include <stdbool.h>

#define VKD3D_MIN_API_VERSION VK_API_VERSION_1_3
#define VKD3D_MAX_API_VERSION VK_API_VERSION_1_3

#ifdef __cplusplus
extern "C" {
#endif  /* __cplusplus */

struct vkd3d_instance;

struct vkd3d_instance_create_info
{
    /* If set to NULL, libvkd3d loads libvulkan. */
    PFN_vkGetInstanceProcAddr pfn_vkGetInstanceProcAddr;

    const char * const *instance_extensions;
    uint32_t instance_extension_count;

    const char * const *optional_instance_extensions;
    uint32_t optional_instance_extension_count;
};

struct vkd3d_device_create_info
{
    D3D_FEATURE_LEVEL minimum_feature_level;

    struct vkd3d_instance *instance;
    const struct vkd3d_instance_create_info *instance_create_info;

    VkPhysicalDevice vk_physical_device;

    const char * const *device_extensions;
    uint32_t device_extension_count;

    const char * const *optional_device_extensions;
    uint32_t optional_device_extension_count;

    IUnknown *parent;
    LUID adapter_luid;

    D3D12_DEVICE_FACTORY_FLAGS device_factory_flags;
    bool independent;
};

struct vkd3d_image_resource_create_info
{
    VkImage vk_image;
    D3D12_RESOURCE_DESC desc;
    unsigned int flags;
    D3D12_RESOURCE_STATES present_state;
};

HRESULT vkd3d_create_instance(const struct vkd3d_instance_create_info *create_info,
        struct vkd3d_instance **instance);
ULONG vkd3d_instance_decref(struct vkd3d_instance *instance);
VkInstance vkd3d_instance_get_vk_instance(struct vkd3d_instance *instance);
ULONG vkd3d_instance_incref(struct vkd3d_instance *instance);

HRESULT vkd3d_create_device(const struct vkd3d_device_create_info *create_info,
        REFIID iid, void **device);
IUnknown *vkd3d_get_device_parent(ID3D12Device *device);
VkDevice vkd3d_get_vk_device(ID3D12Device *device);
VkPhysicalDevice vkd3d_get_vk_physical_device(ID3D12Device *device);
struct vkd3d_instance *vkd3d_instance_from_device(ID3D12Device *device);

uint32_t vkd3d_get_vk_queue_family_index(ID3D12CommandQueue *queue);
uint32_t vkd3d_get_vk_queue_index(ID3D12CommandQueue *queue);
uint32_t vkd3d_get_vk_queue_flags(ID3D12CommandQueue *queue);
VkQueue vkd3d_acquire_vk_queue(ID3D12CommandQueue *queue);
void vkd3d_release_vk_queue(ID3D12CommandQueue *queue);
VkQueue vkd3d_lock_vk_queue(ID3D12CommandQueue *queue);
void vkd3d_unlock_vk_queue(ID3D12CommandQueue *queue);
void vkd3d_enqueue_initial_transition(ID3D12CommandQueue *queue, ID3D12Resource *resource);

ULONG vkd3d_resource_decref(ID3D12Resource *resource);
ULONG vkd3d_resource_incref(ID3D12Resource *resource);

/* A buffer heap over pages mapped at `address`, imported as the dma-buf `fd`
 * (which the caller keeps). */
/* The embedder's cap on device-local memory: a table of callbacks, kept by pointer. */
void vkd3d_set_vram_gate(const void *gate);

void vkd3d_set_lifecycle_gates(const void *gates);

/* Releases every submission thread of `device` blocked in a wait for a fence
 * value nothing has been submitted to signal, and makes later such waits
 * return at once: the wait is dropped, which on a device being torn down or
 * removed is the same as it never having been satisfiable. */
void vkd3d_abandon_waits(ID3D12Device *device);

HRESULT vkd3d_open_heap_from_dmabuf(ID3D12Device *device, void *address, int fd, UINT64 size,
        REFIID iid, void **heap);

HRESULT vkd3d_create_exported_heap(ID3D12Device *device, const D3D12_HEAP_DESC *desc, int *fd,
        REFIID iid, void **heap);

/* A shared committed texture's memory as an OPAQUE_FD (the caller owns `fd`),
 * and the image it was made as: the image's pNext and pQueueFamilyIndices are
 * null, and the arrays here stand in for the view format list and the queue
 * families. */
#define VKD3D_IMAGE_EXPORT_MAX_VIEW_FORMATS 16
#define VKD3D_IMAGE_EXPORT_MAX_QUEUE_FAMILIES 8
struct vkd3d_image_export
{
    int fd;
    uint32_t memory_type;
    UINT64 size;
    VkImageCreateInfo image;
    uint32_t view_format_count;
    VkFormat view_formats[VKD3D_IMAGE_EXPORT_MAX_VIEW_FORMATS];
    uint32_t queue_family_count;
    uint32_t queue_families[VKD3D_IMAGE_EXPORT_MAX_QUEUE_FAMILIES];
};
HRESULT vkd3d_export_image(ID3D12Resource *resource, struct vkd3d_image_export *export);

/* A shared fence's timeline semaphore as an OPAQUE_FD the caller owns: its
 * values are the fence's own. */
HRESULT vkd3d_export_fence(ID3D12Fence *fence, int *fd);

/* The address of a table that maps application GPU virtual addresses in
 * ExecuteIndirect argument buffers to device addresses, or 0 for none:
 * u32 count, u32 pad, then count ranges of {u64 application address,
 * u64 bytes, u64 device address} sorted by application address. An address
 * outside every range binds what a null view of its kind binds. */
HRESULT vkd3d_set_indirect_va_table(ID3D12GraphicsCommandList *list, UINT64 table_va);

/* For tests: the raw VA root descriptors a draw (or, with compute, a
 * dispatch) recorded now would bind, in root parameter order, and the device
 * ranges a null or never set one binds instead of address 0. */
UINT vkd3d_get_root_descriptor_vas(ID3D12GraphicsCommandList *list, BOOL compute, UINT64 *vas, UINT capacity);
HRESULT vkd3d_get_null_root_descriptor_vas(ID3D12Device *device, UINT64 *read_va, UINT64 *write_va);

/* For tests: whether the device binds descriptors through VK_EXT_descriptor_heap. */
BOOL vkd3d_uses_descriptor_heap(ID3D12Device *device);

/* For tests: the root CBVs, by raw VA root descriptor index, of each pipeline
 * the state built to read them through the copies of their addresses that
 * ExecuteIndirect sequences keep, and how many such pipelines it built. */
UINT vkd3d_get_indirect_root_cbv_masks(ID3D12PipelineState *state, UINT64 *masks, UINT capacity);

/* For tests: the shader bytecode a graphics pipeline state holds, one pointer
 * for each stage holding any, and how many stages hold any. */
UINT vkd3d_get_pipeline_bytecode(ID3D12PipelineState *state, const void **bytecode, UINT capacity);

HRESULT vkd3d_serialize_root_signature(const D3D12_ROOT_SIGNATURE_DESC *desc,
        D3D_ROOT_SIGNATURE_VERSION version, ID3DBlob **blob, ID3DBlob **error_blob);
HRESULT vkd3d_create_root_signature_deserializer(const void *data, SIZE_T data_size,
        REFIID iid, void **deserializer);

VkFormat vkd3d_get_vk_format(DXGI_FORMAT format);

DXGI_FORMAT vkd3d_get_dxgi_format(VkFormat format);

HRESULT vkd3d_serialize_versioned_root_signature(const D3D12_VERSIONED_ROOT_SIGNATURE_DESC *desc,
        ID3DBlob **blob, ID3DBlob **error_blob);
HRESULT vkd3d_create_versioned_root_signature_deserializer(const void *data, SIZE_T data_size,
        REFIID iid, void **deserializer);
HRESULT vkd3d_create_versioned_root_signature_deserializer_for_subobject(const void *data, SIZE_T data_size,
        LPCWSTR subobject_name, REFIID iid, void **deserializer);

#ifdef __cplusplus
}
#endif  /* __cplusplus */

#endif  /* __VKD3D_H */
