/********************************************************************************
    Copyright 2024-2026 The Sokatoa Project Authors

    Licensed under the Apache License, Version 2.0 (the "License");
    you may not use this file except in compliance with the License.
    You may obtain a copy of the License at

        https://www.apache.org/licenses/LICENSE-2.0

    Unless required by applicable law or agreed to in writing, software
    distributed under the License is distributed on an "AS IS" BASIS,
    WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
    See the License for the specific language governing permissions and
    limitations under the License.
********************************************************************************/

/*
** This file is generated from the Khronos Vulkan XML API Registry.
**
*/

#include "vulkan/vulkan.h"
#include "vk_video/vulkan_video_codec_h264std.h"
#include "vk_video/vulkan_video_codec_h264std_decode.h"
#include "vk_video/vulkan_video_codec_h264std_encode.h"
#include "vk_video/vulkan_video_codec_h265std.h"
#include "vk_video/vulkan_video_codec_h265std_decode.h"
#include "vk_video/vulkan_video_codec_h265std_encode.h"
#include "vk_video/vulkan_video_codecs_common.h"

#include "decode/vulkan_sqlite_consumer_ext.h"

GFXRECON_BEGIN_NAMESPACE(gfxrecon)
GFXRECON_BEGIN_NAMESPACE(decode)

void VulkanSqliteConsumerExt::ProcessVkPhysicalDeviceFeatures(
    VkPhysicalDeviceFeatures* deviceFeatures, std::vector<std::string_view>& enabledFeatureNames
)
{
    // clang-format off
    if(deviceFeatures->robustBufferAccess) { enabledFeatureNames.emplace_back("robustBufferAccess"); }
    if(deviceFeatures->fullDrawIndexUint32) { enabledFeatureNames.emplace_back("fullDrawIndexUint32"); }
    if(deviceFeatures->imageCubeArray) { enabledFeatureNames.emplace_back("imageCubeArray"); }
    if(deviceFeatures->independentBlend) { enabledFeatureNames.emplace_back("independentBlend"); }
    if(deviceFeatures->geometryShader) { enabledFeatureNames.emplace_back("geometryShader"); }
    if(deviceFeatures->tessellationShader) { enabledFeatureNames.emplace_back("tessellationShader"); }
    if(deviceFeatures->sampleRateShading) { enabledFeatureNames.emplace_back("sampleRateShading"); }
    if(deviceFeatures->dualSrcBlend) { enabledFeatureNames.emplace_back("dualSrcBlend"); }
    if(deviceFeatures->logicOp) { enabledFeatureNames.emplace_back("logicOp"); }
    if(deviceFeatures->multiDrawIndirect) { enabledFeatureNames.emplace_back("multiDrawIndirect"); }
    if(deviceFeatures->drawIndirectFirstInstance) { enabledFeatureNames.emplace_back("drawIndirectFirstInstance"); }
    if(deviceFeatures->depthClamp) { enabledFeatureNames.emplace_back("depthClamp"); }
    if(deviceFeatures->depthBiasClamp) { enabledFeatureNames.emplace_back("depthBiasClamp"); }
    if(deviceFeatures->fillModeNonSolid) { enabledFeatureNames.emplace_back("fillModeNonSolid"); }
    if(deviceFeatures->depthBounds) { enabledFeatureNames.emplace_back("depthBounds"); }
    if(deviceFeatures->wideLines) { enabledFeatureNames.emplace_back("wideLines"); }
    if(deviceFeatures->largePoints) { enabledFeatureNames.emplace_back("largePoints"); }
    if(deviceFeatures->alphaToOne) { enabledFeatureNames.emplace_back("alphaToOne"); }
    if(deviceFeatures->multiViewport) { enabledFeatureNames.emplace_back("multiViewport"); }
    if(deviceFeatures->samplerAnisotropy) { enabledFeatureNames.emplace_back("samplerAnisotropy"); }
    if(deviceFeatures->textureCompressionETC2) { enabledFeatureNames.emplace_back("textureCompressionETC2"); }
    if(deviceFeatures->textureCompressionASTC_LDR) { enabledFeatureNames.emplace_back("textureCompressionASTC_LDR"); }
    if(deviceFeatures->textureCompressionBC) { enabledFeatureNames.emplace_back("textureCompressionBC"); }
    if(deviceFeatures->occlusionQueryPrecise) { enabledFeatureNames.emplace_back("occlusionQueryPrecise"); }
    if(deviceFeatures->pipelineStatisticsQuery) { enabledFeatureNames.emplace_back("pipelineStatisticsQuery"); }
    if(deviceFeatures->vertexPipelineStoresAndAtomics) { enabledFeatureNames.emplace_back("vertexPipelineStoresAndAtomics"); }
    if(deviceFeatures->fragmentStoresAndAtomics) { enabledFeatureNames.emplace_back("fragmentStoresAndAtomics"); }
    if(deviceFeatures->shaderTessellationAndGeometryPointSize) { enabledFeatureNames.emplace_back("shaderTessellationAndGeometryPointSize"); }
    if(deviceFeatures->shaderImageGatherExtended) { enabledFeatureNames.emplace_back("shaderImageGatherExtended"); }
    if(deviceFeatures->shaderStorageImageExtendedFormats) { enabledFeatureNames.emplace_back("shaderStorageImageExtendedFormats"); }
    if(deviceFeatures->shaderStorageImageMultisample) { enabledFeatureNames.emplace_back("shaderStorageImageMultisample"); }
    if(deviceFeatures->shaderStorageImageReadWithoutFormat) { enabledFeatureNames.emplace_back("shaderStorageImageReadWithoutFormat"); }
    if(deviceFeatures->shaderStorageImageWriteWithoutFormat) { enabledFeatureNames.emplace_back("shaderStorageImageWriteWithoutFormat"); }
    if(deviceFeatures->shaderUniformBufferArrayDynamicIndexing) { enabledFeatureNames.emplace_back("shaderUniformBufferArrayDynamicIndexing"); }
    if(deviceFeatures->shaderSampledImageArrayDynamicIndexing) { enabledFeatureNames.emplace_back("shaderSampledImageArrayDynamicIndexing"); }
    if(deviceFeatures->shaderStorageBufferArrayDynamicIndexing) { enabledFeatureNames.emplace_back("shaderStorageBufferArrayDynamicIndexing"); }
    if(deviceFeatures->shaderStorageImageArrayDynamicIndexing) { enabledFeatureNames.emplace_back("shaderStorageImageArrayDynamicIndexing"); }
    if(deviceFeatures->shaderClipDistance) { enabledFeatureNames.emplace_back("shaderClipDistance"); }
    if(deviceFeatures->shaderCullDistance) { enabledFeatureNames.emplace_back("shaderCullDistance"); }
    if(deviceFeatures->shaderFloat64) { enabledFeatureNames.emplace_back("shaderFloat64"); }
    if(deviceFeatures->shaderInt64) { enabledFeatureNames.emplace_back("shaderInt64"); }
    if(deviceFeatures->shaderInt16) { enabledFeatureNames.emplace_back("shaderInt16"); }
    if(deviceFeatures->shaderResourceResidency) { enabledFeatureNames.emplace_back("shaderResourceResidency"); }
    if(deviceFeatures->shaderResourceMinLod) { enabledFeatureNames.emplace_back("shaderResourceMinLod"); }
    if(deviceFeatures->sparseBinding) { enabledFeatureNames.emplace_back("sparseBinding"); }
    if(deviceFeatures->sparseResidencyBuffer) { enabledFeatureNames.emplace_back("sparseResidencyBuffer"); }
    if(deviceFeatures->sparseResidencyImage2D) { enabledFeatureNames.emplace_back("sparseResidencyImage2D"); }
    if(deviceFeatures->sparseResidencyImage3D) { enabledFeatureNames.emplace_back("sparseResidencyImage3D"); }
    if(deviceFeatures->sparseResidency2Samples) { enabledFeatureNames.emplace_back("sparseResidency2Samples"); }
    if(deviceFeatures->sparseResidency4Samples) { enabledFeatureNames.emplace_back("sparseResidency4Samples"); }
    if(deviceFeatures->sparseResidency8Samples) { enabledFeatureNames.emplace_back("sparseResidency8Samples"); }
    if(deviceFeatures->sparseResidency16Samples) { enabledFeatureNames.emplace_back("sparseResidency16Samples"); }
    if(deviceFeatures->sparseResidencyAliased) { enabledFeatureNames.emplace_back("sparseResidencyAliased"); }
    if(deviceFeatures->variableMultisampleRate) { enabledFeatureNames.emplace_back("variableMultisampleRate"); }
    if(deviceFeatures->inheritedQueries) { enabledFeatureNames.emplace_back("inheritedQueries"); }
    // clang-format on
}

void VulkanSqliteConsumerExt::ProcessVkDeviceCreateInfoPNext(
    PNextNode* pNext, std::vector<std::string_view>& enabledFeatureNames
)
{
    auto* pnext = pNext;
    while (pnext != nullptr)
    {
        auto header = reinterpret_cast<const VulkanMetaStructHeader*>(pnext->GetMetaStructPointer());
        // Switch on the integer, since gfxreconstruct keeps sTypes the Vulkan headers removed
        // (VK_KHR_portability_subset) and they are not enumerators of VkStructureType.
        switch(static_cast<uint32_t>(*header->sType))
        {
            case gfxrecon::util::GetSType<VkPhysicalDeviceFeatures2>():
            {
                const auto* pPhysicalDeviceFeatures2 =
                    reinterpret_cast<const Decoded_VkPhysicalDeviceFeatures2*>(header);
                ProcessVkPhysicalDeviceFeatures(pPhysicalDeviceFeatures2->features->decoded_value, enabledFeatureNames);
                pnext = header->pNext;
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceProtectedMemoryFeatures>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceProtectedMemoryFeatures*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->protectedMemory) { enabledFeatureNames.emplace_back("protectedMemory"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDevice16BitStorageFeatures>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDevice16BitStorageFeatures*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->storageBuffer16BitAccess) { enabledFeatureNames.emplace_back("storageBuffer16BitAccess"); }
                if(pFeatures->uniformAndStorageBuffer16BitAccess) { enabledFeatureNames.emplace_back("uniformAndStorageBuffer16BitAccess"); }
                if(pFeatures->storagePushConstant16) { enabledFeatureNames.emplace_back("storagePushConstant16"); }
                if(pFeatures->storageInputOutput16) { enabledFeatureNames.emplace_back("storageInputOutput16"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceVariablePointersFeatures>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceVariablePointersFeatures*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->variablePointersStorageBuffer) { enabledFeatureNames.emplace_back("variablePointersStorageBuffer"); }
                if(pFeatures->variablePointers) { enabledFeatureNames.emplace_back("variablePointers"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceSamplerYcbcrConversionFeatures>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceSamplerYcbcrConversionFeatures*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->samplerYcbcrConversion) { enabledFeatureNames.emplace_back("samplerYcbcrConversion"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceMultiviewFeatures>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceMultiviewFeatures*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->multiview) { enabledFeatureNames.emplace_back("multiview"); }
                if(pFeatures->multiviewGeometryShader) { enabledFeatureNames.emplace_back("multiviewGeometryShader"); }
                if(pFeatures->multiviewTessellationShader) { enabledFeatureNames.emplace_back("multiviewTessellationShader"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceShaderDrawParametersFeatures>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceShaderDrawParametersFeatures*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->shaderDrawParameters) { enabledFeatureNames.emplace_back("shaderDrawParameters"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceVulkan11Features>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceVulkan11Features*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->storageBuffer16BitAccess) { enabledFeatureNames.emplace_back("storageBuffer16BitAccess"); }
                if(pFeatures->uniformAndStorageBuffer16BitAccess) { enabledFeatureNames.emplace_back("uniformAndStorageBuffer16BitAccess"); }
                if(pFeatures->storagePushConstant16) { enabledFeatureNames.emplace_back("storagePushConstant16"); }
                if(pFeatures->storageInputOutput16) { enabledFeatureNames.emplace_back("storageInputOutput16"); }
                if(pFeatures->multiview) { enabledFeatureNames.emplace_back("multiview"); }
                if(pFeatures->multiviewGeometryShader) { enabledFeatureNames.emplace_back("multiviewGeometryShader"); }
                if(pFeatures->multiviewTessellationShader) { enabledFeatureNames.emplace_back("multiviewTessellationShader"); }
                if(pFeatures->variablePointersStorageBuffer) { enabledFeatureNames.emplace_back("variablePointersStorageBuffer"); }
                if(pFeatures->variablePointers) { enabledFeatureNames.emplace_back("variablePointers"); }
                if(pFeatures->protectedMemory) { enabledFeatureNames.emplace_back("protectedMemory"); }
                if(pFeatures->samplerYcbcrConversion) { enabledFeatureNames.emplace_back("samplerYcbcrConversion"); }
                if(pFeatures->shaderDrawParameters) { enabledFeatureNames.emplace_back("shaderDrawParameters"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceVulkan12Features>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceVulkan12Features*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->samplerMirrorClampToEdge) { enabledFeatureNames.emplace_back("samplerMirrorClampToEdge"); }
                if(pFeatures->drawIndirectCount) { enabledFeatureNames.emplace_back("drawIndirectCount"); }
                if(pFeatures->storageBuffer8BitAccess) { enabledFeatureNames.emplace_back("storageBuffer8BitAccess"); }
                if(pFeatures->uniformAndStorageBuffer8BitAccess) { enabledFeatureNames.emplace_back("uniformAndStorageBuffer8BitAccess"); }
                if(pFeatures->storagePushConstant8) { enabledFeatureNames.emplace_back("storagePushConstant8"); }
                if(pFeatures->shaderBufferInt64Atomics) { enabledFeatureNames.emplace_back("shaderBufferInt64Atomics"); }
                if(pFeatures->shaderSharedInt64Atomics) { enabledFeatureNames.emplace_back("shaderSharedInt64Atomics"); }
                if(pFeatures->shaderFloat16) { enabledFeatureNames.emplace_back("shaderFloat16"); }
                if(pFeatures->shaderInt8) { enabledFeatureNames.emplace_back("shaderInt8"); }
                if(pFeatures->descriptorIndexing) { enabledFeatureNames.emplace_back("descriptorIndexing"); }
                if(pFeatures->shaderInputAttachmentArrayDynamicIndexing) { enabledFeatureNames.emplace_back("shaderInputAttachmentArrayDynamicIndexing"); }
                if(pFeatures->shaderUniformTexelBufferArrayDynamicIndexing) { enabledFeatureNames.emplace_back("shaderUniformTexelBufferArrayDynamicIndexing"); }
                if(pFeatures->shaderStorageTexelBufferArrayDynamicIndexing) { enabledFeatureNames.emplace_back("shaderStorageTexelBufferArrayDynamicIndexing"); }
                if(pFeatures->shaderUniformBufferArrayNonUniformIndexing) { enabledFeatureNames.emplace_back("shaderUniformBufferArrayNonUniformIndexing"); }
                if(pFeatures->shaderSampledImageArrayNonUniformIndexing) { enabledFeatureNames.emplace_back("shaderSampledImageArrayNonUniformIndexing"); }
                if(pFeatures->shaderStorageBufferArrayNonUniformIndexing) { enabledFeatureNames.emplace_back("shaderStorageBufferArrayNonUniformIndexing"); }
                if(pFeatures->shaderStorageImageArrayNonUniformIndexing) { enabledFeatureNames.emplace_back("shaderStorageImageArrayNonUniformIndexing"); }
                if(pFeatures->shaderInputAttachmentArrayNonUniformIndexing) { enabledFeatureNames.emplace_back("shaderInputAttachmentArrayNonUniformIndexing"); }
                if(pFeatures->shaderUniformTexelBufferArrayNonUniformIndexing) { enabledFeatureNames.emplace_back("shaderUniformTexelBufferArrayNonUniformIndexing"); }
                if(pFeatures->shaderStorageTexelBufferArrayNonUniformIndexing) { enabledFeatureNames.emplace_back("shaderStorageTexelBufferArrayNonUniformIndexing"); }
                if(pFeatures->descriptorBindingUniformBufferUpdateAfterBind) { enabledFeatureNames.emplace_back("descriptorBindingUniformBufferUpdateAfterBind"); }
                if(pFeatures->descriptorBindingSampledImageUpdateAfterBind) { enabledFeatureNames.emplace_back("descriptorBindingSampledImageUpdateAfterBind"); }
                if(pFeatures->descriptorBindingStorageImageUpdateAfterBind) { enabledFeatureNames.emplace_back("descriptorBindingStorageImageUpdateAfterBind"); }
                if(pFeatures->descriptorBindingStorageBufferUpdateAfterBind) { enabledFeatureNames.emplace_back("descriptorBindingStorageBufferUpdateAfterBind"); }
                if(pFeatures->descriptorBindingUniformTexelBufferUpdateAfterBind) { enabledFeatureNames.emplace_back("descriptorBindingUniformTexelBufferUpdateAfterBind"); }
                if(pFeatures->descriptorBindingStorageTexelBufferUpdateAfterBind) { enabledFeatureNames.emplace_back("descriptorBindingStorageTexelBufferUpdateAfterBind"); }
                if(pFeatures->descriptorBindingUpdateUnusedWhilePending) { enabledFeatureNames.emplace_back("descriptorBindingUpdateUnusedWhilePending"); }
                if(pFeatures->descriptorBindingPartiallyBound) { enabledFeatureNames.emplace_back("descriptorBindingPartiallyBound"); }
                if(pFeatures->descriptorBindingVariableDescriptorCount) { enabledFeatureNames.emplace_back("descriptorBindingVariableDescriptorCount"); }
                if(pFeatures->runtimeDescriptorArray) { enabledFeatureNames.emplace_back("runtimeDescriptorArray"); }
                if(pFeatures->samplerFilterMinmax) { enabledFeatureNames.emplace_back("samplerFilterMinmax"); }
                if(pFeatures->scalarBlockLayout) { enabledFeatureNames.emplace_back("scalarBlockLayout"); }
                if(pFeatures->imagelessFramebuffer) { enabledFeatureNames.emplace_back("imagelessFramebuffer"); }
                if(pFeatures->uniformBufferStandardLayout) { enabledFeatureNames.emplace_back("uniformBufferStandardLayout"); }
                if(pFeatures->shaderSubgroupExtendedTypes) { enabledFeatureNames.emplace_back("shaderSubgroupExtendedTypes"); }
                if(pFeatures->separateDepthStencilLayouts) { enabledFeatureNames.emplace_back("separateDepthStencilLayouts"); }
                if(pFeatures->hostQueryReset) { enabledFeatureNames.emplace_back("hostQueryReset"); }
                if(pFeatures->timelineSemaphore) { enabledFeatureNames.emplace_back("timelineSemaphore"); }
                if(pFeatures->bufferDeviceAddress) { enabledFeatureNames.emplace_back("bufferDeviceAddress"); }
                if(pFeatures->bufferDeviceAddressCaptureReplay) { enabledFeatureNames.emplace_back("bufferDeviceAddressCaptureReplay"); }
                if(pFeatures->bufferDeviceAddressMultiDevice) { enabledFeatureNames.emplace_back("bufferDeviceAddressMultiDevice"); }
                if(pFeatures->vulkanMemoryModel) { enabledFeatureNames.emplace_back("vulkanMemoryModel"); }
                if(pFeatures->vulkanMemoryModelDeviceScope) { enabledFeatureNames.emplace_back("vulkanMemoryModelDeviceScope"); }
                if(pFeatures->vulkanMemoryModelAvailabilityVisibilityChains) { enabledFeatureNames.emplace_back("vulkanMemoryModelAvailabilityVisibilityChains"); }
                if(pFeatures->shaderOutputViewportIndex) { enabledFeatureNames.emplace_back("shaderOutputViewportIndex"); }
                if(pFeatures->shaderOutputLayer) { enabledFeatureNames.emplace_back("shaderOutputLayer"); }
                if(pFeatures->subgroupBroadcastDynamicId) { enabledFeatureNames.emplace_back("subgroupBroadcastDynamicId"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceVulkanMemoryModelFeatures>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceVulkanMemoryModelFeatures*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->vulkanMemoryModel) { enabledFeatureNames.emplace_back("vulkanMemoryModel"); }
                if(pFeatures->vulkanMemoryModelDeviceScope) { enabledFeatureNames.emplace_back("vulkanMemoryModelDeviceScope"); }
                if(pFeatures->vulkanMemoryModelAvailabilityVisibilityChains) { enabledFeatureNames.emplace_back("vulkanMemoryModelAvailabilityVisibilityChains"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceHostQueryResetFeatures>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceHostQueryResetFeatures*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->hostQueryReset) { enabledFeatureNames.emplace_back("hostQueryReset"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceTimelineSemaphoreFeatures>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceTimelineSemaphoreFeatures*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->timelineSemaphore) { enabledFeatureNames.emplace_back("timelineSemaphore"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceBufferDeviceAddressFeatures>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceBufferDeviceAddressFeatures*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->bufferDeviceAddress) { enabledFeatureNames.emplace_back("bufferDeviceAddress"); }
                if(pFeatures->bufferDeviceAddressCaptureReplay) { enabledFeatureNames.emplace_back("bufferDeviceAddressCaptureReplay"); }
                if(pFeatures->bufferDeviceAddressMultiDevice) { enabledFeatureNames.emplace_back("bufferDeviceAddressMultiDevice"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDevice8BitStorageFeatures>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDevice8BitStorageFeatures*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->storageBuffer8BitAccess) { enabledFeatureNames.emplace_back("storageBuffer8BitAccess"); }
                if(pFeatures->uniformAndStorageBuffer8BitAccess) { enabledFeatureNames.emplace_back("uniformAndStorageBuffer8BitAccess"); }
                if(pFeatures->storagePushConstant8) { enabledFeatureNames.emplace_back("storagePushConstant8"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceShaderAtomicInt64Features>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceShaderAtomicInt64Features*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->shaderBufferInt64Atomics) { enabledFeatureNames.emplace_back("shaderBufferInt64Atomics"); }
                if(pFeatures->shaderSharedInt64Atomics) { enabledFeatureNames.emplace_back("shaderSharedInt64Atomics"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceShaderFloat16Int8Features>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceShaderFloat16Int8Features*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->shaderFloat16) { enabledFeatureNames.emplace_back("shaderFloat16"); }
                if(pFeatures->shaderInt8) { enabledFeatureNames.emplace_back("shaderInt8"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceDescriptorIndexingFeatures>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceDescriptorIndexingFeatures*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->shaderInputAttachmentArrayDynamicIndexing) { enabledFeatureNames.emplace_back("shaderInputAttachmentArrayDynamicIndexing"); }
                if(pFeatures->shaderUniformTexelBufferArrayDynamicIndexing) { enabledFeatureNames.emplace_back("shaderUniformTexelBufferArrayDynamicIndexing"); }
                if(pFeatures->shaderStorageTexelBufferArrayDynamicIndexing) { enabledFeatureNames.emplace_back("shaderStorageTexelBufferArrayDynamicIndexing"); }
                if(pFeatures->shaderUniformBufferArrayNonUniformIndexing) { enabledFeatureNames.emplace_back("shaderUniformBufferArrayNonUniformIndexing"); }
                if(pFeatures->shaderSampledImageArrayNonUniformIndexing) { enabledFeatureNames.emplace_back("shaderSampledImageArrayNonUniformIndexing"); }
                if(pFeatures->shaderStorageBufferArrayNonUniformIndexing) { enabledFeatureNames.emplace_back("shaderStorageBufferArrayNonUniformIndexing"); }
                if(pFeatures->shaderStorageImageArrayNonUniformIndexing) { enabledFeatureNames.emplace_back("shaderStorageImageArrayNonUniformIndexing"); }
                if(pFeatures->shaderInputAttachmentArrayNonUniformIndexing) { enabledFeatureNames.emplace_back("shaderInputAttachmentArrayNonUniformIndexing"); }
                if(pFeatures->shaderUniformTexelBufferArrayNonUniformIndexing) { enabledFeatureNames.emplace_back("shaderUniformTexelBufferArrayNonUniformIndexing"); }
                if(pFeatures->shaderStorageTexelBufferArrayNonUniformIndexing) { enabledFeatureNames.emplace_back("shaderStorageTexelBufferArrayNonUniformIndexing"); }
                if(pFeatures->descriptorBindingUniformBufferUpdateAfterBind) { enabledFeatureNames.emplace_back("descriptorBindingUniformBufferUpdateAfterBind"); }
                if(pFeatures->descriptorBindingSampledImageUpdateAfterBind) { enabledFeatureNames.emplace_back("descriptorBindingSampledImageUpdateAfterBind"); }
                if(pFeatures->descriptorBindingStorageImageUpdateAfterBind) { enabledFeatureNames.emplace_back("descriptorBindingStorageImageUpdateAfterBind"); }
                if(pFeatures->descriptorBindingStorageBufferUpdateAfterBind) { enabledFeatureNames.emplace_back("descriptorBindingStorageBufferUpdateAfterBind"); }
                if(pFeatures->descriptorBindingUniformTexelBufferUpdateAfterBind) { enabledFeatureNames.emplace_back("descriptorBindingUniformTexelBufferUpdateAfterBind"); }
                if(pFeatures->descriptorBindingStorageTexelBufferUpdateAfterBind) { enabledFeatureNames.emplace_back("descriptorBindingStorageTexelBufferUpdateAfterBind"); }
                if(pFeatures->descriptorBindingUpdateUnusedWhilePending) { enabledFeatureNames.emplace_back("descriptorBindingUpdateUnusedWhilePending"); }
                if(pFeatures->descriptorBindingPartiallyBound) { enabledFeatureNames.emplace_back("descriptorBindingPartiallyBound"); }
                if(pFeatures->descriptorBindingVariableDescriptorCount) { enabledFeatureNames.emplace_back("descriptorBindingVariableDescriptorCount"); }
                if(pFeatures->runtimeDescriptorArray) { enabledFeatureNames.emplace_back("runtimeDescriptorArray"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceScalarBlockLayoutFeatures>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceScalarBlockLayoutFeatures*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->scalarBlockLayout) { enabledFeatureNames.emplace_back("scalarBlockLayout"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceUniformBufferStandardLayoutFeatures>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceUniformBufferStandardLayoutFeatures*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->uniformBufferStandardLayout) { enabledFeatureNames.emplace_back("uniformBufferStandardLayout"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceShaderSubgroupExtendedTypesFeatures>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceShaderSubgroupExtendedTypesFeatures*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->shaderSubgroupExtendedTypes) { enabledFeatureNames.emplace_back("shaderSubgroupExtendedTypes"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceImagelessFramebufferFeatures>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceImagelessFramebufferFeatures*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->imagelessFramebuffer) { enabledFeatureNames.emplace_back("imagelessFramebuffer"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceSeparateDepthStencilLayoutsFeatures>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceSeparateDepthStencilLayoutsFeatures*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->separateDepthStencilLayouts) { enabledFeatureNames.emplace_back("separateDepthStencilLayouts"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceVulkan13Features>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceVulkan13Features*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->robustImageAccess) { enabledFeatureNames.emplace_back("robustImageAccess"); }
                if(pFeatures->inlineUniformBlock) { enabledFeatureNames.emplace_back("inlineUniformBlock"); }
                if(pFeatures->descriptorBindingInlineUniformBlockUpdateAfterBind) { enabledFeatureNames.emplace_back("descriptorBindingInlineUniformBlockUpdateAfterBind"); }
                if(pFeatures->pipelineCreationCacheControl) { enabledFeatureNames.emplace_back("pipelineCreationCacheControl"); }
                if(pFeatures->privateData) { enabledFeatureNames.emplace_back("privateData"); }
                if(pFeatures->shaderDemoteToHelperInvocation) { enabledFeatureNames.emplace_back("shaderDemoteToHelperInvocation"); }
                if(pFeatures->shaderTerminateInvocation) { enabledFeatureNames.emplace_back("shaderTerminateInvocation"); }
                if(pFeatures->subgroupSizeControl) { enabledFeatureNames.emplace_back("subgroupSizeControl"); }
                if(pFeatures->computeFullSubgroups) { enabledFeatureNames.emplace_back("computeFullSubgroups"); }
                if(pFeatures->synchronization2) { enabledFeatureNames.emplace_back("synchronization2"); }
                if(pFeatures->textureCompressionASTC_HDR) { enabledFeatureNames.emplace_back("textureCompressionASTC_HDR"); }
                if(pFeatures->shaderZeroInitializeWorkgroupMemory) { enabledFeatureNames.emplace_back("shaderZeroInitializeWorkgroupMemory"); }
                if(pFeatures->dynamicRendering) { enabledFeatureNames.emplace_back("dynamicRendering"); }
                if(pFeatures->shaderIntegerDotProduct) { enabledFeatureNames.emplace_back("shaderIntegerDotProduct"); }
                if(pFeatures->maintenance4) { enabledFeatureNames.emplace_back("maintenance4"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDevicePrivateDataFeatures>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDevicePrivateDataFeatures*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->privateData) { enabledFeatureNames.emplace_back("privateData"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceSynchronization2Features>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceSynchronization2Features*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->synchronization2) { enabledFeatureNames.emplace_back("synchronization2"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceTextureCompressionASTCHDRFeatures>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceTextureCompressionASTCHDRFeatures*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->textureCompressionASTC_HDR) { enabledFeatureNames.emplace_back("textureCompressionASTC_HDR"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceMaintenance4Features>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceMaintenance4Features*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->maintenance4) { enabledFeatureNames.emplace_back("maintenance4"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceShaderTerminateInvocationFeatures>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceShaderTerminateInvocationFeatures*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->shaderTerminateInvocation) { enabledFeatureNames.emplace_back("shaderTerminateInvocation"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceShaderDemoteToHelperInvocationFeatures>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceShaderDemoteToHelperInvocationFeatures*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->shaderDemoteToHelperInvocation) { enabledFeatureNames.emplace_back("shaderDemoteToHelperInvocation"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDevicePipelineCreationCacheControlFeatures>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDevicePipelineCreationCacheControlFeatures*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->pipelineCreationCacheControl) { enabledFeatureNames.emplace_back("pipelineCreationCacheControl"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceZeroInitializeWorkgroupMemoryFeatures>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceZeroInitializeWorkgroupMemoryFeatures*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->shaderZeroInitializeWorkgroupMemory) { enabledFeatureNames.emplace_back("shaderZeroInitializeWorkgroupMemory"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceImageRobustnessFeatures>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceImageRobustnessFeatures*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->robustImageAccess) { enabledFeatureNames.emplace_back("robustImageAccess"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceSubgroupSizeControlFeatures>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceSubgroupSizeControlFeatures*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->subgroupSizeControl) { enabledFeatureNames.emplace_back("subgroupSizeControl"); }
                if(pFeatures->computeFullSubgroups) { enabledFeatureNames.emplace_back("computeFullSubgroups"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceInlineUniformBlockFeatures>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceInlineUniformBlockFeatures*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->inlineUniformBlock) { enabledFeatureNames.emplace_back("inlineUniformBlock"); }
                if(pFeatures->descriptorBindingInlineUniformBlockUpdateAfterBind) { enabledFeatureNames.emplace_back("descriptorBindingInlineUniformBlockUpdateAfterBind"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceShaderIntegerDotProductFeatures>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceShaderIntegerDotProductFeatures*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->shaderIntegerDotProduct) { enabledFeatureNames.emplace_back("shaderIntegerDotProduct"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceDynamicRenderingFeatures>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceDynamicRenderingFeatures*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->dynamicRendering) { enabledFeatureNames.emplace_back("dynamicRendering"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceVulkan14Features>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceVulkan14Features*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->globalPriorityQuery) { enabledFeatureNames.emplace_back("globalPriorityQuery"); }
                if(pFeatures->shaderSubgroupRotate) { enabledFeatureNames.emplace_back("shaderSubgroupRotate"); }
                if(pFeatures->shaderSubgroupRotateClustered) { enabledFeatureNames.emplace_back("shaderSubgroupRotateClustered"); }
                if(pFeatures->shaderFloatControls2) { enabledFeatureNames.emplace_back("shaderFloatControls2"); }
                if(pFeatures->shaderExpectAssume) { enabledFeatureNames.emplace_back("shaderExpectAssume"); }
                if(pFeatures->rectangularLines) { enabledFeatureNames.emplace_back("rectangularLines"); }
                if(pFeatures->bresenhamLines) { enabledFeatureNames.emplace_back("bresenhamLines"); }
                if(pFeatures->smoothLines) { enabledFeatureNames.emplace_back("smoothLines"); }
                if(pFeatures->stippledRectangularLines) { enabledFeatureNames.emplace_back("stippledRectangularLines"); }
                if(pFeatures->stippledBresenhamLines) { enabledFeatureNames.emplace_back("stippledBresenhamLines"); }
                if(pFeatures->stippledSmoothLines) { enabledFeatureNames.emplace_back("stippledSmoothLines"); }
                if(pFeatures->vertexAttributeInstanceRateDivisor) { enabledFeatureNames.emplace_back("vertexAttributeInstanceRateDivisor"); }
                if(pFeatures->vertexAttributeInstanceRateZeroDivisor) { enabledFeatureNames.emplace_back("vertexAttributeInstanceRateZeroDivisor"); }
                if(pFeatures->indexTypeUint8) { enabledFeatureNames.emplace_back("indexTypeUint8"); }
                if(pFeatures->dynamicRenderingLocalRead) { enabledFeatureNames.emplace_back("dynamicRenderingLocalRead"); }
                if(pFeatures->maintenance5) { enabledFeatureNames.emplace_back("maintenance5"); }
                if(pFeatures->maintenance6) { enabledFeatureNames.emplace_back("maintenance6"); }
                if(pFeatures->pipelineProtectedAccess) { enabledFeatureNames.emplace_back("pipelineProtectedAccess"); }
                if(pFeatures->pipelineRobustness) { enabledFeatureNames.emplace_back("pipelineRobustness"); }
                if(pFeatures->hostImageCopy) { enabledFeatureNames.emplace_back("hostImageCopy"); }
                if(pFeatures->pushDescriptor) { enabledFeatureNames.emplace_back("pushDescriptor"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceGlobalPriorityQueryFeatures>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceGlobalPriorityQueryFeatures*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->globalPriorityQuery) { enabledFeatureNames.emplace_back("globalPriorityQuery"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceIndexTypeUint8Features>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceIndexTypeUint8Features*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->indexTypeUint8) { enabledFeatureNames.emplace_back("indexTypeUint8"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceMaintenance5Features>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceMaintenance5Features*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->maintenance5) { enabledFeatureNames.emplace_back("maintenance5"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceMaintenance6Features>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceMaintenance6Features*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->maintenance6) { enabledFeatureNames.emplace_back("maintenance6"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceHostImageCopyFeatures>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceHostImageCopyFeatures*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->hostImageCopy) { enabledFeatureNames.emplace_back("hostImageCopy"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceShaderSubgroupRotateFeatures>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceShaderSubgroupRotateFeatures*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->shaderSubgroupRotate) { enabledFeatureNames.emplace_back("shaderSubgroupRotate"); }
                if(pFeatures->shaderSubgroupRotateClustered) { enabledFeatureNames.emplace_back("shaderSubgroupRotateClustered"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceShaderFloatControls2Features>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceShaderFloatControls2Features*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->shaderFloatControls2) { enabledFeatureNames.emplace_back("shaderFloatControls2"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceShaderExpectAssumeFeatures>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceShaderExpectAssumeFeatures*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->shaderExpectAssume) { enabledFeatureNames.emplace_back("shaderExpectAssume"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDevicePipelineProtectedAccessFeatures>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDevicePipelineProtectedAccessFeatures*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->pipelineProtectedAccess) { enabledFeatureNames.emplace_back("pipelineProtectedAccess"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDevicePipelineRobustnessFeatures>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDevicePipelineRobustnessFeatures*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->pipelineRobustness) { enabledFeatureNames.emplace_back("pipelineRobustness"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceLineRasterizationFeatures>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceLineRasterizationFeatures*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->rectangularLines) { enabledFeatureNames.emplace_back("rectangularLines"); }
                if(pFeatures->bresenhamLines) { enabledFeatureNames.emplace_back("bresenhamLines"); }
                if(pFeatures->smoothLines) { enabledFeatureNames.emplace_back("smoothLines"); }
                if(pFeatures->stippledRectangularLines) { enabledFeatureNames.emplace_back("stippledRectangularLines"); }
                if(pFeatures->stippledBresenhamLines) { enabledFeatureNames.emplace_back("stippledBresenhamLines"); }
                if(pFeatures->stippledSmoothLines) { enabledFeatureNames.emplace_back("stippledSmoothLines"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceVertexAttributeDivisorFeatures>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceVertexAttributeDivisorFeatures*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->vertexAttributeInstanceRateDivisor) { enabledFeatureNames.emplace_back("vertexAttributeInstanceRateDivisor"); }
                if(pFeatures->vertexAttributeInstanceRateZeroDivisor) { enabledFeatureNames.emplace_back("vertexAttributeInstanceRateZeroDivisor"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceDynamicRenderingLocalReadFeatures>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceDynamicRenderingLocalReadFeatures*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->dynamicRenderingLocalRead) { enabledFeatureNames.emplace_back("dynamicRenderingLocalRead"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDevicePerformanceQueryFeaturesKHR>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDevicePerformanceQueryFeaturesKHR*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->performanceCounterQueryPools) { enabledFeatureNames.emplace_back("performanceCounterQueryPools"); }
                if(pFeatures->performanceCounterMultipleQueryPools) { enabledFeatureNames.emplace_back("performanceCounterMultipleQueryPools"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceShaderBfloat16FeaturesKHR>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceShaderBfloat16FeaturesKHR*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->shaderBFloat16Type) { enabledFeatureNames.emplace_back("shaderBFloat16Type"); }
                if(pFeatures->shaderBFloat16DotProduct) { enabledFeatureNames.emplace_back("shaderBFloat16DotProduct"); }
                if(pFeatures->shaderBFloat16CooperativeMatrix) { enabledFeatureNames.emplace_back("shaderBFloat16CooperativeMatrix"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDevicePortabilitySubsetFeaturesKHR>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDevicePortabilitySubsetFeaturesKHR*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->constantAlphaColorBlendFactors) { enabledFeatureNames.emplace_back("constantAlphaColorBlendFactors"); }
                if(pFeatures->events) { enabledFeatureNames.emplace_back("events"); }
                if(pFeatures->imageViewFormatReinterpretation) { enabledFeatureNames.emplace_back("imageViewFormatReinterpretation"); }
                if(pFeatures->imageViewFormatSwizzle) { enabledFeatureNames.emplace_back("imageViewFormatSwizzle"); }
                if(pFeatures->imageView2DOn3DImage) { enabledFeatureNames.emplace_back("imageView2DOn3DImage"); }
                if(pFeatures->multisampleArrayImage) { enabledFeatureNames.emplace_back("multisampleArrayImage"); }
                if(pFeatures->mutableComparisonSamplers) { enabledFeatureNames.emplace_back("mutableComparisonSamplers"); }
                if(pFeatures->pointPolygons) { enabledFeatureNames.emplace_back("pointPolygons"); }
                if(pFeatures->samplerMipLodBias) { enabledFeatureNames.emplace_back("samplerMipLodBias"); }
                if(pFeatures->separateStencilMaskRef) { enabledFeatureNames.emplace_back("separateStencilMaskRef"); }
                if(pFeatures->shaderSampleRateInterpolationFunctions) { enabledFeatureNames.emplace_back("shaderSampleRateInterpolationFunctions"); }
                if(pFeatures->tessellationIsolines) { enabledFeatureNames.emplace_back("tessellationIsolines"); }
                if(pFeatures->tessellationPointMode) { enabledFeatureNames.emplace_back("tessellationPointMode"); }
                if(pFeatures->triangleFans) { enabledFeatureNames.emplace_back("triangleFans"); }
                if(pFeatures->vertexAttributeAccessBeyondStride) { enabledFeatureNames.emplace_back("vertexAttributeAccessBeyondStride"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceShaderClockFeaturesKHR>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceShaderClockFeaturesKHR*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->shaderSubgroupClock) { enabledFeatureNames.emplace_back("shaderSubgroupClock"); }
                if(pFeatures->shaderDeviceClock) { enabledFeatureNames.emplace_back("shaderDeviceClock"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceFragmentShadingRateFeaturesKHR>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceFragmentShadingRateFeaturesKHR*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->pipelineFragmentShadingRate) { enabledFeatureNames.emplace_back("pipelineFragmentShadingRate"); }
                if(pFeatures->primitiveFragmentShadingRate) { enabledFeatureNames.emplace_back("primitiveFragmentShadingRate"); }
                if(pFeatures->attachmentFragmentShadingRate) { enabledFeatureNames.emplace_back("attachmentFragmentShadingRate"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceShaderConstantDataFeaturesKHR>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceShaderConstantDataFeaturesKHR*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->shaderConstantData) { enabledFeatureNames.emplace_back("shaderConstantData"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceShaderAbortFeaturesKHR>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceShaderAbortFeaturesKHR*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->shaderAbort) { enabledFeatureNames.emplace_back("shaderAbort"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceShaderQuadControlFeaturesKHR>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceShaderQuadControlFeaturesKHR*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->shaderQuadControl) { enabledFeatureNames.emplace_back("shaderQuadControl"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDevicePresentWaitFeaturesKHR>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDevicePresentWaitFeaturesKHR*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->presentWait) { enabledFeatureNames.emplace_back("presentWait"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDevicePipelineExecutablePropertiesFeaturesKHR>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDevicePipelineExecutablePropertiesFeaturesKHR*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->pipelineExecutableInfo) { enabledFeatureNames.emplace_back("pipelineExecutableInfo"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDevicePresentIdFeaturesKHR>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDevicePresentIdFeaturesKHR*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->presentId) { enabledFeatureNames.emplace_back("presentId"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceDeviceAddressCommandsFeaturesKHR>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceDeviceAddressCommandsFeaturesKHR*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->deviceAddressCommands) { enabledFeatureNames.emplace_back("deviceAddressCommands"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceFragmentShaderBarycentricFeaturesKHR>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceFragmentShaderBarycentricFeaturesKHR*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->fragmentShaderBarycentric) { enabledFeatureNames.emplace_back("fragmentShaderBarycentric"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceShaderSubgroupUniformControlFlowFeaturesKHR>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceShaderSubgroupUniformControlFlowFeaturesKHR*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->shaderSubgroupUniformControlFlow) { enabledFeatureNames.emplace_back("shaderSubgroupUniformControlFlow"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceWorkgroupMemoryExplicitLayoutFeaturesKHR>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceWorkgroupMemoryExplicitLayoutFeaturesKHR*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->workgroupMemoryExplicitLayout) { enabledFeatureNames.emplace_back("workgroupMemoryExplicitLayout"); }
                if(pFeatures->workgroupMemoryExplicitLayoutScalarBlockLayout) { enabledFeatureNames.emplace_back("workgroupMemoryExplicitLayoutScalarBlockLayout"); }
                if(pFeatures->workgroupMemoryExplicitLayout8BitAccess) { enabledFeatureNames.emplace_back("workgroupMemoryExplicitLayout8BitAccess"); }
                if(pFeatures->workgroupMemoryExplicitLayout16BitAccess) { enabledFeatureNames.emplace_back("workgroupMemoryExplicitLayout16BitAccess"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceRayTracingMaintenance1FeaturesKHR>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceRayTracingMaintenance1FeaturesKHR*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->rayTracingMaintenance1) { enabledFeatureNames.emplace_back("rayTracingMaintenance1"); }
                if(pFeatures->rayTracingPipelineTraceRaysIndirect2) { enabledFeatureNames.emplace_back("rayTracingPipelineTraceRaysIndirect2"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceShaderUntypedPointersFeaturesKHR>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceShaderUntypedPointersFeaturesKHR*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->shaderUntypedPointers) { enabledFeatureNames.emplace_back("shaderUntypedPointers"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceShaderMaximalReconvergenceFeaturesKHR>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceShaderMaximalReconvergenceFeaturesKHR*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->shaderMaximalReconvergence) { enabledFeatureNames.emplace_back("shaderMaximalReconvergence"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDevicePresentId2FeaturesKHR>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDevicePresentId2FeaturesKHR*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->presentId2) { enabledFeatureNames.emplace_back("presentId2"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDevicePresentWait2FeaturesKHR>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDevicePresentWait2FeaturesKHR*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->presentWait2) { enabledFeatureNames.emplace_back("presentWait2"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceRayTracingPositionFetchFeaturesKHR>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceRayTracingPositionFetchFeaturesKHR*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->rayTracingPositionFetch) { enabledFeatureNames.emplace_back("rayTracingPositionFetch"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDevicePipelineBinaryFeaturesKHR>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDevicePipelineBinaryFeaturesKHR*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->pipelineBinaries) { enabledFeatureNames.emplace_back("pipelineBinaries"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceSwapchainMaintenance1FeaturesKHR>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceSwapchainMaintenance1FeaturesKHR*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->swapchainMaintenance1) { enabledFeatureNames.emplace_back("swapchainMaintenance1"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceInternallySynchronizedQueuesFeaturesKHR>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceInternallySynchronizedQueuesFeaturesKHR*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->internallySynchronizedQueues) { enabledFeatureNames.emplace_back("internallySynchronizedQueues"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceCooperativeMatrixFeaturesKHR>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceCooperativeMatrixFeaturesKHR*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->cooperativeMatrix) { enabledFeatureNames.emplace_back("cooperativeMatrix"); }
                if(pFeatures->cooperativeMatrixRobustBufferAccess) { enabledFeatureNames.emplace_back("cooperativeMatrixRobustBufferAccess"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceComputeShaderDerivativesFeaturesKHR>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceComputeShaderDerivativesFeaturesKHR*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->computeDerivativeGroupQuads) { enabledFeatureNames.emplace_back("computeDerivativeGroupQuads"); }
                if(pFeatures->computeDerivativeGroupLinear) { enabledFeatureNames.emplace_back("computeDerivativeGroupLinear"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceVideoEncodeAV1FeaturesKHR>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceVideoEncodeAV1FeaturesKHR*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->videoEncodeAV1) { enabledFeatureNames.emplace_back("videoEncodeAV1"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceVideoDecodeVP9FeaturesKHR>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceVideoDecodeVP9FeaturesKHR*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->videoDecodeVP9) { enabledFeatureNames.emplace_back("videoDecodeVP9"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceVideoMaintenance1FeaturesKHR>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceVideoMaintenance1FeaturesKHR*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->videoMaintenance1) { enabledFeatureNames.emplace_back("videoMaintenance1"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceUnifiedImageLayoutsFeaturesKHR>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceUnifiedImageLayoutsFeaturesKHR*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->unifiedImageLayouts) { enabledFeatureNames.emplace_back("unifiedImageLayouts"); }
                if(pFeatures->unifiedImageLayoutsVideo) { enabledFeatureNames.emplace_back("unifiedImageLayoutsVideo"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceCopyMemoryIndirectFeaturesKHR>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceCopyMemoryIndirectFeaturesKHR*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->indirectMemoryCopy) { enabledFeatureNames.emplace_back("indirectMemoryCopy"); }
                if(pFeatures->indirectMemoryToImageCopy) { enabledFeatureNames.emplace_back("indirectMemoryToImageCopy"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceVideoEncodeIntraRefreshFeaturesKHR>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceVideoEncodeIntraRefreshFeaturesKHR*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->videoEncodeIntraRefresh) { enabledFeatureNames.emplace_back("videoEncodeIntraRefresh"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceVideoEncodeQuantizationMapFeaturesKHR>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceVideoEncodeQuantizationMapFeaturesKHR*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->videoEncodeQuantizationMap) { enabledFeatureNames.emplace_back("videoEncodeQuantizationMap"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceShaderRelaxedExtendedInstructionFeaturesKHR>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceShaderRelaxedExtendedInstructionFeaturesKHR*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->shaderRelaxedExtendedInstruction) { enabledFeatureNames.emplace_back("shaderRelaxedExtendedInstruction"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceMaintenance7FeaturesKHR>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceMaintenance7FeaturesKHR*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->maintenance7) { enabledFeatureNames.emplace_back("maintenance7"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceFaultFeaturesKHR>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceFaultFeaturesKHR*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->deviceFault) { enabledFeatureNames.emplace_back("deviceFault"); }
                if(pFeatures->deviceFaultVendorBinary) { enabledFeatureNames.emplace_back("deviceFaultVendorBinary"); }
                if(pFeatures->deviceFaultReportMasked) { enabledFeatureNames.emplace_back("deviceFaultReportMasked"); }
                if(pFeatures->deviceFaultDeviceLostOnMasked) { enabledFeatureNames.emplace_back("deviceFaultDeviceLostOnMasked"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceMaintenance8FeaturesKHR>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceMaintenance8FeaturesKHR*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->maintenance8) { enabledFeatureNames.emplace_back("maintenance8"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceShaderFmaFeaturesKHR>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceShaderFmaFeaturesKHR*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->shaderFmaFloat16) { enabledFeatureNames.emplace_back("shaderFmaFloat16"); }
                if(pFeatures->shaderFmaFloat32) { enabledFeatureNames.emplace_back("shaderFmaFloat32"); }
                if(pFeatures->shaderFmaFloat64) { enabledFeatureNames.emplace_back("shaderFmaFloat64"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceMaintenance9FeaturesKHR>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceMaintenance9FeaturesKHR*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->maintenance9) { enabledFeatureNames.emplace_back("maintenance9"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceVideoEncodeFeedback2FeaturesKHR>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceVideoEncodeFeedback2FeaturesKHR*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->videoEncodeFeedback2) { enabledFeatureNames.emplace_back("videoEncodeFeedback2"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceDepthClampZeroOneFeaturesKHR>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceDepthClampZeroOneFeaturesKHR*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->depthClampZeroOne) { enabledFeatureNames.emplace_back("depthClampZeroOne"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceRobustness2FeaturesKHR>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceRobustness2FeaturesKHR*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->robustBufferAccess2) { enabledFeatureNames.emplace_back("robustBufferAccess2"); }
                if(pFeatures->robustImageAccess2) { enabledFeatureNames.emplace_back("robustImageAccess2"); }
                if(pFeatures->nullDescriptor) { enabledFeatureNames.emplace_back("nullDescriptor"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDevicePresentModeFifoLatestReadyFeaturesKHR>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDevicePresentModeFifoLatestReadyFeaturesKHR*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->presentModeFifoLatestReady) { enabledFeatureNames.emplace_back("presentModeFifoLatestReady"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceOpacityMicromapFeaturesKHR>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceOpacityMicromapFeaturesKHR*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->micromap) { enabledFeatureNames.emplace_back("micromap"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceMaintenance10FeaturesKHR>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceMaintenance10FeaturesKHR*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->maintenance10) { enabledFeatureNames.emplace_back("maintenance10"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDevicePipelineLibraryGroupHandlesFeaturesKHR>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDevicePipelineLibraryGroupHandlesFeaturesKHR*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->pipelineLibraryGroupHandles) { enabledFeatureNames.emplace_back("pipelineLibraryGroupHandles"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceMaintenance11FeaturesKHR>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceMaintenance11FeaturesKHR*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->maintenance11) { enabledFeatureNames.emplace_back("maintenance11"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceExtendedFlagsFeaturesKHR>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceExtendedFlagsFeaturesKHR*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->extendedFlags) { enabledFeatureNames.emplace_back("extendedFlags"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceMaintenance12FeaturesKHR>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceMaintenance12FeaturesKHR*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->maintenance12) { enabledFeatureNames.emplace_back("maintenance12"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceTransformFeedbackFeaturesEXT>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceTransformFeedbackFeaturesEXT*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->transformFeedback) { enabledFeatureNames.emplace_back("transformFeedback"); }
                if(pFeatures->geometryStreams) { enabledFeatureNames.emplace_back("geometryStreams"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceCornerSampledImageFeaturesNV>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceCornerSampledImageFeaturesNV*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->cornerSampledImage) { enabledFeatureNames.emplace_back("cornerSampledImage"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceASTCDecodeFeaturesEXT>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceASTCDecodeFeaturesEXT*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->decodeModeSharedExponent) { enabledFeatureNames.emplace_back("decodeModeSharedExponent"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceConditionalRenderingFeaturesEXT>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceConditionalRenderingFeaturesEXT*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->conditionalRendering) { enabledFeatureNames.emplace_back("conditionalRendering"); }
                if(pFeatures->inheritedConditionalRendering) { enabledFeatureNames.emplace_back("inheritedConditionalRendering"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceDepthClipEnableFeaturesEXT>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceDepthClipEnableFeaturesEXT*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->depthClipEnable) { enabledFeatureNames.emplace_back("depthClipEnable"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceRelaxedLineRasterizationFeaturesIMG>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceRelaxedLineRasterizationFeaturesIMG*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->relaxedLineRasterization) { enabledFeatureNames.emplace_back("relaxedLineRasterization"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceGpaFeaturesAMD>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceGpaFeaturesAMD*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->perfCounters) { enabledFeatureNames.emplace_back("perfCounters"); }
                if(pFeatures->streamingPerfCounters) { enabledFeatureNames.emplace_back("streamingPerfCounters"); }
                if(pFeatures->sqThreadTracing) { enabledFeatureNames.emplace_back("sqThreadTracing"); }
                if(pFeatures->clockModes) { enabledFeatureNames.emplace_back("clockModes"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceDescriptorHeapFeaturesEXT>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceDescriptorHeapFeaturesEXT*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->descriptorHeap) { enabledFeatureNames.emplace_back("descriptorHeap"); }
                if(pFeatures->descriptorHeapCaptureReplay) { enabledFeatureNames.emplace_back("descriptorHeapCaptureReplay"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceBlendOperationAdvancedFeaturesEXT>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceBlendOperationAdvancedFeaturesEXT*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->advancedBlendCoherentOperations) { enabledFeatureNames.emplace_back("advancedBlendCoherentOperations"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceShaderSMBuiltinsFeaturesNV>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceShaderSMBuiltinsFeaturesNV*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->shaderSMBuiltins) { enabledFeatureNames.emplace_back("shaderSMBuiltins"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceShadingRateImageFeaturesNV>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceShadingRateImageFeaturesNV*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->shadingRateImage) { enabledFeatureNames.emplace_back("shadingRateImage"); }
                if(pFeatures->shadingRateCoarseSampleOrder) { enabledFeatureNames.emplace_back("shadingRateCoarseSampleOrder"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceRepresentativeFragmentTestFeaturesNV>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceRepresentativeFragmentTestFeaturesNV*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->representativeFragmentTest) { enabledFeatureNames.emplace_back("representativeFragmentTest"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceCooperativeMatrixConversionFeaturesQCOM>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceCooperativeMatrixConversionFeaturesQCOM*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->cooperativeMatrixConversion) { enabledFeatureNames.emplace_back("cooperativeMatrixConversion"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceElapsedTimerQueryFeaturesQCOM>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceElapsedTimerQueryFeaturesQCOM*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->elapsedTimerQuery) { enabledFeatureNames.emplace_back("elapsedTimerQuery"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceMeshShaderFeaturesNV>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceMeshShaderFeaturesNV*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->taskShader) { enabledFeatureNames.emplace_back("taskShader"); }
                if(pFeatures->meshShader) { enabledFeatureNames.emplace_back("meshShader"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceShaderImageFootprintFeaturesNV>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceShaderImageFootprintFeaturesNV*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->imageFootprint) { enabledFeatureNames.emplace_back("imageFootprint"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceExclusiveScissorFeaturesNV>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceExclusiveScissorFeaturesNV*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->exclusiveScissor) { enabledFeatureNames.emplace_back("exclusiveScissor"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDevicePresentTimingFeaturesEXT>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDevicePresentTimingFeaturesEXT*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->presentTiming) { enabledFeatureNames.emplace_back("presentTiming"); }
                if(pFeatures->presentAtAbsoluteTime) { enabledFeatureNames.emplace_back("presentAtAbsoluteTime"); }
                if(pFeatures->presentAtRelativeTime) { enabledFeatureNames.emplace_back("presentAtRelativeTime"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceShaderIntegerFunctions2FeaturesINTEL>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceShaderIntegerFunctions2FeaturesINTEL*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->shaderIntegerFunctions2) { enabledFeatureNames.emplace_back("shaderIntegerFunctions2"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceFragmentDensityMapFeaturesEXT>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceFragmentDensityMapFeaturesEXT*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->fragmentDensityMap) { enabledFeatureNames.emplace_back("fragmentDensityMap"); }
                if(pFeatures->fragmentDensityMapDynamic) { enabledFeatureNames.emplace_back("fragmentDensityMapDynamic"); }
                if(pFeatures->fragmentDensityMapNonSubsampledImages) { enabledFeatureNames.emplace_back("fragmentDensityMapNonSubsampledImages"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceCoherentMemoryFeaturesAMD>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceCoherentMemoryFeaturesAMD*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->deviceCoherentMemory) { enabledFeatureNames.emplace_back("deviceCoherentMemory"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceShaderImageAtomicInt64FeaturesEXT>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceShaderImageAtomicInt64FeaturesEXT*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->shaderImageInt64Atomics) { enabledFeatureNames.emplace_back("shaderImageInt64Atomics"); }
                if(pFeatures->sparseImageInt64Atomics) { enabledFeatureNames.emplace_back("sparseImageInt64Atomics"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceMemoryPriorityFeaturesEXT>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceMemoryPriorityFeaturesEXT*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->memoryPriority) { enabledFeatureNames.emplace_back("memoryPriority"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceDedicatedAllocationImageAliasingFeaturesNV>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceDedicatedAllocationImageAliasingFeaturesNV*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->dedicatedAllocationImageAliasing) { enabledFeatureNames.emplace_back("dedicatedAllocationImageAliasing"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceBufferDeviceAddressFeaturesEXT>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceBufferDeviceAddressFeaturesEXT*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->bufferDeviceAddress) { enabledFeatureNames.emplace_back("bufferDeviceAddress"); }
                if(pFeatures->bufferDeviceAddressCaptureReplay) { enabledFeatureNames.emplace_back("bufferDeviceAddressCaptureReplay"); }
                if(pFeatures->bufferDeviceAddressMultiDevice) { enabledFeatureNames.emplace_back("bufferDeviceAddressMultiDevice"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceCooperativeMatrixFeaturesNV>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceCooperativeMatrixFeaturesNV*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->cooperativeMatrix) { enabledFeatureNames.emplace_back("cooperativeMatrix"); }
                if(pFeatures->cooperativeMatrixRobustBufferAccess) { enabledFeatureNames.emplace_back("cooperativeMatrixRobustBufferAccess"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceCoverageReductionModeFeaturesNV>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceCoverageReductionModeFeaturesNV*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->coverageReductionMode) { enabledFeatureNames.emplace_back("coverageReductionMode"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceFragmentShaderInterlockFeaturesEXT>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceFragmentShaderInterlockFeaturesEXT*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->fragmentShaderSampleInterlock) { enabledFeatureNames.emplace_back("fragmentShaderSampleInterlock"); }
                if(pFeatures->fragmentShaderPixelInterlock) { enabledFeatureNames.emplace_back("fragmentShaderPixelInterlock"); }
                if(pFeatures->fragmentShaderShadingRateInterlock) { enabledFeatureNames.emplace_back("fragmentShaderShadingRateInterlock"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceYcbcrImageArraysFeaturesEXT>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceYcbcrImageArraysFeaturesEXT*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->ycbcrImageArrays) { enabledFeatureNames.emplace_back("ycbcrImageArrays"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceProvokingVertexFeaturesEXT>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceProvokingVertexFeaturesEXT*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->provokingVertexLast) { enabledFeatureNames.emplace_back("provokingVertexLast"); }
                if(pFeatures->transformFeedbackPreservesProvokingVertex) { enabledFeatureNames.emplace_back("transformFeedbackPreservesProvokingVertex"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceShaderAtomicFloatFeaturesEXT>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceShaderAtomicFloatFeaturesEXT*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->shaderBufferFloat32Atomics) { enabledFeatureNames.emplace_back("shaderBufferFloat32Atomics"); }
                if(pFeatures->shaderBufferFloat32AtomicAdd) { enabledFeatureNames.emplace_back("shaderBufferFloat32AtomicAdd"); }
                if(pFeatures->shaderBufferFloat64Atomics) { enabledFeatureNames.emplace_back("shaderBufferFloat64Atomics"); }
                if(pFeatures->shaderBufferFloat64AtomicAdd) { enabledFeatureNames.emplace_back("shaderBufferFloat64AtomicAdd"); }
                if(pFeatures->shaderSharedFloat32Atomics) { enabledFeatureNames.emplace_back("shaderSharedFloat32Atomics"); }
                if(pFeatures->shaderSharedFloat32AtomicAdd) { enabledFeatureNames.emplace_back("shaderSharedFloat32AtomicAdd"); }
                if(pFeatures->shaderSharedFloat64Atomics) { enabledFeatureNames.emplace_back("shaderSharedFloat64Atomics"); }
                if(pFeatures->shaderSharedFloat64AtomicAdd) { enabledFeatureNames.emplace_back("shaderSharedFloat64AtomicAdd"); }
                if(pFeatures->shaderImageFloat32Atomics) { enabledFeatureNames.emplace_back("shaderImageFloat32Atomics"); }
                if(pFeatures->shaderImageFloat32AtomicAdd) { enabledFeatureNames.emplace_back("shaderImageFloat32AtomicAdd"); }
                if(pFeatures->sparseImageFloat32Atomics) { enabledFeatureNames.emplace_back("sparseImageFloat32Atomics"); }
                if(pFeatures->sparseImageFloat32AtomicAdd) { enabledFeatureNames.emplace_back("sparseImageFloat32AtomicAdd"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceExtendedDynamicStateFeaturesEXT>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceExtendedDynamicStateFeaturesEXT*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->extendedDynamicState) { enabledFeatureNames.emplace_back("extendedDynamicState"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceMapMemoryPlacedFeaturesEXT>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceMapMemoryPlacedFeaturesEXT*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->memoryMapPlaced) { enabledFeatureNames.emplace_back("memoryMapPlaced"); }
                if(pFeatures->memoryMapRangePlaced) { enabledFeatureNames.emplace_back("memoryMapRangePlaced"); }
                if(pFeatures->memoryUnmapReserve) { enabledFeatureNames.emplace_back("memoryUnmapReserve"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceShaderAtomicFloat2FeaturesEXT>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceShaderAtomicFloat2FeaturesEXT*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->shaderBufferFloat16Atomics) { enabledFeatureNames.emplace_back("shaderBufferFloat16Atomics"); }
                if(pFeatures->shaderBufferFloat16AtomicAdd) { enabledFeatureNames.emplace_back("shaderBufferFloat16AtomicAdd"); }
                if(pFeatures->shaderBufferFloat16AtomicMinMax) { enabledFeatureNames.emplace_back("shaderBufferFloat16AtomicMinMax"); }
                if(pFeatures->shaderBufferFloat32AtomicMinMax) { enabledFeatureNames.emplace_back("shaderBufferFloat32AtomicMinMax"); }
                if(pFeatures->shaderBufferFloat64AtomicMinMax) { enabledFeatureNames.emplace_back("shaderBufferFloat64AtomicMinMax"); }
                if(pFeatures->shaderSharedFloat16Atomics) { enabledFeatureNames.emplace_back("shaderSharedFloat16Atomics"); }
                if(pFeatures->shaderSharedFloat16AtomicAdd) { enabledFeatureNames.emplace_back("shaderSharedFloat16AtomicAdd"); }
                if(pFeatures->shaderSharedFloat16AtomicMinMax) { enabledFeatureNames.emplace_back("shaderSharedFloat16AtomicMinMax"); }
                if(pFeatures->shaderSharedFloat32AtomicMinMax) { enabledFeatureNames.emplace_back("shaderSharedFloat32AtomicMinMax"); }
                if(pFeatures->shaderSharedFloat64AtomicMinMax) { enabledFeatureNames.emplace_back("shaderSharedFloat64AtomicMinMax"); }
                if(pFeatures->shaderImageFloat32AtomicMinMax) { enabledFeatureNames.emplace_back("shaderImageFloat32AtomicMinMax"); }
                if(pFeatures->sparseImageFloat32AtomicMinMax) { enabledFeatureNames.emplace_back("sparseImageFloat32AtomicMinMax"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceDeviceGeneratedCommandsFeaturesNV>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceDeviceGeneratedCommandsFeaturesNV*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->deviceGeneratedCommands) { enabledFeatureNames.emplace_back("deviceGeneratedCommands"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceInheritedViewportScissorFeaturesNV>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceInheritedViewportScissorFeaturesNV*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->inheritedViewportScissor2D) { enabledFeatureNames.emplace_back("inheritedViewportScissor2D"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceTexelBufferAlignmentFeaturesEXT>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceTexelBufferAlignmentFeaturesEXT*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->texelBufferAlignment) { enabledFeatureNames.emplace_back("texelBufferAlignment"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceDepthBiasControlFeaturesEXT>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceDepthBiasControlFeaturesEXT*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->depthBiasControl) { enabledFeatureNames.emplace_back("depthBiasControl"); }
                if(pFeatures->leastRepresentableValueForceUnormRepresentation) { enabledFeatureNames.emplace_back("leastRepresentableValueForceUnormRepresentation"); }
                if(pFeatures->floatRepresentation) { enabledFeatureNames.emplace_back("floatRepresentation"); }
                if(pFeatures->depthBiasExact) { enabledFeatureNames.emplace_back("depthBiasExact"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceDeviceMemoryReportFeaturesEXT>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceDeviceMemoryReportFeaturesEXT*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->deviceMemoryReport) { enabledFeatureNames.emplace_back("deviceMemoryReport"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceCustomBorderColorFeaturesEXT>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceCustomBorderColorFeaturesEXT*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->customBorderColors) { enabledFeatureNames.emplace_back("customBorderColors"); }
                if(pFeatures->customBorderColorWithoutFormat) { enabledFeatureNames.emplace_back("customBorderColorWithoutFormat"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceTextureCompressionASTC3DFeaturesEXT>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceTextureCompressionASTC3DFeaturesEXT*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->textureCompressionASTC_3D) { enabledFeatureNames.emplace_back("textureCompressionASTC_3D"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDevicePresentBarrierFeaturesNV>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDevicePresentBarrierFeaturesNV*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->presentBarrier) { enabledFeatureNames.emplace_back("presentBarrier"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceDiagnosticsConfigFeaturesNV>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceDiagnosticsConfigFeaturesNV*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->diagnosticsConfig) { enabledFeatureNames.emplace_back("diagnosticsConfig"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceQueuePerfHintFeaturesQCOM>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceQueuePerfHintFeaturesQCOM*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->queuePerfHint) { enabledFeatureNames.emplace_back("queuePerfHint"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceImageProcessing3FeaturesQCOM>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceImageProcessing3FeaturesQCOM*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->imageGatherLinear) { enabledFeatureNames.emplace_back("imageGatherLinear"); }
                if(pFeatures->imageGatherExtendedModes) { enabledFeatureNames.emplace_back("imageGatherExtendedModes"); }
                if(pFeatures->blockMatchExtendedClampToEdge) { enabledFeatureNames.emplace_back("blockMatchExtendedClampToEdge"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceShaderMultipleWaitQueuesFeaturesQCOM>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceShaderMultipleWaitQueuesFeaturesQCOM*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->shaderMultipleWaitQueues) { enabledFeatureNames.emplace_back("shaderMultipleWaitQueues"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceShaderSplitBarrierFeaturesEXT>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceShaderSplitBarrierFeaturesEXT*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->shaderSplitBarrier) { enabledFeatureNames.emplace_back("shaderSplitBarrier"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceTileShadingFeaturesQCOM>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceTileShadingFeaturesQCOM*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->tileShading) { enabledFeatureNames.emplace_back("tileShading"); }
                if(pFeatures->tileShadingFragmentStage) { enabledFeatureNames.emplace_back("tileShadingFragmentStage"); }
                if(pFeatures->tileShadingColorAttachments) { enabledFeatureNames.emplace_back("tileShadingColorAttachments"); }
                if(pFeatures->tileShadingDepthAttachments) { enabledFeatureNames.emplace_back("tileShadingDepthAttachments"); }
                if(pFeatures->tileShadingStencilAttachments) { enabledFeatureNames.emplace_back("tileShadingStencilAttachments"); }
                if(pFeatures->tileShadingInputAttachments) { enabledFeatureNames.emplace_back("tileShadingInputAttachments"); }
                if(pFeatures->tileShadingSampledAttachments) { enabledFeatureNames.emplace_back("tileShadingSampledAttachments"); }
                if(pFeatures->tileShadingPerTileDraw) { enabledFeatureNames.emplace_back("tileShadingPerTileDraw"); }
                if(pFeatures->tileShadingPerTileDispatch) { enabledFeatureNames.emplace_back("tileShadingPerTileDispatch"); }
                if(pFeatures->tileShadingDispatchTile) { enabledFeatureNames.emplace_back("tileShadingDispatchTile"); }
                if(pFeatures->tileShadingApron) { enabledFeatureNames.emplace_back("tileShadingApron"); }
                if(pFeatures->tileShadingAnisotropicApron) { enabledFeatureNames.emplace_back("tileShadingAnisotropicApron"); }
                if(pFeatures->tileShadingAtomicOps) { enabledFeatureNames.emplace_back("tileShadingAtomicOps"); }
                if(pFeatures->tileShadingImageProcessing) { enabledFeatureNames.emplace_back("tileShadingImageProcessing"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceDescriptorBufferFeaturesEXT>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceDescriptorBufferFeaturesEXT*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->descriptorBuffer) { enabledFeatureNames.emplace_back("descriptorBuffer"); }
                if(pFeatures->descriptorBufferCaptureReplay) { enabledFeatureNames.emplace_back("descriptorBufferCaptureReplay"); }
                if(pFeatures->descriptorBufferImageLayoutIgnored) { enabledFeatureNames.emplace_back("descriptorBufferImageLayoutIgnored"); }
                if(pFeatures->descriptorBufferPushDescriptors) { enabledFeatureNames.emplace_back("descriptorBufferPushDescriptors"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceGraphicsPipelineLibraryFeaturesEXT>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceGraphicsPipelineLibraryFeaturesEXT*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->graphicsPipelineLibrary) { enabledFeatureNames.emplace_back("graphicsPipelineLibrary"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceShaderEarlyAndLateFragmentTestsFeaturesAMD>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceShaderEarlyAndLateFragmentTestsFeaturesAMD*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->shaderEarlyAndLateFragmentTests) { enabledFeatureNames.emplace_back("shaderEarlyAndLateFragmentTests"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceFragmentShadingRateEnumsFeaturesNV>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceFragmentShadingRateEnumsFeaturesNV*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->fragmentShadingRateEnums) { enabledFeatureNames.emplace_back("fragmentShadingRateEnums"); }
                if(pFeatures->supersampleFragmentShadingRates) { enabledFeatureNames.emplace_back("supersampleFragmentShadingRates"); }
                if(pFeatures->noInvocationFragmentShadingRates) { enabledFeatureNames.emplace_back("noInvocationFragmentShadingRates"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceRayTracingMotionBlurFeaturesNV>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceRayTracingMotionBlurFeaturesNV*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->rayTracingMotionBlur) { enabledFeatureNames.emplace_back("rayTracingMotionBlur"); }
                if(pFeatures->rayTracingMotionBlurPipelineTraceRaysIndirect) { enabledFeatureNames.emplace_back("rayTracingMotionBlurPipelineTraceRaysIndirect"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceYcbcr2Plane444FormatsFeaturesEXT>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceYcbcr2Plane444FormatsFeaturesEXT*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->ycbcr2plane444Formats) { enabledFeatureNames.emplace_back("ycbcr2plane444Formats"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceFragmentDensityMap2FeaturesEXT>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceFragmentDensityMap2FeaturesEXT*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->fragmentDensityMapDeferred) { enabledFeatureNames.emplace_back("fragmentDensityMapDeferred"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceImageCompressionControlFeaturesEXT>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceImageCompressionControlFeaturesEXT*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->imageCompressionControl) { enabledFeatureNames.emplace_back("imageCompressionControl"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceAttachmentFeedbackLoopLayoutFeaturesEXT>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceAttachmentFeedbackLoopLayoutFeaturesEXT*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->attachmentFeedbackLoopLayout) { enabledFeatureNames.emplace_back("attachmentFeedbackLoopLayout"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDevice4444FormatsFeaturesEXT>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDevice4444FormatsFeaturesEXT*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->formatA4R4G4B4) { enabledFeatureNames.emplace_back("formatA4R4G4B4"); }
                if(pFeatures->formatA4B4G4R4) { enabledFeatureNames.emplace_back("formatA4B4G4R4"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceFaultFeaturesEXT>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceFaultFeaturesEXT*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->deviceFault) { enabledFeatureNames.emplace_back("deviceFault"); }
                if(pFeatures->deviceFaultVendorBinary) { enabledFeatureNames.emplace_back("deviceFaultVendorBinary"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceRasterizationOrderAttachmentAccessFeaturesEXT>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceRasterizationOrderAttachmentAccessFeaturesEXT*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->rasterizationOrderColorAttachmentAccess) { enabledFeatureNames.emplace_back("rasterizationOrderColorAttachmentAccess"); }
                if(pFeatures->rasterizationOrderDepthAttachmentAccess) { enabledFeatureNames.emplace_back("rasterizationOrderDepthAttachmentAccess"); }
                if(pFeatures->rasterizationOrderStencilAttachmentAccess) { enabledFeatureNames.emplace_back("rasterizationOrderStencilAttachmentAccess"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceRGBA10X6FormatsFeaturesEXT>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceRGBA10X6FormatsFeaturesEXT*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->formatRgba10x6WithoutYCbCrSampler) { enabledFeatureNames.emplace_back("formatRgba10x6WithoutYCbCrSampler"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceMutableDescriptorTypeFeaturesEXT>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceMutableDescriptorTypeFeaturesEXT*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->mutableDescriptorType) { enabledFeatureNames.emplace_back("mutableDescriptorType"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceVertexInputDynamicStateFeaturesEXT>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceVertexInputDynamicStateFeaturesEXT*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->vertexInputDynamicState) { enabledFeatureNames.emplace_back("vertexInputDynamicState"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceAddressBindingReportFeaturesEXT>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceAddressBindingReportFeaturesEXT*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->reportAddressBinding) { enabledFeatureNames.emplace_back("reportAddressBinding"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceDepthClipControlFeaturesEXT>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceDepthClipControlFeaturesEXT*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->depthClipControl) { enabledFeatureNames.emplace_back("depthClipControl"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDevicePrimitiveTopologyListRestartFeaturesEXT>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDevicePrimitiveTopologyListRestartFeaturesEXT*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->primitiveTopologyListRestart) { enabledFeatureNames.emplace_back("primitiveTopologyListRestart"); }
                if(pFeatures->primitiveTopologyPatchListRestart) { enabledFeatureNames.emplace_back("primitiveTopologyPatchListRestart"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceInvocationMaskFeaturesHUAWEI>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceInvocationMaskFeaturesHUAWEI*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->invocationMask) { enabledFeatureNames.emplace_back("invocationMask"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceExternalMemoryRDMAFeaturesNV>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceExternalMemoryRDMAFeaturesNV*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->externalMemoryRDMA) { enabledFeatureNames.emplace_back("externalMemoryRDMA"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceFrameBoundaryFeaturesEXT>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceFrameBoundaryFeaturesEXT*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->frameBoundary) { enabledFeatureNames.emplace_back("frameBoundary"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceMultisampledRenderToSingleSampledFeaturesEXT>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceMultisampledRenderToSingleSampledFeaturesEXT*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->multisampledRenderToSingleSampled) { enabledFeatureNames.emplace_back("multisampledRenderToSingleSampled"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceExtendedDynamicState2FeaturesEXT>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceExtendedDynamicState2FeaturesEXT*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->extendedDynamicState2) { enabledFeatureNames.emplace_back("extendedDynamicState2"); }
                if(pFeatures->extendedDynamicState2LogicOp) { enabledFeatureNames.emplace_back("extendedDynamicState2LogicOp"); }
                if(pFeatures->extendedDynamicState2PatchControlPoints) { enabledFeatureNames.emplace_back("extendedDynamicState2PatchControlPoints"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceColorWriteEnableFeaturesEXT>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceColorWriteEnableFeaturesEXT*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->colorWriteEnable) { enabledFeatureNames.emplace_back("colorWriteEnable"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDevicePrimitivesGeneratedQueryFeaturesEXT>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDevicePrimitivesGeneratedQueryFeaturesEXT*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->primitivesGeneratedQuery) { enabledFeatureNames.emplace_back("primitivesGeneratedQuery"); }
                if(pFeatures->primitivesGeneratedQueryWithRasterizerDiscard) { enabledFeatureNames.emplace_back("primitivesGeneratedQueryWithRasterizerDiscard"); }
                if(pFeatures->primitivesGeneratedQueryWithNonZeroStreams) { enabledFeatureNames.emplace_back("primitivesGeneratedQueryWithNonZeroStreams"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceVideoEncodeRgbConversionFeaturesVALVE>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceVideoEncodeRgbConversionFeaturesVALVE*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->videoEncodeRgbConversion) { enabledFeatureNames.emplace_back("videoEncodeRgbConversion"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceImageViewMinLodFeaturesEXT>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceImageViewMinLodFeaturesEXT*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->minLod) { enabledFeatureNames.emplace_back("minLod"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceMultiDrawFeaturesEXT>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceMultiDrawFeaturesEXT*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->multiDraw) { enabledFeatureNames.emplace_back("multiDraw"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceImage2DViewOf3DFeaturesEXT>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceImage2DViewOf3DFeaturesEXT*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->image2DViewOf3D) { enabledFeatureNames.emplace_back("image2DViewOf3D"); }
                if(pFeatures->sampler2DViewOf3D) { enabledFeatureNames.emplace_back("sampler2DViewOf3D"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceShaderTileImageFeaturesEXT>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceShaderTileImageFeaturesEXT*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->shaderTileImageColorReadAccess) { enabledFeatureNames.emplace_back("shaderTileImageColorReadAccess"); }
                if(pFeatures->shaderTileImageDepthReadAccess) { enabledFeatureNames.emplace_back("shaderTileImageDepthReadAccess"); }
                if(pFeatures->shaderTileImageStencilReadAccess) { enabledFeatureNames.emplace_back("shaderTileImageStencilReadAccess"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceOpacityMicromapFeaturesEXT>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceOpacityMicromapFeaturesEXT*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->micromap) { enabledFeatureNames.emplace_back("micromap"); }
                if(pFeatures->micromapCaptureReplay) { enabledFeatureNames.emplace_back("micromapCaptureReplay"); }
                if(pFeatures->micromapHostCommands) { enabledFeatureNames.emplace_back("micromapHostCommands"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceDisplacementMicromapFeaturesNV>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceDisplacementMicromapFeaturesNV*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->displacementMicromap) { enabledFeatureNames.emplace_back("displacementMicromap"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceClusterCullingShaderFeaturesHUAWEI>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceClusterCullingShaderFeaturesHUAWEI*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->clustercullingShader) { enabledFeatureNames.emplace_back("clustercullingShader"); }
                if(pFeatures->multiviewClusterCullingShader) { enabledFeatureNames.emplace_back("multiviewClusterCullingShader"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceClusterCullingShaderVrsFeaturesHUAWEI>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceClusterCullingShaderVrsFeaturesHUAWEI*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->clusterShadingRate) { enabledFeatureNames.emplace_back("clusterShadingRate"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceBorderColorSwizzleFeaturesEXT>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceBorderColorSwizzleFeaturesEXT*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->borderColorSwizzle) { enabledFeatureNames.emplace_back("borderColorSwizzle"); }
                if(pFeatures->borderColorSwizzleFromImage) { enabledFeatureNames.emplace_back("borderColorSwizzleFromImage"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDevicePageableDeviceLocalMemoryFeaturesEXT>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDevicePageableDeviceLocalMemoryFeaturesEXT*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->pageableDeviceLocalMemory) { enabledFeatureNames.emplace_back("pageableDeviceLocalMemory"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceSchedulingControlsFeaturesARM>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceSchedulingControlsFeaturesARM*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->schedulingControls) { enabledFeatureNames.emplace_back("schedulingControls"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceImageSlicedViewOf3DFeaturesEXT>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceImageSlicedViewOf3DFeaturesEXT*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->imageSlicedViewOf3D) { enabledFeatureNames.emplace_back("imageSlicedViewOf3D"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceDescriptorSetHostMappingFeaturesVALVE>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceDescriptorSetHostMappingFeaturesVALVE*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->descriptorSetHostMapping) { enabledFeatureNames.emplace_back("descriptorSetHostMapping"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceNonSeamlessCubeMapFeaturesEXT>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceNonSeamlessCubeMapFeaturesEXT*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->nonSeamlessCubeMap) { enabledFeatureNames.emplace_back("nonSeamlessCubeMap"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceRenderPassStripedFeaturesARM>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceRenderPassStripedFeaturesARM*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->renderPassStriped) { enabledFeatureNames.emplace_back("renderPassStriped"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceFragmentDensityMapOffsetFeaturesEXT>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceFragmentDensityMapOffsetFeaturesEXT*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->fragmentDensityMapOffset) { enabledFeatureNames.emplace_back("fragmentDensityMapOffset"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceDeviceGeneratedCommandsComputeFeaturesNV>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceDeviceGeneratedCommandsComputeFeaturesNV*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->deviceGeneratedCompute) { enabledFeatureNames.emplace_back("deviceGeneratedCompute"); }
                if(pFeatures->deviceGeneratedComputePipelines) { enabledFeatureNames.emplace_back("deviceGeneratedComputePipelines"); }
                if(pFeatures->deviceGeneratedComputeCaptureReplay) { enabledFeatureNames.emplace_back("deviceGeneratedComputeCaptureReplay"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceRayTracingLinearSweptSpheresFeaturesNV>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceRayTracingLinearSweptSpheresFeaturesNV*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->spheres) { enabledFeatureNames.emplace_back("spheres"); }
                if(pFeatures->linearSweptSpheres) { enabledFeatureNames.emplace_back("linearSweptSpheres"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceLinearColorAttachmentFeaturesNV>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceLinearColorAttachmentFeaturesNV*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->linearColorAttachment) { enabledFeatureNames.emplace_back("linearColorAttachment"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceImageCompressionControlSwapchainFeaturesEXT>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceImageCompressionControlSwapchainFeaturesEXT*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->imageCompressionControlSwapchain) { enabledFeatureNames.emplace_back("imageCompressionControlSwapchain"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceImageProcessingFeaturesQCOM>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceImageProcessingFeaturesQCOM*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->textureSampleWeighted) { enabledFeatureNames.emplace_back("textureSampleWeighted"); }
                if(pFeatures->textureBoxFilter) { enabledFeatureNames.emplace_back("textureBoxFilter"); }
                if(pFeatures->textureBlockMatch) { enabledFeatureNames.emplace_back("textureBlockMatch"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceNestedCommandBufferFeaturesEXT>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceNestedCommandBufferFeaturesEXT*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->nestedCommandBuffer) { enabledFeatureNames.emplace_back("nestedCommandBuffer"); }
                if(pFeatures->nestedCommandBufferRendering) { enabledFeatureNames.emplace_back("nestedCommandBufferRendering"); }
                if(pFeatures->nestedCommandBufferSimultaneousUse) { enabledFeatureNames.emplace_back("nestedCommandBufferSimultaneousUse"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceExtendedDynamicState3FeaturesEXT>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceExtendedDynamicState3FeaturesEXT*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->extendedDynamicState3TessellationDomainOrigin) { enabledFeatureNames.emplace_back("extendedDynamicState3TessellationDomainOrigin"); }
                if(pFeatures->extendedDynamicState3DepthClampEnable) { enabledFeatureNames.emplace_back("extendedDynamicState3DepthClampEnable"); }
                if(pFeatures->extendedDynamicState3PolygonMode) { enabledFeatureNames.emplace_back("extendedDynamicState3PolygonMode"); }
                if(pFeatures->extendedDynamicState3RasterizationSamples) { enabledFeatureNames.emplace_back("extendedDynamicState3RasterizationSamples"); }
                if(pFeatures->extendedDynamicState3SampleMask) { enabledFeatureNames.emplace_back("extendedDynamicState3SampleMask"); }
                if(pFeatures->extendedDynamicState3AlphaToCoverageEnable) { enabledFeatureNames.emplace_back("extendedDynamicState3AlphaToCoverageEnable"); }
                if(pFeatures->extendedDynamicState3AlphaToOneEnable) { enabledFeatureNames.emplace_back("extendedDynamicState3AlphaToOneEnable"); }
                if(pFeatures->extendedDynamicState3LogicOpEnable) { enabledFeatureNames.emplace_back("extendedDynamicState3LogicOpEnable"); }
                if(pFeatures->extendedDynamicState3ColorBlendEnable) { enabledFeatureNames.emplace_back("extendedDynamicState3ColorBlendEnable"); }
                if(pFeatures->extendedDynamicState3ColorBlendEquation) { enabledFeatureNames.emplace_back("extendedDynamicState3ColorBlendEquation"); }
                if(pFeatures->extendedDynamicState3ColorWriteMask) { enabledFeatureNames.emplace_back("extendedDynamicState3ColorWriteMask"); }
                if(pFeatures->extendedDynamicState3RasterizationStream) { enabledFeatureNames.emplace_back("extendedDynamicState3RasterizationStream"); }
                if(pFeatures->extendedDynamicState3ConservativeRasterizationMode) { enabledFeatureNames.emplace_back("extendedDynamicState3ConservativeRasterizationMode"); }
                if(pFeatures->extendedDynamicState3ExtraPrimitiveOverestimationSize) { enabledFeatureNames.emplace_back("extendedDynamicState3ExtraPrimitiveOverestimationSize"); }
                if(pFeatures->extendedDynamicState3DepthClipEnable) { enabledFeatureNames.emplace_back("extendedDynamicState3DepthClipEnable"); }
                if(pFeatures->extendedDynamicState3SampleLocationsEnable) { enabledFeatureNames.emplace_back("extendedDynamicState3SampleLocationsEnable"); }
                if(pFeatures->extendedDynamicState3ColorBlendAdvanced) { enabledFeatureNames.emplace_back("extendedDynamicState3ColorBlendAdvanced"); }
                if(pFeatures->extendedDynamicState3ProvokingVertexMode) { enabledFeatureNames.emplace_back("extendedDynamicState3ProvokingVertexMode"); }
                if(pFeatures->extendedDynamicState3LineRasterizationMode) { enabledFeatureNames.emplace_back("extendedDynamicState3LineRasterizationMode"); }
                if(pFeatures->extendedDynamicState3LineStippleEnable) { enabledFeatureNames.emplace_back("extendedDynamicState3LineStippleEnable"); }
                if(pFeatures->extendedDynamicState3DepthClipNegativeOneToOne) { enabledFeatureNames.emplace_back("extendedDynamicState3DepthClipNegativeOneToOne"); }
                if(pFeatures->extendedDynamicState3ViewportWScalingEnable) { enabledFeatureNames.emplace_back("extendedDynamicState3ViewportWScalingEnable"); }
                if(pFeatures->extendedDynamicState3ViewportSwizzle) { enabledFeatureNames.emplace_back("extendedDynamicState3ViewportSwizzle"); }
                if(pFeatures->extendedDynamicState3CoverageToColorEnable) { enabledFeatureNames.emplace_back("extendedDynamicState3CoverageToColorEnable"); }
                if(pFeatures->extendedDynamicState3CoverageToColorLocation) { enabledFeatureNames.emplace_back("extendedDynamicState3CoverageToColorLocation"); }
                if(pFeatures->extendedDynamicState3CoverageModulationMode) { enabledFeatureNames.emplace_back("extendedDynamicState3CoverageModulationMode"); }
                if(pFeatures->extendedDynamicState3CoverageModulationTableEnable) { enabledFeatureNames.emplace_back("extendedDynamicState3CoverageModulationTableEnable"); }
                if(pFeatures->extendedDynamicState3CoverageModulationTable) { enabledFeatureNames.emplace_back("extendedDynamicState3CoverageModulationTable"); }
                if(pFeatures->extendedDynamicState3CoverageReductionMode) { enabledFeatureNames.emplace_back("extendedDynamicState3CoverageReductionMode"); }
                if(pFeatures->extendedDynamicState3RepresentativeFragmentTestEnable) { enabledFeatureNames.emplace_back("extendedDynamicState3RepresentativeFragmentTestEnable"); }
                if(pFeatures->extendedDynamicState3ShadingRateImageEnable) { enabledFeatureNames.emplace_back("extendedDynamicState3ShadingRateImageEnable"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceSubpassMergeFeedbackFeaturesEXT>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceSubpassMergeFeedbackFeaturesEXT*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->subpassMergeFeedback) { enabledFeatureNames.emplace_back("subpassMergeFeedback"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceTensorFeaturesARM>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceTensorFeaturesARM*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->tensorNonPacked) { enabledFeatureNames.emplace_back("tensorNonPacked"); }
                if(pFeatures->shaderTensorAccess) { enabledFeatureNames.emplace_back("shaderTensorAccess"); }
                if(pFeatures->shaderStorageTensorArrayDynamicIndexing) { enabledFeatureNames.emplace_back("shaderStorageTensorArrayDynamicIndexing"); }
                if(pFeatures->shaderStorageTensorArrayNonUniformIndexing) { enabledFeatureNames.emplace_back("shaderStorageTensorArrayNonUniformIndexing"); }
                if(pFeatures->descriptorBindingStorageTensorUpdateAfterBind) { enabledFeatureNames.emplace_back("descriptorBindingStorageTensorUpdateAfterBind"); }
                if(pFeatures->tensors) { enabledFeatureNames.emplace_back("tensors"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceDescriptorBufferTensorFeaturesARM>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceDescriptorBufferTensorFeaturesARM*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->descriptorBufferTensorDescriptors) { enabledFeatureNames.emplace_back("descriptorBufferTensorDescriptors"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceShaderModuleIdentifierFeaturesEXT>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceShaderModuleIdentifierFeaturesEXT*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->shaderModuleIdentifier) { enabledFeatureNames.emplace_back("shaderModuleIdentifier"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceOpticalFlowFeaturesNV>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceOpticalFlowFeaturesNV*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->opticalFlow) { enabledFeatureNames.emplace_back("opticalFlow"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceLegacyDitheringFeaturesEXT>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceLegacyDitheringFeaturesEXT*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->legacyDithering) { enabledFeatureNames.emplace_back("legacyDithering"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceExternalFormatResolveFeaturesANDROID>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceExternalFormatResolveFeaturesANDROID*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->externalFormatResolve) { enabledFeatureNames.emplace_back("externalFormatResolve"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceAntiLagFeaturesAMD>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceAntiLagFeaturesAMD*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->antiLag) { enabledFeatureNames.emplace_back("antiLag"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceShaderObjectFeaturesEXT>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceShaderObjectFeaturesEXT*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->shaderObject) { enabledFeatureNames.emplace_back("shaderObject"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceTilePropertiesFeaturesQCOM>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceTilePropertiesFeaturesQCOM*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->tileProperties) { enabledFeatureNames.emplace_back("tileProperties"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceAmigoProfilingFeaturesSEC>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceAmigoProfilingFeaturesSEC*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->amigoProfiling) { enabledFeatureNames.emplace_back("amigoProfiling"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceMultiviewPerViewViewportsFeaturesQCOM>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceMultiviewPerViewViewportsFeaturesQCOM*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->multiviewPerViewViewports) { enabledFeatureNames.emplace_back("multiviewPerViewViewports"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceRayTracingInvocationReorderFeaturesNV>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceRayTracingInvocationReorderFeaturesNV*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->rayTracingInvocationReorder) { enabledFeatureNames.emplace_back("rayTracingInvocationReorder"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceCooperativeVectorFeaturesNV>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceCooperativeVectorFeaturesNV*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->cooperativeVector) { enabledFeatureNames.emplace_back("cooperativeVector"); }
                if(pFeatures->cooperativeVectorTraining) { enabledFeatureNames.emplace_back("cooperativeVectorTraining"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceExtendedSparseAddressSpaceFeaturesNV>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceExtendedSparseAddressSpaceFeaturesNV*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->extendedSparseAddressSpace) { enabledFeatureNames.emplace_back("extendedSparseAddressSpace"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceLegacyVertexAttributesFeaturesEXT>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceLegacyVertexAttributesFeaturesEXT*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->legacyVertexAttributes) { enabledFeatureNames.emplace_back("legacyVertexAttributes"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceShaderCoreBuiltinsFeaturesARM>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceShaderCoreBuiltinsFeaturesARM*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->shaderCoreBuiltins) { enabledFeatureNames.emplace_back("shaderCoreBuiltins"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceDynamicRenderingUnusedAttachmentsFeaturesEXT>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceDynamicRenderingUnusedAttachmentsFeaturesEXT*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->dynamicRenderingUnusedAttachments) { enabledFeatureNames.emplace_back("dynamicRenderingUnusedAttachments"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceDataGraphFeaturesARM>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceDataGraphFeaturesARM*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->dataGraph) { enabledFeatureNames.emplace_back("dataGraph"); }
                if(pFeatures->dataGraphUpdateAfterBind) { enabledFeatureNames.emplace_back("dataGraphUpdateAfterBind"); }
                if(pFeatures->dataGraphSpecializationConstants) { enabledFeatureNames.emplace_back("dataGraphSpecializationConstants"); }
                if(pFeatures->dataGraphDescriptorBuffer) { enabledFeatureNames.emplace_back("dataGraphDescriptorBuffer"); }
                if(pFeatures->dataGraphShaderModule) { enabledFeatureNames.emplace_back("dataGraphShaderModule"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceMultiviewPerViewRenderAreasFeaturesQCOM>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceMultiviewPerViewRenderAreasFeaturesQCOM*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->multiviewPerViewRenderAreas) { enabledFeatureNames.emplace_back("multiviewPerViewRenderAreas"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDevicePerStageDescriptorSetFeaturesNV>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDevicePerStageDescriptorSetFeaturesNV*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->perStageDescriptorSet) { enabledFeatureNames.emplace_back("perStageDescriptorSet"); }
                if(pFeatures->dynamicPipelineLayout) { enabledFeatureNames.emplace_back("dynamicPipelineLayout"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceImageProcessing2FeaturesQCOM>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceImageProcessing2FeaturesQCOM*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->textureBlockMatch2) { enabledFeatureNames.emplace_back("textureBlockMatch2"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceCubicWeightsFeaturesQCOM>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceCubicWeightsFeaturesQCOM*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->selectableCubicWeights) { enabledFeatureNames.emplace_back("selectableCubicWeights"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceYcbcrDegammaFeaturesQCOM>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceYcbcrDegammaFeaturesQCOM*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->ycbcrDegamma) { enabledFeatureNames.emplace_back("ycbcrDegamma"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceCubicClampFeaturesQCOM>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceCubicClampFeaturesQCOM*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->cubicRangeClamp) { enabledFeatureNames.emplace_back("cubicRangeClamp"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceAttachmentFeedbackLoopDynamicStateFeaturesEXT>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceAttachmentFeedbackLoopDynamicStateFeaturesEXT*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->attachmentFeedbackLoopDynamicState) { enabledFeatureNames.emplace_back("attachmentFeedbackLoopDynamicState"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceDescriptorPoolOverallocationFeaturesNV>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceDescriptorPoolOverallocationFeaturesNV*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->descriptorPoolOverallocation) { enabledFeatureNames.emplace_back("descriptorPoolOverallocation"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceTileMemoryHeapFeaturesQCOM>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceTileMemoryHeapFeaturesQCOM*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->tileMemoryHeap) { enabledFeatureNames.emplace_back("tileMemoryHeap"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceMemoryDecompressionFeaturesEXT>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceMemoryDecompressionFeaturesEXT*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->memoryDecompression) { enabledFeatureNames.emplace_back("memoryDecompression"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceRawAccessChainsFeaturesNV>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceRawAccessChainsFeaturesNV*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->shaderRawAccessChains) { enabledFeatureNames.emplace_back("shaderRawAccessChains"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceCommandBufferInheritanceFeaturesNV>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceCommandBufferInheritanceFeaturesNV*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->commandBufferInheritance) { enabledFeatureNames.emplace_back("commandBufferInheritance"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceShaderAtomicFloat16VectorFeaturesNV>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceShaderAtomicFloat16VectorFeaturesNV*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->shaderFloat16VectorAtomics) { enabledFeatureNames.emplace_back("shaderFloat16VectorAtomics"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceShaderReplicatedCompositesFeaturesEXT>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceShaderReplicatedCompositesFeaturesEXT*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->shaderReplicatedComposites) { enabledFeatureNames.emplace_back("shaderReplicatedComposites"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceShaderFloat8FeaturesEXT>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceShaderFloat8FeaturesEXT*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->shaderFloat8) { enabledFeatureNames.emplace_back("shaderFloat8"); }
                if(pFeatures->shaderFloat8CooperativeMatrix) { enabledFeatureNames.emplace_back("shaderFloat8CooperativeMatrix"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceRayTracingValidationFeaturesNV>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceRayTracingValidationFeaturesNV*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->rayTracingValidation) { enabledFeatureNames.emplace_back("rayTracingValidation"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDevicePartitionedAccelerationStructureFeaturesNV>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDevicePartitionedAccelerationStructureFeaturesNV*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->partitionedAccelerationStructure) { enabledFeatureNames.emplace_back("partitionedAccelerationStructure"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceDeviceGeneratedCommandsFeaturesEXT>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceDeviceGeneratedCommandsFeaturesEXT*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->deviceGeneratedCommands) { enabledFeatureNames.emplace_back("deviceGeneratedCommands"); }
                if(pFeatures->dynamicGeneratedPipelineLayout) { enabledFeatureNames.emplace_back("dynamicGeneratedPipelineLayout"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceImageAlignmentControlFeaturesMESA>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceImageAlignmentControlFeaturesMESA*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->imageAlignmentControl) { enabledFeatureNames.emplace_back("imageAlignmentControl"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDevicePushConstantBankFeaturesNV>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDevicePushConstantBankFeaturesNV*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->pushConstantBank) { enabledFeatureNames.emplace_back("pushConstantBank"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceRayTracingInvocationReorderFeaturesEXT>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceRayTracingInvocationReorderFeaturesEXT*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->rayTracingInvocationReorder) { enabledFeatureNames.emplace_back("rayTracingInvocationReorder"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceDepthClampControlFeaturesEXT>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceDepthClampControlFeaturesEXT*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->depthClampControl) { enabledFeatureNames.emplace_back("depthClampControl"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceHdrVividFeaturesHUAWEI>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceHdrVividFeaturesHUAWEI*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->hdrVivid) { enabledFeatureNames.emplace_back("hdrVivid"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceCooperativeMatrix2FeaturesNV>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceCooperativeMatrix2FeaturesNV*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->cooperativeMatrixWorkgroupScope) { enabledFeatureNames.emplace_back("cooperativeMatrixWorkgroupScope"); }
                if(pFeatures->cooperativeMatrixFlexibleDimensions) { enabledFeatureNames.emplace_back("cooperativeMatrixFlexibleDimensions"); }
                if(pFeatures->cooperativeMatrixReductions) { enabledFeatureNames.emplace_back("cooperativeMatrixReductions"); }
                if(pFeatures->cooperativeMatrixConversions) { enabledFeatureNames.emplace_back("cooperativeMatrixConversions"); }
                if(pFeatures->cooperativeMatrixPerElementOperations) { enabledFeatureNames.emplace_back("cooperativeMatrixPerElementOperations"); }
                if(pFeatures->cooperativeMatrixTensorAddressing) { enabledFeatureNames.emplace_back("cooperativeMatrixTensorAddressing"); }
                if(pFeatures->cooperativeMatrixBlockLoads) { enabledFeatureNames.emplace_back("cooperativeMatrixBlockLoads"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDevicePipelineOpacityMicromapFeaturesARM>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDevicePipelineOpacityMicromapFeaturesARM*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->pipelineOpacityMicromap) { enabledFeatureNames.emplace_back("pipelineOpacityMicromap"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDevicePerformanceCountersByRegionFeaturesARM>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDevicePerformanceCountersByRegionFeaturesARM*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->performanceCountersByRegion) { enabledFeatureNames.emplace_back("performanceCountersByRegion"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceVertexAttributeRobustnessFeaturesEXT>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceVertexAttributeRobustnessFeaturesEXT*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->vertexAttributeRobustness) { enabledFeatureNames.emplace_back("vertexAttributeRobustness"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceFormatPackFeaturesARM>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceFormatPackFeaturesARM*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->formatPack) { enabledFeatureNames.emplace_back("formatPack"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceFragmentDensityMapLayeredFeaturesVALVE>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceFragmentDensityMapLayeredFeaturesVALVE*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->fragmentDensityMapLayered) { enabledFeatureNames.emplace_back("fragmentDensityMapLayered"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDevicePresentMeteringFeaturesNV>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDevicePresentMeteringFeaturesNV*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->presentMetering) { enabledFeatureNames.emplace_back("presentMetering"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceMultisampledRenderToSwapchainFeaturesEXT>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceMultisampledRenderToSwapchainFeaturesEXT*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->multisampledRenderToSwapchain) { enabledFeatureNames.emplace_back("multisampledRenderToSwapchain"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceZeroInitializeDeviceMemoryFeaturesEXT>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceZeroInitializeDeviceMemoryFeaturesEXT*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->zeroInitializeDeviceMemory) { enabledFeatureNames.emplace_back("zeroInitializeDeviceMemory"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceShader64BitIndexingFeaturesEXT>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceShader64BitIndexingFeaturesEXT*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->shader64BitIndexing) { enabledFeatureNames.emplace_back("shader64BitIndexing"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceCustomResolveFeaturesEXT>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceCustomResolveFeaturesEXT*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->customResolve) { enabledFeatureNames.emplace_back("customResolve"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceDataGraphModelFeaturesQCOM>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceDataGraphModelFeaturesQCOM*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->dataGraphModel) { enabledFeatureNames.emplace_back("dataGraphModel"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceDataGraphOpticalFlowFeaturesARM>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceDataGraphOpticalFlowFeaturesARM*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->dataGraphOpticalFlow) { enabledFeatureNames.emplace_back("dataGraphOpticalFlow"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceShaderLongVectorFeaturesEXT>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceShaderLongVectorFeaturesEXT*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->longVector) { enabledFeatureNames.emplace_back("longVector"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDevicePipelineCacheIncrementalModeFeaturesSEC>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDevicePipelineCacheIncrementalModeFeaturesSEC*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->pipelineCacheIncrementalMode) { enabledFeatureNames.emplace_back("pipelineCacheIncrementalMode"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceShaderUniformBufferUnsizedArrayFeaturesEXT>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceShaderUniformBufferUnsizedArrayFeaturesEXT*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->shaderUniformBufferUnsizedArray) { enabledFeatureNames.emplace_back("shaderUniformBufferUnsizedArray"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceComputeOccupancyPriorityFeaturesNV>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceComputeOccupancyPriorityFeaturesNV*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->computeOccupancyPriority) { enabledFeatureNames.emplace_back("computeOccupancyPriority"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceMultiLevelAccelerationStructureFeaturesAMDX>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceMultiLevelAccelerationStructureFeaturesAMDX*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->multiLevelAccelerationStructure) { enabledFeatureNames.emplace_back("multiLevelAccelerationStructure"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceCooperativeMatrixMaintenance1FeaturesEXT>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceCooperativeMatrixMaintenance1FeaturesEXT*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->cooperativeMatrixProperties2) { enabledFeatureNames.emplace_back("cooperativeMatrixProperties2"); }
                if(pFeatures->cooperativeMatrixReductions) { enabledFeatureNames.emplace_back("cooperativeMatrixReductions"); }
                if(pFeatures->cooperativeMatrixConversions) { enabledFeatureNames.emplace_back("cooperativeMatrixConversions"); }
                if(pFeatures->cooperativeMatrixPerElementOperations) { enabledFeatureNames.emplace_back("cooperativeMatrixPerElementOperations"); }
                if(pFeatures->cooperativeMatrixGetCoordinate) { enabledFeatureNames.emplace_back("cooperativeMatrixGetCoordinate"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceShaderSubgroupPartitionedFeaturesEXT>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceShaderSubgroupPartitionedFeaturesEXT*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->shaderSubgroupPartitioned) { enabledFeatureNames.emplace_back("shaderSubgroupPartitioned"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceCooperativeMatrixLayoutsFeaturesARM>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceCooperativeMatrixLayoutsFeaturesARM*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->cooperativeMatrixArmLayouts) { enabledFeatureNames.emplace_back("cooperativeMatrixArmLayouts"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceShaderOCPMicroscalingTypesFeaturesEXT>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceShaderOCPMicroscalingTypesFeaturesEXT*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->shaderFloat4) { enabledFeatureNames.emplace_back("shaderFloat4"); }
                if(pFeatures->shaderFloat6) { enabledFeatureNames.emplace_back("shaderFloat6"); }
                if(pFeatures->shaderFloat8UnsignedE8M0) { enabledFeatureNames.emplace_back("shaderFloat8UnsignedE8M0"); }
                if(pFeatures->shaderMXInt8) { enabledFeatureNames.emplace_back("shaderMXInt8"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceShaderMixedFloatDotProductFeaturesVALVE>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceShaderMixedFloatDotProductFeaturesVALVE*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->shaderMixedFloatDotProductFloat16AccFloat32) { enabledFeatureNames.emplace_back("shaderMixedFloatDotProductFloat16AccFloat32"); }
                if(pFeatures->shaderMixedFloatDotProductFloat16AccFloat16) { enabledFeatureNames.emplace_back("shaderMixedFloatDotProductFloat16AccFloat16"); }
                if(pFeatures->shaderMixedFloatDotProductBFloat16Acc) { enabledFeatureNames.emplace_back("shaderMixedFloatDotProductBFloat16Acc"); }
                if(pFeatures->shaderMixedFloatDotProductFloat8AccFloat32) { enabledFeatureNames.emplace_back("shaderMixedFloatDotProductFloat8AccFloat32"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceThrottleHintFeaturesSEC>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceThrottleHintFeaturesSEC*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->throttleHint) { enabledFeatureNames.emplace_back("throttleHint"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceDataGraphNeuralAcceleratorStatisticsFeaturesARM>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceDataGraphNeuralAcceleratorStatisticsFeaturesARM*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->dataGraphNeuralAcceleratorStatistics) { enabledFeatureNames.emplace_back("dataGraphNeuralAcceleratorStatistics"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceExternalSemaphoreDrmSyncobjFeaturesEXT>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceExternalSemaphoreDrmSyncobjFeaturesEXT*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->externalSemaphoreDrmSyncobj) { enabledFeatureNames.emplace_back("externalSemaphoreDrmSyncobj"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDevicePrimitiveRestartIndexFeaturesEXT>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDevicePrimitiveRestartIndexFeaturesEXT*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->primitiveRestartIndex) { enabledFeatureNames.emplace_back("primitiveRestartIndex"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceVertexAddressBindingUnrestrictedFeaturesEXT>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceVertexAddressBindingUnrestrictedFeaturesEXT*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->vertexAddressBindingUnrestricted) { enabledFeatureNames.emplace_back("vertexAddressBindingUnrestricted"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceImageTilingControlFeaturesEXT>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceImageTilingControlFeaturesEXT*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->imageTilingControl) { enabledFeatureNames.emplace_back("imageTilingControl"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceCooperativeMatrixDecodeVectorFeaturesNV>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceCooperativeMatrixDecodeVectorFeaturesNV*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->cooperativeMatrixDecodeVector) { enabledFeatureNames.emplace_back("cooperativeMatrixDecodeVector"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceCooperativeVectorFeaturesEXT>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceCooperativeVectorFeaturesEXT*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->cooperativeVector) { enabledFeatureNames.emplace_back("cooperativeVector"); }
                if(pFeatures->cooperativeVectorTraining) { enabledFeatureNames.emplace_back("cooperativeVectorTraining"); }
                if(pFeatures->cooperativeVectorRobustBufferAccess) { enabledFeatureNames.emplace_back("cooperativeVectorRobustBufferAccess"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceShaderEarlyAndLateFragmentTestsFeaturesEXT>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceShaderEarlyAndLateFragmentTestsFeaturesEXT*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->shaderEarlyAndLateFragmentTests) { enabledFeatureNames.emplace_back("shaderEarlyAndLateFragmentTests"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDevicePrivateDataBaseHandleFeaturesNV>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDevicePrivateDataBaseHandleFeaturesNV*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->privateDataBaseHandle) { enabledFeatureNames.emplace_back("privateDataBaseHandle"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceBufferDeviceAddressAllocationAlignmentFeaturesVALVE>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceBufferDeviceAddressAllocationAlignmentFeaturesVALVE*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->bufferDeviceAddressAllocationAlignment) { enabledFeatureNames.emplace_back("bufferDeviceAddressAllocationAlignment"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceYcbcrImageMipmapsFeaturesNV>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceYcbcrImageMipmapsFeaturesNV*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->ycbcrImageMipmaps) { enabledFeatureNames.emplace_back("ycbcrImageMipmaps"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceHdrSmpteSt209450FeaturesGOOGLE>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceHdrSmpteSt209450FeaturesGOOGLE*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->hdrSmpteSt209450) { enabledFeatureNames.emplace_back("hdrSmpteSt209450"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceAccelerationStructureFeaturesKHR>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceAccelerationStructureFeaturesKHR*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->accelerationStructure) { enabledFeatureNames.emplace_back("accelerationStructure"); }
                if(pFeatures->accelerationStructureCaptureReplay) { enabledFeatureNames.emplace_back("accelerationStructureCaptureReplay"); }
                if(pFeatures->accelerationStructureIndirectBuild) { enabledFeatureNames.emplace_back("accelerationStructureIndirectBuild"); }
                if(pFeatures->accelerationStructureHostCommands) { enabledFeatureNames.emplace_back("accelerationStructureHostCommands"); }
                if(pFeatures->descriptorBindingAccelerationStructureUpdateAfterBind) { enabledFeatureNames.emplace_back("descriptorBindingAccelerationStructureUpdateAfterBind"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceRayTracingPipelineFeaturesKHR>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceRayTracingPipelineFeaturesKHR*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->rayTracingPipeline) { enabledFeatureNames.emplace_back("rayTracingPipeline"); }
                if(pFeatures->rayTracingPipelineShaderGroupHandleCaptureReplay) { enabledFeatureNames.emplace_back("rayTracingPipelineShaderGroupHandleCaptureReplay"); }
                if(pFeatures->rayTracingPipelineShaderGroupHandleCaptureReplayMixed) { enabledFeatureNames.emplace_back("rayTracingPipelineShaderGroupHandleCaptureReplayMixed"); }
                if(pFeatures->rayTracingPipelineTraceRaysIndirect) { enabledFeatureNames.emplace_back("rayTracingPipelineTraceRaysIndirect"); }
                if(pFeatures->rayTraversalPrimitiveCulling) { enabledFeatureNames.emplace_back("rayTraversalPrimitiveCulling"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceRayQueryFeaturesKHR>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceRayQueryFeaturesKHR*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->rayQuery) { enabledFeatureNames.emplace_back("rayQuery"); }
                // clang-format on
                break;
            }
            case gfxrecon::util::GetSType<VkPhysicalDeviceMeshShaderFeaturesEXT>():
            {
                // clang-format off
                const auto* pFeatures = reinterpret_cast<const Decoded_VkPhysicalDeviceMeshShaderFeaturesEXT*>(header)->decoded_value;
                if (pFeatures == nullptr) { break; }
                if(pFeatures->taskShader) { enabledFeatureNames.emplace_back("taskShader"); }
                if(pFeatures->meshShader) { enabledFeatureNames.emplace_back("meshShader"); }
                if(pFeatures->multiviewMeshShader) { enabledFeatureNames.emplace_back("multiviewMeshShader"); }
                if(pFeatures->primitiveFragmentShadingRateMeshShader) { enabledFeatureNames.emplace_back("primitiveFragmentShadingRateMeshShader"); }
                if(pFeatures->meshShaderQueries) { enabledFeatureNames.emplace_back("meshShaderQueries"); }
                // clang-format on
                break;
            }
            default:
            {
                LogUnsupportedPNext(*header->sType);
                break;
            }
        }
        pnext = header->pNext;
    }
}

GFXRECON_END_NAMESPACE(decode)
GFXRECON_END_NAMESPACE(gfxrecon)
