/********************************************************************************
    Copyright 2023-2026 The Sokatoa Project Authors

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

#ifdef _MSC_VER
// Suppress a false warning on "if (semaphoreType == VK_SEMAPHORE_TYPE_TIMELINE)" in Process_vkCreateSemaphore
// The warning needs to be disabled here before Vulkan headers are included; we can't suppress it in that function.
#pragma warning(disable : 26813)
#endif

#include "vulkan_sqlite_consumer_ext.h"
#include "vulkan_sqlite_consumer_tables.h"

#include "sqlite_utils.h"

#include "vulkan/vulkan.h"

#include "decode/consumer_utils.h"
#include "generated/generated_vulkan_enum_to_string.h"
#include "graphics/vulkan_struct_deep_copy.h"

#include <memory>
#include <vector>
#include <unordered_map>
#include <optional>
#include <string>
#include <cstdint>
#include <cstring>

// Add the GFXR ID in the log message.
// Example output:
// 2026-02-09T23:39:28.029Z root WARN [gfxrecon] WARNING - SQLite Consumer - <4087>-Failed to find queue, no queue data
#define LOG_CMD_WARNING(message, ...) GFXRECON_SQLITE_LOG_WARNING_AT(callInfo.index, message, ##__VA_ARGS__);
GFXRECON_BEGIN_NAMESPACE(gfxrecon)
GFXRECON_BEGIN_NAMESPACE(decode)

#define CREATE_COMMAND_BUFFER_INSTANCE_ID()                                                                         \
    auto commandBufferRecordingIdOpt = context.GetCommandBufferRecordingId(args.commandBuffer);                     \
    if (!commandBufferRecordingIdOpt)                                                                               \
    {                                                                                                               \
        LOG_CMD_WARNING(                                                                                            \
            "Null command buffer recording not allowed for command buffer with handle %" PRIu64, args.commandBuffer \
        );                                                                                                          \
        return;                                                                                                     \
    }                                                                                                               \
    auto commandBufferRecordingId = commandBufferRecordingIdOpt.value()

// Requires prior call to CREATE_COMMAND_BUFFER_INSTANCE_ID().
// Declares renderPassRecordingId, renderSubpassRecordingId, dynamicRenderPassRecordingId as std::optional<int64_t>.
#define GET_COMMAND_BUFFER_RENDERPASS_SCOPE()                                                                     \
    std::optional<int64_t> renderPassRecordingId = std::nullopt;                                                  \
    std::optional<int64_t> renderSubpassRecordingId = std::nullopt;                                               \
    std::optional<int64_t> dynamicRenderPassRecordingId = std::nullopt;                                           \
    {                                                                                                             \
        auto _rpIter = context.commandBufferHandleToRenderPassRecordingIdStack.find(ToInt64(args.commandBuffer)); \
        if (_rpIter != context.commandBufferHandleToRenderPassRecordingIdStack.end() && !_rpIter->second.empty()) \
        {                                                                                                         \
            auto _rpTop = _rpIter->second.top();                                                                  \
            renderPassRecordingId = _rpTop;                                                                       \
            auto _subpassIter = context.renderPassRecordingIdToRenderSubpassRecordingId.find(_rpTop);             \
            if (_subpassIter != context.renderPassRecordingIdToRenderSubpassRecordingId.end())                    \
            {                                                                                                     \
                renderSubpassRecordingId = _subpassIter->second;                                                  \
            }                                                                                                     \
        }                                                                                                         \
        auto _drpIter =                                                                                           \
            context.commandBufferHandleToDynamicRenderPassRecordingIdStack.find(ToInt64(args.commandBuffer));     \
        if (_drpIter != context.commandBufferHandleToDynamicRenderPassRecordingIdStack.end() &&                   \
            !_drpIter->second.empty())                                                                            \
        {                                                                                                         \
            dynamicRenderPassRecordingId = _drpIter->second.top();                                                \
        }                                                                                                         \
    }

VulkanSqliteConsumerExt::VulkanSqliteConsumerExt(sqlite3* db) : VulkanSqliteConsumer(db)
{
    // base tables created in VulkanSqliteConsumerBase
    CreateAdvancedTables(db);

    // base prepared statements created in VulkanSqliteConsumerBase
    statements.CreateAdvancedPreparedStatements();
}

// special handling override functions

void VulkanSqliteConsumerExt::Process_vkSetDebugUtilsObjectNameEXT(
    const ApiCallInfo& callInfo, args::SetDebugUtilsObjectNameEXT& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkSetDebugUtilsObjectNameEXT(callInfo, args);

    auto [nameInfoValid, nameInfo] = GetMetaStructPointer(&args.pNameInfo);
    if (!nameInfoValid)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to set debug object name, invalid pNameInfo struct");
        }
        return;
    }

    LogUnsupportedPNext(nameInfo->pNext);

    auto objectHandle = ToInt64(static_cast<format::HandleId>(nameInfo->objectHandle));
    auto objectType = nameInfo->decoded_value->objectType;
    std::string objectName = nameInfo->decoded_value->pObjectName ? nameInfo->decoded_value->pObjectName : "";
    statements.InsertDebugName(
        objectName, objectHandle, static_cast<int64_t>(objectType), std::nullopt, args.device, this->block_index_
    );
}

void VulkanSqliteConsumerExt::Process_vkSetDebugUtilsObjectTagEXT(
    const ApiCallInfo& callInfo, args::SetDebugUtilsObjectTagEXT& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkSetDebugUtilsObjectTagEXT(callInfo, args);

    auto [tagInfoValid, tagInfo] = GetMetaStructPointer(&args.pTagInfo);
    if (!tagInfoValid)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to set debug object tag, invalid pTagInfo struct");
        }
        return;
    }

    LogUnsupportedPNext(tagInfo->pNext);

    auto objectHandle = ToInt64(static_cast<format::HandleId>(tagInfo->objectHandle));
    auto objectType = tagInfo->decoded_value->objectType;
    auto tagName = tagInfo->decoded_value->tagName;
    auto tagSize = tagInfo->decoded_value->tagSize;
    // TODO handle binary tag data
    statements.InsertDebugTag(
        tagName, tagSize, objectHandle, static_cast<int64_t>(objectType), std::nullopt, args.device, this->block_index_
    );
}

void VulkanSqliteConsumerExt::Process_vkQueueBeginDebugUtilsLabelEXT(
    const ApiCallInfo& callInfo, args::QueueBeginDebugUtilsLabelEXT& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkQueueBeginDebugUtilsLabelEXT(callInfo, args);

    auto [labelInfoValid, labelInfo] = GetMetaStructPointer(&args.pLabelInfo);
    if (!labelInfoValid)
    {
        LOG_CMD_WARNING("Failed to begin queue debug label, invalid pLabelInfo struct");
        return;
    }

    LogUnsupportedPNext(labelInfo->pNext);

    auto& color = labelInfo->decoded_value->color;
    std::string name = labelInfo->decoded_value->pLabelName ? labelInfo->decoded_value->pLabelName : "";
    statements.InsertDebugLabelQueueBegin(args.queue, name, color, this->block_index_);
}

void VulkanSqliteConsumerExt::Process_vkQueueEndDebugUtilsLabelEXT(
    const ApiCallInfo& callInfo, args::QueueEndDebugUtilsLabelEXT& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkQueueEndDebugUtilsLabelEXT(callInfo, args);

    auto stackIter = context.queueHandleToDebugLabelIdStack.find(ToInt64(args.queue));
    if (stackIter == context.queueHandleToDebugLabelIdStack.end() || stackIter->second.empty())
    {
        LOG_CMD_WARNING(
            "Failed to end queue debug label, no existing debug label for queue handle %" PRIu64, args.queue
        );
        return;
    }
    statements.UpdateDebugLabelEnd(stackIter->second.top(), this->block_index_);
    stackIter->second.pop();
}

void VulkanSqliteConsumerExt::Process_vkQueueInsertDebugUtilsLabelEXT(
    const ApiCallInfo& callInfo, args::QueueInsertDebugUtilsLabelEXT& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkQueueInsertDebugUtilsLabelEXT(callInfo, args);

    auto [labelInfoValid, labelInfo] = GetMetaStructPointer(&args.pLabelInfo);
    if (!labelInfoValid)
    {
        LOG_CMD_WARNING("Failed to insert queue debug label, invalid pLabelInfo struct");
        return;
    }

    LogUnsupportedPNext(labelInfo->pNext);

    auto& color = labelInfo->decoded_value->color;
    std::string name = labelInfo->decoded_value->pLabelName ? labelInfo->decoded_value->pLabelName : "";
    statements.InsertDebugLabelQueueInsert(args.queue, name, color, this->block_index_);
}

void VulkanSqliteConsumerExt::Process_vkCmdBeginDebugUtilsLabelEXT(
    const ApiCallInfo& callInfo, args::CmdBeginDebugUtilsLabelEXT& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdBeginDebugUtilsLabelEXT(callInfo, args);

    auto [labelInfoValid, labelInfo] = GetMetaStructPointer(&args.pLabelInfo);
    if (!labelInfoValid)
    {
        LOG_CMD_WARNING("Failed to begin command buffer debug label, invalid pLabelInfo struct");
        return;
    }

    LogUnsupportedPNext(labelInfo->pNext);

    CREATE_COMMAND_BUFFER_INSTANCE_ID();

    GET_COMMAND_BUFFER_RENDERPASS_SCOPE();

    auto& color = labelInfo->decoded_value->color;
    std::string name = labelInfo->decoded_value->pLabelName ? labelInfo->decoded_value->pLabelName : "";
    statements.InsertDebugLabelCmdBegin(
        name,
        color,
        commandBufferRecordingId,
        renderPassRecordingId,
        renderSubpassRecordingId,
        dynamicRenderPassRecordingId,
        this->block_index_
    );
}

void VulkanSqliteConsumerExt::Process_vkCmdEndDebugUtilsLabelEXT(
    const ApiCallInfo& callInfo, args::CmdEndDebugUtilsLabelEXT& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdEndDebugUtilsLabelEXT(callInfo, args);

    CREATE_COMMAND_BUFFER_INSTANCE_ID();
    GET_COMMAND_BUFFER_RENDERPASS_SCOPE();

    auto stackIter = context.commandBufferRecordingToDebugLabelIdStack.find(commandBufferRecordingId);
    if (stackIter != context.commandBufferRecordingToDebugLabelIdStack.end() && !stackIter->second.empty())
    {
        // debug util label found within the same command buffer recording, update end scope data
        statements.UpdateDebugLabelCmdEnd(
            stackIter->second.top(),
            this->block_index_,
            renderPassRecordingId,
            renderSubpassRecordingId,
            dynamicRenderPassRecordingId
        );
        stackIter->second.pop();
    }
    else
    {
        // no begin found in this command buffer, assume cross command buffer debug labeling
        // and insert end debug label entry, this entry will have NULL values for all fields
        // except the scope fields and api event id for the end event.
        // Frontend code will need to handle these partial labels by matching them to the last
        // unresolved partial begin label submitted to the same queue (via a stack).
        // see: https://registry.khronos.org/vulkan/specs/latest/man/html/vkCmdEndDebugUtilsLabelEXT.html
        statements.InsertDebugLabelCmdEndStub(
            commandBufferRecordingId,
            renderPassRecordingId,
            renderSubpassRecordingId,
            dynamicRenderPassRecordingId,
            this->block_index_
        );
    }
}

void VulkanSqliteConsumerExt::Process_vkCmdInsertDebugUtilsLabelEXT(
    const ApiCallInfo& callInfo, args::CmdInsertDebugUtilsLabelEXT& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdInsertDebugUtilsLabelEXT(callInfo, args);

    auto [labelInfoValid, labelInfo] = GetMetaStructPointer(&args.pLabelInfo);
    if (!labelInfoValid)
    {
        LOG_CMD_WARNING("Failed to insert command buffer debug label, invalid pLabelInfo struct");
        return;
    }

    LogUnsupportedPNext(labelInfo->pNext);

    CREATE_COMMAND_BUFFER_INSTANCE_ID();
    GET_COMMAND_BUFFER_RENDERPASS_SCOPE();

    auto& color = labelInfo->decoded_value->color;
    std::string name = labelInfo->decoded_value->pLabelName ? labelInfo->decoded_value->pLabelName : "";
    statements.InsertDebugLabelCmdInsert(
        name,
        color,
        commandBufferRecordingId,
        renderPassRecordingId,
        renderSubpassRecordingId,
        dynamicRenderPassRecordingId,
        this->block_index_
    );
}

void VulkanSqliteConsumerExt::Process_vkDebugMarkerSetObjectTagEXT(
    const ApiCallInfo& callInfo, args::DebugMarkerSetObjectTagEXT& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkDebugMarkerSetObjectTagEXT(callInfo, args);

    auto [tagInfoValid, tagInfo] = GetMetaStructPointer(&args.pTagInfo);
    if (!tagInfoValid)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to set debug object tag, invalid pTagInfo struct");
        }
        return;
    }

    LogUnsupportedPNext(tagInfo->pNext);

    auto objectHandle = ToInt64(static_cast<format::HandleId>(tagInfo->object));
    auto objectType = tagInfo->decoded_value->objectType;
    auto tagName = tagInfo->decoded_value->tagName;
    auto tagSize = tagInfo->decoded_value->tagSize;
    // TODO handle binary tag data
    statements.InsertDebugTag(
        tagName, tagSize, objectHandle, std::nullopt, static_cast<int64_t>(objectType), args.device, this->block_index_
    );
}

void VulkanSqliteConsumerExt::Process_vkDebugMarkerSetObjectNameEXT(
    const ApiCallInfo& callInfo, args::DebugMarkerSetObjectNameEXT& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkDebugMarkerSetObjectNameEXT(callInfo, args);

    auto [nameInfoValid, nameInfo] = GetMetaStructPointer(&args.pNameInfo);
    if (!nameInfoValid)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to set debug object name, invalid pNameInfo struct");
        }
        return;
    }

    LogUnsupportedPNext(nameInfo->pNext);

    auto objectHandle = ToInt64(static_cast<format::HandleId>(nameInfo->object));
    auto objectType = nameInfo->decoded_value->objectType;
    std::string objectName = nameInfo->decoded_value->pObjectName ? nameInfo->decoded_value->pObjectName : "";
    statements.InsertDebugName(
        objectName, objectHandle, std::nullopt, static_cast<int64_t>(objectType), args.device, this->block_index_
    );
}

void VulkanSqliteConsumerExt::Process_vkCmdDebugMarkerBeginEXT(
    const ApiCallInfo& callInfo, args::CmdDebugMarkerBeginEXT& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdDebugMarkerBeginEXT(callInfo, args);

    auto [markerInfoValid, markerInfo] = GetMetaStructPointer(&args.pMarkerInfo);
    if (!markerInfoValid)
    {
        LOG_CMD_WARNING("Failed to begin command buffer debug label, invalid pMarkerInfo struct");
        return;
    }

    LogUnsupportedPNext(markerInfo->pNext);

    CREATE_COMMAND_BUFFER_INSTANCE_ID();
    GET_COMMAND_BUFFER_RENDERPASS_SCOPE();

    auto& color = markerInfo->decoded_value->color;
    std::string markerName = markerInfo->decoded_value->pMarkerName ? markerInfo->decoded_value->pMarkerName : "";
    statements.InsertDebugLabelCmdBegin(
        markerName,
        color,
        commandBufferRecordingId,
        renderPassRecordingId,
        renderSubpassRecordingId,
        dynamicRenderPassRecordingId,
        this->block_index_
    );
}

void VulkanSqliteConsumerExt::Process_vkCmdDebugMarkerEndEXT(
    const ApiCallInfo& callInfo, args::CmdDebugMarkerEndEXT& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdDebugMarkerEndEXT(callInfo, args);

    CREATE_COMMAND_BUFFER_INSTANCE_ID();
    GET_COMMAND_BUFFER_RENDERPASS_SCOPE();

    auto stackIter = context.commandBufferRecordingToDebugLabelIdStack.find(commandBufferRecordingId);
    if (stackIter != context.commandBufferRecordingToDebugLabelIdStack.end() && !stackIter->second.empty())
    {
        // debug util label found within the same command buffer recording, update end scope data
        statements.UpdateDebugLabelCmdEnd(
            stackIter->second.top(),
            this->block_index_,
            renderPassRecordingId,
            renderSubpassRecordingId,
            dynamicRenderPassRecordingId
        );
        stackIter->second.pop();
    }
    else
    {
        // no begin found in this command buffer, assume cross command buffer debug labeling
        // and insert end debug label entry, this entry will have NULL values for all fields
        // except the scope fields and api event id for the end event.
        // Frontend code will need to handle these partial labels by matching them to the last
        // unresolved partial begin label submitted to the same queue (via a stack).
        // see: https://registry.khronos.org/vulkan/specs/latest/man/html/vkCmdEndDebugUtilsLabelEXT.html
        statements.InsertDebugLabelCmdEndStub(
            commandBufferRecordingId,
            renderPassRecordingId,
            renderSubpassRecordingId,
            dynamicRenderPassRecordingId,
            this->block_index_
        );
    }
}

void VulkanSqliteConsumerExt::Process_vkCmdDebugMarkerInsertEXT(
    const ApiCallInfo& callInfo, args::CmdDebugMarkerInsertEXT& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdDebugMarkerInsertEXT(callInfo, args);

    auto [markerInfoValid, markerInfo] = GetMetaStructPointer(&args.pMarkerInfo);
    if (!markerInfoValid)
    {
        LOG_CMD_WARNING("Failed to insert command buffer debug label, invalid pMarkerInfo struct");
        return;
    }

    LogUnsupportedPNext(markerInfo->pNext);

    CREATE_COMMAND_BUFFER_INSTANCE_ID();
    GET_COMMAND_BUFFER_RENDERPASS_SCOPE();

    auto& color = markerInfo->decoded_value->color;
    std::string markerName = markerInfo->decoded_value->pMarkerName ? markerInfo->decoded_value->pMarkerName : "";
    statements.InsertDebugLabelCmdInsert(
        markerName,
        color,
        commandBufferRecordingId,
        renderPassRecordingId,
        renderSubpassRecordingId,
        dynamicRenderPassRecordingId,
        this->block_index_
    );
}

void VulkanSqliteConsumerExt::Process_vkCreateDebugReportCallbackEXT(
    const ApiCallInfo& callInfo, args::CreateDebugReportCallbackEXT& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCreateDebugReportCallbackEXT(callInfo, args);

    auto [callbackValid, callback] = GetHandle(&args.pCallback);
    if (!callbackValid)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to create debug report callback, invalid pCallback handle");
        }
        return;
    }

    auto [createInfoValid, createInfo] = GetMetaStructPointer(&args.pCreateInfo);
    if (!createInfoValid)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to create debug report callback, invalid pCreateInfo struct");
        }
        return;
    }

    LogUnsupportedPNext(createInfo->pNext);

    auto flags = createInfo->decoded_value->flags;

    auto callbackHandle = ToInt64(callback);
    auto instanceId = context.GetInstanceId(args.instance, /*allowNull=*/true);
    auto callbackId = statements.InsertDebugReportCallback(callbackHandle, instanceId, flags, this->block_index_);
    context.debugReportCallbackHandleToId[callbackHandle] = callbackId;
}

void VulkanSqliteConsumerExt::Process_vkDestroyDebugReportCallbackEXT(
    const ApiCallInfo& callInfo, args::DestroyDebugReportCallbackEXT& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkDestroyDebugReportCallbackEXT(callInfo, args);

    if (auto id = context.ExtractId(
            args.callback, context.debugReportCallbackHandleToId, "debug report callback", this->block_index_
        ))
    {
        statements.DestroyObject(statements.destroyDebugReportCallbackUpdateStatement, this->block_index_, *id);
    }
}

void VulkanSqliteConsumerExt::Process_vkCreateDebugUtilsMessengerEXT(
    const ApiCallInfo& callInfo, args::CreateDebugUtilsMessengerEXT& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCreateDebugUtilsMessengerEXT(callInfo, args);

    auto [messengerValid, messenger] = GetHandle(&args.pMessenger);
    if (!messengerValid)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to create debug messenger, invalid pMessenger handle");
        }
        return;
    }

    auto [createInfoValid, createInfo] = GetMetaStructPointer(&args.pCreateInfo);
    if (!createInfoValid)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to create debug messenger, invalid pCreateInfo struct");
        }
        return;
    }

    LogUnsupportedPNext(createInfo->pNext);

    auto& ci = *createInfo->decoded_value;

    auto instanceId = context.GetInstanceId(args.instance, /*allowNull=*/true);
    statements.InsertDebugMessenger(messenger, instanceId, ci.messageSeverity, ci.messageType, this->block_index_);
}

void VulkanSqliteConsumerExt::Process_vkDestroyDebugUtilsMessengerEXT(
    const ApiCallInfo& callInfo, args::DestroyDebugUtilsMessengerEXT& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkDestroyDebugUtilsMessengerEXT(callInfo, args);

    if (auto id =
            context.ExtractId(args.messenger, context.debugMessengerHandleToId, "debug messenger", this->block_index_))
    {
        statements.DestroyObject(statements.destroyDebugMessengerUpdateStatement, this->block_index_, *id);
    }
}

void VulkanSqliteConsumerExt::Process_vkCreateInstance(const ApiCallInfo& callInfo, args::CreateInstance& args)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCreateInstance(callInfo, args);

    auto [instanceValid, instance] = GetHandle(&args.pInstance);
    if (!instanceValid)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to create instance, invalid pInstance handle");
        }
        return;
    }

    VkInstanceCreateFlags flags = 0;
    auto applicationName = "";
    uint32_t applicationVersion = 0u;
    auto engineName = "";
    uint32_t engineVersion = 0u;
    uint32_t apiVersion = 0u;

    bool layerSettingsValid = false;
    const Decoded_VkLayerSettingEXT* layerSettings = nullptr;
    uint64_t layerSettingsCount = 0;

    bool enabledValidationFeaturesValid = false;
    const VkValidationFeatureEnableEXT* enabledValidationFeatures = nullptr;
    uint64_t enabledValidationFeaturesCount = 0;

    bool disabledValidationFeaturesValid = false;
    const VkValidationFeatureDisableEXT* disabledValidationFeatures = nullptr;
    uint64_t disabledValidationFeaturesCount = 0;

    bool disabledValidationChecksValid = false;
    const VkValidationCheckEXT* disabledValidationChecks = nullptr;
    uint64_t disabledValidationChecksCount = 0;

    auto [createInfoValid, createInfo] = GetMetaStructPointer(&args.pCreateInfo);
    if (!createInfoValid)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to process instance application info, invalid pCreateInfo struct");
        }
    }
    else
    {
        auto pnext = createInfo->pNext;
        while (pnext != nullptr)
        {
            auto header = reinterpret_cast<const VulkanMetaStructHeader*>(pnext->GetMetaStructPointer());
            if (*header->sType == gfxrecon::util::GetSType<VkLayerSettingsCreateInfoEXT>())
            {
                const auto* pLayerSettingsCreateInfoExt =
                    reinterpret_cast<const Decoded_VkLayerSettingsCreateInfoEXT*>(header);
                std::tie(layerSettingsValid, layerSettings, layerSettingsCount) =
                    GetMetaStructArray(pLayerSettingsCreateInfoExt->pSettings);
            }
            else if (*header->sType == gfxrecon::util::GetSType<VkValidationFeaturesEXT>())
            {
                const auto* pValidationFeaturesExt = reinterpret_cast<const Decoded_VkValidationFeaturesEXT*>(header);
                std::tie(enabledValidationFeaturesValid, enabledValidationFeatures, enabledValidationFeaturesCount) =
                    GetPointerArray(&pValidationFeaturesExt->pEnabledValidationFeatures);
                std::tie(disabledValidationFeaturesValid, disabledValidationFeatures, disabledValidationFeaturesCount) =
                    GetPointerArray(&pValidationFeaturesExt->pDisabledValidationFeatures);
            }
            else if (*header->sType == gfxrecon::util::GetSType<VkValidationFlagsEXT>())
            {
                const auto* pValidationFlagsExt = reinterpret_cast<const Decoded_VkValidationFlagsEXT*>(header);
                std::tie(disabledValidationChecksValid, disabledValidationChecks, disabledValidationChecksCount) =
                    GetPointerArray(&pValidationFlagsExt->pDisabledValidationChecks);
            }
            else if (*header->sType == gfxrecon::util::GetSType<VkDebugUtilsMessengerCreateInfoEXT>())
            {
                // No current reason to track this information as the callback is only valid for the
                // duration of the VkCreateInstance call, just skip it so we don't warn about it
            }
            else if (*header->sType == gfxrecon::util::GetSType<VkDebugReportCallbackCreateInfoEXT>())
            {
                // No current reason to track this information as the callback is only valid for the
                // duration of the VkCreateInstance call, just skip it so we don't warn about it
            }
            else
            {
                LogUnsupportedPNext(*header->sType);
            }

            pnext = header->pNext;
        }

        flags = createInfo->decoded_value->flags;
        auto applicationInfo = createInfo->decoded_value->pApplicationInfo;
        if (applicationInfo)
        {
            if (applicationInfo->pApplicationName)
            {
                applicationName = applicationInfo->pApplicationName;
            }
            applicationVersion = applicationInfo->applicationVersion;
            if (applicationInfo->pEngineName)
            {
                engineName = applicationInfo->pEngineName;
            }
            engineVersion = applicationInfo->engineVersion;
            apiVersion = applicationInfo->apiVersion;
        }
    }

    int64_t instanceHandle = ToInt64(instance);
    auto instanceId = statements.InsertInstance(
        this->block_index_,
        instanceHandle,
        flags,
        applicationName,
        applicationVersion,
        engineName,
        engineVersion,
        apiVersion
    );

    if (createInfoValid)
    {
        auto [layerNamesValid, layerNames, layerNamesCount] = GetPointerArray(&createInfo->ppEnabledLayerNames);
        if (layerNamesValid)
        {
            for (size_t i = 0; i < layerNamesCount; ++i)
            {
                auto enabledLayerId = statements.InsertInstanceEnabledLayer(instanceId, layerNames[i]);
                if (layerSettingsValid)
                {
                    for (size_t j = 0; j < layerSettingsCount; ++j)
                    {
                        const VkLayerSettingEXT* setting = layerSettings[j].decoded_value;
                        if (setting == nullptr)
                        {
                            continue;
                        }

                        // Only associate a setting with this layer if its layer name matches.
                        if (setting->pLayerName == nullptr || layerNames[i] == nullptr ||
                            std::strcmp(setting->pLayerName, layerNames[i]) != 0)
                        {
                            continue;
                        }

                        auto settingName = setting->pSettingName != nullptr ? setting->pSettingName : "";
                        auto settingId = statements.InsertInstanceEnabledLayerSetting(
                            enabledLayerId, settingName, static_cast<int64_t>(setting->type)
                        );

                        if (setting->pValues == nullptr)
                        {
                            continue;
                        }

                        // Convert each value to text per the setting's type and store it.
                        for (uint32_t k = 0; k < setting->valueCount; ++k)
                        {
                            std::string value;
                            switch (setting->type)
                            {
                                case VK_LAYER_SETTING_TYPE_BOOL32_EXT:
                                case VK_LAYER_SETTING_TYPE_UINT32_EXT:
                                    value = std::to_string(static_cast<const uint32_t*>(setting->pValues)[k]);
                                    break;
                                case VK_LAYER_SETTING_TYPE_INT32_EXT:
                                    value = std::to_string(static_cast<const int32_t*>(setting->pValues)[k]);
                                    break;
                                case VK_LAYER_SETTING_TYPE_INT64_EXT:
                                    value = std::to_string(static_cast<const int64_t*>(setting->pValues)[k]);
                                    break;
                                case VK_LAYER_SETTING_TYPE_UINT64_EXT:
                                    value = std::to_string(static_cast<const uint64_t*>(setting->pValues)[k]);
                                    break;
                                case VK_LAYER_SETTING_TYPE_FLOAT32_EXT:
                                    value = std::to_string(static_cast<const float*>(setting->pValues)[k]);
                                    break;
                                case VK_LAYER_SETTING_TYPE_FLOAT64_EXT:
                                    value = std::to_string(static_cast<const double*>(setting->pValues)[k]);
                                    break;
                                case VK_LAYER_SETTING_TYPE_STRING_EXT:
                                {
                                    const char* str = static_cast<const char* const*>(setting->pValues)[k];
                                    value = str != nullptr ? str : "";
                                    break;
                                }
                                case VK_LAYER_SETTING_TYPE_MAX_ENUM_EXT:
                                default:
                                    continue;
                            }

                            statements.InsertInstanceEnabledLayerSettingValue(
                                settingId, static_cast<int64_t>(k), value
                            );
                        }
                    }
                }
            }
        }
        auto [extensionNamesValid, extensionNames, extensionNamesCount] =
            GetPointerArray(&createInfo->ppEnabledExtensionNames);
        if (extensionNamesValid)
        {
            for (size_t i = 0; i < extensionNamesCount; ++i)
            {
                statements.InsertInstanceEnabledExtension(instanceId, extensionNames[i]);
            }
        }

        if (enabledValidationFeaturesValid)
        {
            for (size_t i = 0; i < enabledValidationFeaturesCount; ++i)
            {
                statements.InsertInstanceValidationEnabledFeature(
                    instanceId, static_cast<int64_t>(enabledValidationFeatures[i])
                );
            }
        }

        if (disabledValidationFeaturesValid)
        {
            for (size_t i = 0; i < disabledValidationFeaturesCount; ++i)
            {
                statements.InsertInstanceValidationDisabledFeature(
                    instanceId, static_cast<int64_t>(disabledValidationFeatures[i])
                );
            }
        }

        if (disabledValidationChecksValid)
        {
            for (size_t i = 0; i < disabledValidationChecksCount; ++i)
            {
                statements.InsertInstanceValidationDisabledCheck(
                    instanceId, static_cast<int64_t>(disabledValidationChecks[i])
                );
            }
        }
    }
}

// See the declaration in vulkan_sqlite_consumer_ext.h for the overall composable-cascade design.
// Destroying an instance implicitly releases everything created under it: its surfaces/debug
// report callbacks/debug messengers directly (they have no vkDestroy of their own that would have
// already closed them - VUID-vkDestroyInstance-instance-00629 requires all of these to already be
// destroyed, but malformed/truncated captures can still violate that), its physical devices (which
// have no destroy call at all, only enumeration), and transitively every device created from one of
// those physical devices - each such device's own dependents are released by recursing into
// ReleaseDeviceDependents, which is the only place that knows what a device contains.
void VulkanSqliteConsumerExt::ReleaseInstanceDependents(int64_t instanceId, uint64_t apiEventId)
{
    // TODO: these bulk cascades don't erase the corresponding in-memory *HandleToId context maps
    // (surfaceHandleToId, debugReportCallbackHandleToId, debugMessengerHandleToId,
    // physicalDeviceHandleToId, deviceHandleToId, and transitively everything ReleaseDeviceDependents
    // touches) since the cascade only ever materializes row ids, never handle values. A handle
    // released this way stays resolvable in memory - as a now-stale reference to a row the DB
    // considers destroyed - until the driver reuses that handle value for a new object. This is a
    // known, deferred leak; see the identical TODO on VulkanSqliteConsumerExt::
    // Process_vkDestroyDescriptorPool/Process_vkResetDescriptorPool, whose bulk
    // freePoolDescriptorSetsUpdateStatement cascade this design generalizes.
    statements.DestroyObject(statements.destroySurfacesByInstanceStatement, apiEventId, instanceId);
    statements.DestroyObject(statements.destroyDebugReportCallbacksByInstanceStatement, apiEventId, instanceId);
    statements.DestroyObject(statements.destroyDebugMessengersByInstanceStatement, apiEventId, instanceId);

    for (auto physicalDeviceId :
         statements.SelectIds(statements.selectLivePhysicalDeviceIdsByInstanceStatement, instanceId))
    {
        ReleasePhysicalDeviceDependents(physicalDeviceId, apiEventId);
    }
    statements.DestroyObject(statements.releasePhysicalDevicesByInstanceStatement, apiEventId, instanceId);

    for (auto deviceId : statements.SelectIds(statements.selectLiveDeviceIdsByInstanceStatement, instanceId))
    {
        ReleaseDeviceDependents(deviceId, apiEventId);
    }
    statements.DestroyObject(statements.destroyDevicesByInstanceStatement, apiEventId, instanceId);
}

// A VkPhysicalDevice has no destroy call of its own - it's implicitly released along with its
// instance. Its only children are the displays (and, transitively, display modes) acquired through
// it; VkPhysicalDevice is never itself the source of a device's teardown decision (that's driven by
// the instance destroying every device created from one of its physical devices, in
// ReleaseInstanceDependents), so this function only needs to know about displays/displayModes.
void VulkanSqliteConsumerExt::ReleasePhysicalDeviceDependents(int64_t physicalDeviceId, uint64_t apiEventId)
{
    // TODO: same known-and-deferred displayHandleToId/displayModeHandleToId leak as described in
    // ReleaseInstanceDependents - this bulk cascade doesn't erase those in-memory maps either.
    statements.DestroyObject(statements.destroyDisplayModesByPhysicalDeviceStatement, apiEventId, physicalDeviceId);
    statements.DestroyObject(statements.releaseDisplaysByPhysicalDeviceStatement, apiEventId, physicalDeviceId);
}

// Destroying a device implicitly releases every object created on it that the app didn't already
// explicitly destroy - per spec this should never be observed (VUID-vkDestroyDevice-device-05137
// requires every child object to already be destroyed), but real captures can still violate that
// (a trace ending mid-capture, a leaking/crashing app). Every table here already denormalizes its
// owning deviceId directly (confirmed against the schema), so each one is an independent flat bulk
// UPDATE - no recursion needed within this function, unlike the instance/physicalDevice levels.
void VulkanSqliteConsumerExt::ReleaseDeviceDependents(int64_t deviceId, uint64_t apiEventId)
{
    // TODO: same known-and-deferred *HandleToId leak as described in ReleaseInstanceDependents,
    // for every table closed below (queueHandleToId, commandPoolHandleToId, commandBufferHandleToId,
    // bufferHandleToId, imageHandleToId, descriptorSetHandleToInfo, pipelineHandleToId, ...).
    statements.DestroyObject(statements.releaseQueuesByDeviceStatement, apiEventId, deviceId);
    statements.DestroyObject(statements.destroyCommandPoolsByDeviceStatement, apiEventId, deviceId);
    statements.DestroyObject(statements.resetCommandBufferRecordingsByDeviceStatement, apiEventId, deviceId);
    statements.DestroyObject(statements.freeCommandBuffersByDeviceStatement, apiEventId, deviceId);
    statements.DestroyObject(statements.destroyBuffersByDeviceStatement, apiEventId, deviceId);
    statements.DestroyObject(statements.destroyBufferViewsByDeviceStatement, apiEventId, deviceId);
    statements.DestroyObject(statements.destroyImagesByDeviceStatement, apiEventId, deviceId);
    statements.DestroyObject(statements.destroyImageViewsByDeviceStatement, apiEventId, deviceId);
    statements.DestroyObject(statements.destroySamplersByDeviceStatement, apiEventId, deviceId);
    statements.DestroyObject(statements.destroySamplerYcbcrConversionsByDeviceStatement, apiEventId, deviceId);
    statements.DestroyObject(statements.freeDescriptorSetsByDeviceStatement, apiEventId, deviceId);
    statements.DestroyObject(statements.destroyDescriptorPoolsByDeviceStatement, apiEventId, deviceId);
    statements.DestroyObject(statements.destroyDescriptorSetLayoutsByDeviceStatement, apiEventId, deviceId);
    statements.DestroyObject(statements.destroyDescriptorUpdateTemplatesByDeviceStatement, apiEventId, deviceId);
    statements.DestroyObject(statements.destroyPipelinesByDeviceStatement, apiEventId, deviceId);
    statements.DestroyObject(statements.destroyPipelineLayoutsByDeviceStatement, apiEventId, deviceId);
    statements.DestroyObject(statements.destroyPipelineCachesByDeviceStatement, apiEventId, deviceId);
    statements.DestroyObject(statements.destroyPipelineBinariesByDeviceStatement, apiEventId, deviceId);
    statements.DestroyObject(statements.destroyShaderModulesByDeviceStatement, apiEventId, deviceId);
    statements.DestroyObject(statements.destroyShaderObjectsByDeviceStatement, apiEventId, deviceId);
    statements.DestroyObject(statements.destroyRenderPassesByDeviceStatement, apiEventId, deviceId);
    statements.DestroyObject(statements.destroyFramebuffersByDeviceStatement, apiEventId, deviceId);
    statements.DestroyObject(statements.destroyQueryPoolsByDeviceStatement, apiEventId, deviceId);
    statements.DestroyObject(statements.destroyFencesByDeviceStatement, apiEventId, deviceId);
    statements.DestroyObject(statements.destroySemaphoresByDeviceStatement, apiEventId, deviceId);
    statements.DestroyObject(statements.destroyEventsByDeviceStatement, apiEventId, deviceId);
    statements.DestroyObject(statements.destroyValidationCachesByDeviceStatement, apiEventId, deviceId);
    statements.DestroyObject(statements.destroyPrivateDataSlotsByDeviceStatement, apiEventId, deviceId);
    statements.DestroyObject(statements.destroyAccelerationStructuresByDeviceStatement, apiEventId, deviceId);
    statements.DestroyObject(statements.destroyAccelerationStructuresNvByDeviceStatement, apiEventId, deviceId);
    statements.DestroyObject(statements.destroyDeferredOperationsByDeviceStatement, apiEventId, deviceId);
    statements.DestroyObject(statements.destroyVideoSessionsByDeviceStatement, apiEventId, deviceId);
    statements.DestroyObject(statements.destroyVideoSessionParametersByDeviceStatement, apiEventId, deviceId);
    statements.DestroyObject(statements.destroyIndirectCommandsLayoutsByDeviceStatement, apiEventId, deviceId);
    statements.DestroyObject(statements.destroyMicromapsByDeviceStatement, apiEventId, deviceId);
    statements.DestroyObject(statements.destroyOpticalFlowSessionsByDeviceStatement, apiEventId, deviceId);
    statements.DestroyObject(statements.destroyDataGraphPipelineSessionsByDeviceStatement, apiEventId, deviceId);
    statements.DestroyObject(statements.destroySwapchainsByDeviceStatement, apiEventId, deviceId);
}

void VulkanSqliteConsumerExt::Process_vkDestroyInstance(const ApiCallInfo& callInfo, args::DestroyInstance& args)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkDestroyInstance(callInfo, args);

    if (auto id = context.ExtractId(args.instance, context.instanceHandleToId, "instance", this->block_index_))
    {
        ReleaseInstanceDependents(*id, this->block_index_);
        statements.DestroyObject(statements.destroyInstanceUpdateStatement, this->block_index_, *id);
    }
}

void VulkanSqliteConsumerExt::Process_vkEnumeratePhysicalDevices(
    const ApiCallInfo& callInfo, args::EnumeratePhysicalDevices& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkEnumeratePhysicalDevices(callInfo, args);

    auto [physicalDevicesValid, physicalDevices, physicalDeviceCount] = GetHandleArray(&args.pPhysicalDevices);
    if (!physicalDevicesValid)
    {
        // first call to vkEnumeratePhysicalDevices is used to query count of devices for
        // future call with pPhysicalDevices array allocated, not an error to be NULL, quietly return
        return;
    }

    std::optional<int64_t> instanceId = std::nullopt;
    auto instanceIter = context.instanceHandleToId.find(ToInt64(args.instance));
    if (instanceIter == context.instanceHandleToId.end())
    {
        LOG_CMD_WARNING("Failed to find instance for handle %" PRIu64 ", setting foreign key to NULL", args.instance);
    }
    else
    {
        instanceId = instanceIter->second;
    }

    for (size_t i = 0; i < physicalDeviceCount; ++i)
    {
        auto physicalDevice = physicalDevices[i];
        auto physicalDeviceHandle = ToInt64(physicalDevice);
        if (context.physicalDeviceHandleToId.find(physicalDeviceHandle) != context.physicalDeviceHandleToId.end())
        {
            // vkEnumeratePhysicalDevices can be called repeatedly (e.g. by validation layers) and returns the
            // same handles each time, so only insert a physical device the first time its handle is seen
            continue;
        }
        statements.InsertPhysicalDevice(physicalDeviceHandle, instanceId, this->block_index_);
    }
}

void VulkanSqliteConsumerExt::Process_vkGetPhysicalDeviceProperties(
    const ApiCallInfo& callInfo, args::GetPhysicalDeviceProperties& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkGetPhysicalDeviceProperties(callInfo, args);

    // Unlike vkEnumeratePhysicalDevices, pProperties is not a count/array pair filled in over two
    // calls; it is always populated on a real call. An invalid/missing decoded value here means the
    // capture data for this block is incomplete (e.g. truncated capture), so quietly return.
    auto [propertiesValid, properties] = GetMetaStructPointer(&args.pProperties);
    if (!propertiesValid || !properties->decoded_value)
    {
        return;
    }

    RecordPhysicalDeviceProperties(args.physicalDevice, *properties->decoded_value);
}

void VulkanSqliteConsumerExt::Process_vkGetPhysicalDeviceProperties2(
    const ApiCallInfo& callInfo, args::GetPhysicalDeviceProperties2& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkGetPhysicalDeviceProperties2(callInfo, args);

    // See Process_vkGetPhysicalDeviceProperties: not a two-call idiom, an invalid decoded value here
    // means the capture data for this block is incomplete, so quietly return.
    auto [propertiesValid, properties] = GetMetaStructPointer(&args.pProperties);
    if (!propertiesValid || !properties->decoded_value)
    {
        return;
    }

    RecordPhysicalDeviceProperties(args.physicalDevice, properties->decoded_value->properties);
}

void VulkanSqliteConsumerExt::Process_vkGetPhysicalDeviceProperties2KHR(
    const ApiCallInfo& callInfo, args::GetPhysicalDeviceProperties2KHR& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkGetPhysicalDeviceProperties2KHR(callInfo, args);

    // See Process_vkGetPhysicalDeviceProperties: not a two-call idiom, an invalid decoded value here
    // means the capture data for this block is incomplete, so quietly return.
    auto [propertiesValid, properties] = GetMetaStructPointer(&args.pProperties);
    if (!propertiesValid || !properties->decoded_value)
    {
        return;
    }

    RecordPhysicalDeviceProperties(args.physicalDevice, properties->decoded_value->properties);
}

void VulkanSqliteConsumerExt::RecordPhysicalDeviceProperties(
    format::HandleId physicalDevice, const VkPhysicalDeviceProperties& properties
)
{
    auto physicalDeviceId = context.GetPhysicalDeviceId(physicalDevice);
    if (!physicalDeviceId)
    {
        GFXRECON_SQLITE_LOG_WARNING_AT(
            this->block_index_,
            "Failed to find physical device for handle %" PRIu64 ", dropping VkPhysicalDeviceProperties",
            physicalDevice
        );
        return;
    }

    statements.UpdatePhysicalDeviceProperties(*physicalDeviceId, properties);
    statements.InsertPhysicalDeviceLimits(*physicalDeviceId, properties.limits);
    statements.InsertPhysicalDeviceSparseProperties(*physicalDeviceId, properties.sparseProperties);
}

void VulkanSqliteConsumerExt::Process_vkCreateDevice(const ApiCallInfo& callInfo, args::CreateDevice& args)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCreateDevice(callInfo, args);

    auto [handleValid, device] = GetHandle(&args.pDevice);
    if (!handleValid)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to create device, invalid pDevice handle");
        }
        return;
    }

    auto deviceHandle = ToInt64(device);
    auto physicalDeviceId = context.GetPhysicalDeviceId(args.physicalDevice);
    std::vector<std::string_view> enabledFeatureNames;

    auto [createInfoValid, createInfo] = GetMetaStructPointer(&args.pCreateInfo);
    if (!createInfoValid)
    {
        // insert the device regardless, we just warn that the info mappings are invalid
        statements.InsertDevice(
            this->block_index_,
            device,
            physicalDeviceId,
            static_cast<int64_t>(VK_MEMORY_OVERALLOCATION_BEHAVIOR_DEFAULT_AMD)
        );

        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to create device info mappings, invalid pCreateInfo struct");
        }
        return;
    }
    else
    {
        // we don't explicitly walk the pNext chain here since we will pass it to the
        // ProcessVkDeviceCreateInfoPNext function below, but we need to look for
        // some specific structs that might exist in the chain that are not feature structs
        auto overallocationBehavior = VK_MEMORY_OVERALLOCATION_BEHAVIOR_DEFAULT_AMD;
        const auto* overallocationCreateInfo =
            GetPNextMetaStruct<Decoded_VkDeviceMemoryOverallocationCreateInfoAMD>(createInfo->pNext);
        if (overallocationCreateInfo != nullptr)
        {
            overallocationBehavior = overallocationCreateInfo->decoded_value->overallocationBehavior;
        }

        auto deviceId = statements.InsertDevice(
            this->block_index_, device, physicalDeviceId, static_cast<int64_t>(overallocationBehavior)
        );

        // collect device feature names, they can either be in the enabledFeatures or in pNext structures
        auto [enabledFeaturesValid, enabledFeatures] = GetMetaStructPointer(createInfo->pEnabledFeatures);
        if (enabledFeaturesValid)
        {
            ProcessVkPhysicalDeviceFeatures(enabledFeatures->decoded_value, enabledFeatureNames);
        }

        ProcessVkDeviceCreateInfoPNext(createInfo->pNext, enabledFeatureNames);

        auto [queueCreateInfosValid, queueCreateInfos, queueCreateInfosCount] =
            GetMetaStructArray(createInfo->pQueueCreateInfos);
        if (queueCreateInfosValid)
        {
            for (size_t i = 0; i < queueCreateInfosCount; ++i)
            {
                auto& queueCreateInfo = queueCreateInfos[i];

                LogUnsupportedPNext(queueCreateInfo.pNext);

                auto& familyPrioritiesByFlag =
                    context.deviceHandleToQueuePriority[deviceHandle][queueCreateInfo.decoded_value->queueFamilyIndex];
                if (familyPrioritiesByFlag.contains(queueCreateInfo.decoded_value->flags))
                {
                    // https://registry.khronos.org/vulkan/specs/latest/man/html/VkDeviceCreateInfo.html#VUID-VkDeviceCreateInfo-queueFamilyIndex-02802
                    LOG_CMD_WARNING(
                        "Device info contains multiple VkDeviceQueueCreateInfo entries for family index %d and flags "
                        "%d; ignoring entry at array index %" PRIu64,
                        queueCreateInfo.decoded_value->queueFamilyIndex,
                        queueCreateInfo.decoded_value->flags,
                        i
                    );
                    continue;
                }

                auto& priorities = familyPrioritiesByFlag[queueCreateInfo.decoded_value->flags];
                priorities.reserve(queueCreateInfo.decoded_value->queueCount);
                std::copy_n(
                    queueCreateInfo.decoded_value->pQueuePriorities,
                    queueCreateInfo.decoded_value->queueCount,
                    std::back_inserter(priorities)
                );
            }
        }

        auto [layerNamesValid, layerNames, layerNamesCount] = GetPointerArray(&createInfo->ppEnabledLayerNames);
        if (layerNamesValid)
        {
            for (size_t i = 0; i < layerNamesCount; ++i)
            {
                statements.InsertDeviceEnabledLayer(deviceId, layerNames[i]);
            }
        }
        auto [extensionNamesValid, extensionNames, extensionNamesCount] =
            GetPointerArray(&createInfo->ppEnabledExtensionNames);
        if (extensionNamesValid)
        {
            for (size_t i = 0; i < extensionNamesCount; ++i)
            {
                statements.InsertDeviceEnabledExtension(deviceId, extensionNames[i]);
            }
        }
        for (auto enabledFeatureIter = enabledFeatureNames.begin(); enabledFeatureIter != enabledFeatureNames.end();
             ++enabledFeatureIter)
        {
            statements.InsertDeviceEnabledFeature(deviceId, *enabledFeatureIter);
        }
    }
}

void VulkanSqliteConsumerExt::Process_vkDestroyDevice(const ApiCallInfo& callInfo, args::DestroyDevice& args)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkDestroyDevice(callInfo, args);

    if (auto id = context.ExtractId(args.device, context.deviceHandleToId, "device", this->block_index_))
    {
        ReleaseDeviceDependents(*id, this->block_index_);
        statements.DestroyObject(statements.destroyDeviceUpdateStatement, this->block_index_, *id);
    }
}

void VulkanSqliteConsumerExt::ProcessQueue(
    const ApiCallInfo& callInfo,
    format::HandleId device,
    uint32_t queueFamilyIndex,
    uint32_t queueIndex,
    VkDeviceQueueCreateFlags flags,
    HandlePointerDecoder<VkQueue>* pQueue
)
{
    auto [queueValid, queue] = GetHandle(pQueue);
    if (!queueValid)
    {
        LOG_CMD_WARNING("Failed to find queue, invalid queue handle");
        return;
    }

    auto queueHandle = ToInt64(queue);
    if (context.queueHandleToId.contains(queueHandle))
    {
        // vkGetDeviceQueue was already called with this queue; we don't need to record it a second time.
        return;
    }

    // The trimmed-capture state writer synthesises a query-restore queue/command buffer with fixed
    // temp handle IDs (see IsStateSetupTempHandle) that never went through vkCreateDevice, so no
    // priority data will ever exist for them; that's expected and not worth warning about.
    bool isTempQueue = IsStateSetupTempHandle(queue);

    float priority = 0.0;

    auto deviceQueueDataIter = context.deviceHandleToQueuePriority.find(ToInt64(device));
    if (deviceQueueDataIter == context.deviceHandleToQueuePriority.end())
    {
        if (!isTempQueue)
        {
            LOG_CMD_WARNING("Failed to find queue, no queue data for device handle %" PRIu64, device);
            return;
        }
    }
    else
    {
        auto familyQueueDataIter = deviceQueueDataIter->second.find(queueFamilyIndex);
        if (familyQueueDataIter == deviceQueueDataIter->second.end())
        {
            if (!isTempQueue)
            {
                LOG_CMD_WARNING(
                    "Failed to find queue, no queue data for device handle %" PRIu64 ", family index %d",
                    device,
                    queueFamilyIndex
                );
                return;
            }
        }
        else
        {
            auto flagsQueueDataIter = familyQueueDataIter->second.find(flags);
            if (flagsQueueDataIter == familyQueueDataIter->second.end())
            {
                if (!isTempQueue)
                {
                    LOG_CMD_WARNING(
                        "Failed to find queue, no queue data for device handle %" PRIu64 ", family index %d, flags %d",
                        device,
                        queueFamilyIndex,
                        flags
                    );
                    return;
                }
            }
            else
            {
                const std::vector<float>& priorities = flagsQueueDataIter->second;
                if (queueIndex < priorities.size())
                {
                    priority = priorities[queueIndex];
                }
                else
                {
                    LOG_CMD_WARNING(
                        "Failed to find queue priority; queue data for device handle %" PRIu64
                        ", family index %d, flags %d has %" PRIu64
                        " queues but index %d requested; setting priority to 0",
                        device,
                        queueFamilyIndex,
                        flags,
                        priorities.size(),
                        queueIndex
                    );
                }
            }
        }
    }

    statements.InsertQueue(queueHandle, flags, queueFamilyIndex, queueIndex, priority, device, this->block_index_);
}

void VulkanSqliteConsumerExt::Process_vkGetDeviceQueue(const ApiCallInfo& callInfo, args::GetDeviceQueue& args)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkGetDeviceQueue(callInfo, args);

    // Per https://registry.khronos.org/vulkan/specs/latest/man/html/vkGetDeviceQueue.html#_description
    // Queues with different flags can share the same queue family index and queue index. vkGetDeviceQueue
    // only ever gets queues with flags set to 0.
    // Per https://registry.khronos.org/vulkan/specs/latest/man/html/VkDeviceQueueInfo2.html#_description
    // some older Vulkan drivers did not handle this correctly.
    ProcessQueue(callInfo, args.device, args.queueFamilyIndex, args.queueIndex, 0, &args.pQueue);
}

void VulkanSqliteConsumerExt::Process_vkGetDeviceQueue2(const ApiCallInfo& callInfo, args::GetDeviceQueue2& args)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkGetDeviceQueue2(callInfo, args);

    auto [queueInfoValid, queueInfo] = GetMetaStructPointer(&args.pQueueInfo);
    if (!queueInfoValid)
    {
        LOG_CMD_WARNING("Failed to create queue, invalid pQueueInfo struct");
        return;
    }

    LogUnsupportedPNext(queueInfo->pNext);

    ProcessQueue(
        callInfo,
        args.device,
        queueInfo->decoded_value->queueFamilyIndex,
        queueInfo->decoded_value->queueIndex,
        queueInfo->decoded_value->flags,
        &args.pQueue
    );
}

void VulkanSqliteConsumerExt::Process_vkQueueSubmit(const ApiCallInfo& callInfo, args::QueueSubmit& args)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkQueueSubmit(callInfo, args);

    auto queueIter = context.queueHandleToId.find(ToInt64(args.queue));
    if (queueIter == context.queueHandleToId.end())
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to create queue submit, no queue found for handle %" PRIu64, args.queue);
        }
        return;
    }

    std::optional<int64_t> fenceSyncScopeId = std::nullopt;
    if (args.fence != format::kNullHandleId)
    {
        auto fenceSyncScopeIter = context.fenceHandleToSyncScopeId.find(ToInt64(args.fence));
        if (fenceSyncScopeIter == context.fenceHandleToSyncScopeId.end())
        {
            if (args.result == VK_SUCCESS)
            {
                LOG_CMD_WARNING(
                    "Failed to find fence instance for handle %" PRIu64 " setting foreign key to NULL", args.fence
                );
            }
        }
        else
        {
            fenceSyncScopeId = fenceSyncScopeIter->second;
        }
    }

    auto queueSubmitId =
        statements.InsertQueueSubmit(queueIter->second, fenceSyncScopeId, context.currentFrame, this->block_index_);

    auto [submitInfosValid, submitInfos, submitInfoCount] = GetMetaStructArray(&args.pSubmits);
    if (!submitInfosValid)
    {
        // pSubmits can be NULL when only performing pipeline synchronization
        return;
    }
    for (size_t i = 0; i < submitInfoCount; ++i)
    {
        auto& submitInfo = submitInfos[i];

        bool waitValuesValid = false;
        uint64_t* waitValues = nullptr;
        uint64_t waitValuesCount = 0;
        bool signalValuesValid = false;
        uint64_t* signalValues = nullptr;
        uint64_t signalValuesCount = 0;
        std::optional<int64_t> firstDrawTimestamp = std::nullopt;
        std::optional<int64_t> swapBufferTimestamp = std::nullopt;

        auto pnext = submitInfo.pNext;
        while (pnext != nullptr)
        {
            auto header = reinterpret_cast<const VulkanMetaStructHeader*>(pnext->GetMetaStructPointer());
            if (*header->sType == gfxrecon::util::GetSType<VkTimelineSemaphoreSubmitInfo>())
            {
                const auto* pTimelineSemaphoreSubmitInfo =
                    reinterpret_cast<const Decoded_VkTimelineSemaphoreSubmitInfo*>(header);
                std::tie(waitValuesValid, waitValues, waitValuesCount) =
                    GetPointerArray(&pTimelineSemaphoreSubmitInfo->pWaitSemaphoreValues);
                std::tie(signalValuesValid, signalValues, signalValuesCount) =
                    GetPointerArray(&pTimelineSemaphoreSubmitInfo->pSignalSemaphoreValues);
            }
            else if (*header->sType == gfxrecon::util::GetSType<VkAmigoProfilingSubmitInfoSEC>())
            {
                const auto* pAmigoProfilingSubmitInfo =
                    reinterpret_cast<const Decoded_VkAmigoProfilingSubmitInfoSEC*>(header);
                firstDrawTimestamp = static_cast<int64_t>(pAmigoProfilingSubmitInfo->decoded_value->firstDrawTimestamp);
                swapBufferTimestamp =
                    static_cast<int64_t>(pAmigoProfilingSubmitInfo->decoded_value->swapBufferTimestamp);
            }
            else
            {
                LogUnsupportedPNext(*header->sType);
            }

            pnext = header->pNext;
        }

        auto queueSubmitBatchId =
            statements.InsertQueueSubmitBatch(queueSubmitId, i, firstDrawTimestamp, swapBufferTimestamp);

        auto [commandBuffersValid, commandBuffers, commandBuffersCount] = GetHandleArray(&submitInfo.pCommandBuffers);
        if (!commandBuffersValid)
        {
            // pCommandBuffers can be NULL when only performing pipeline synchronization
        }
        else
        {
            for (size_t j = 0; j < commandBuffersCount; ++j)
            {
                auto commandBuffer = commandBuffers[j];
                auto commandBufferRecordingId = context.GetCommandBufferRecordingId(commandBuffer);

                statements.InsertQueueSubmitBuffer(queueSubmitBatchId, j, commandBufferRecordingId);
            }
        }

        auto [waitSemaphoresValid, waitSemaphores, waitSemaphoresCount] = GetHandleArray(&submitInfo.pWaitSemaphores);
        auto [waitDstStagesValid, waitDstStages, waitDstStagesCount] = GetPointerArray(&submitInfo.pWaitDstStageMask);
        if (waitSemaphoresValid)
        {
            for (size_t j = 0; j < waitSemaphoresCount; ++j)
            {
                auto semaphore = waitSemaphores[j];
                auto semaphoreId = context.GetSemaphoreId(semaphore);

                std::optional<int64_t> stage = std::nullopt;
                if (waitDstStagesValid && j < waitDstStagesCount)
                {
                    stage = static_cast<int64_t>(waitDstStages[j]);
                }

                std::optional<int64_t> value = std::nullopt;
                if (waitValuesValid && j < waitValuesCount)
                {
                    value = static_cast<int64_t>(waitValues[j]);
                }

                statements.InsertQueueSubmitSemaphoreWait(queueSubmitBatchId, j, stage, value, semaphoreId);
            }
        }

        auto [signalSemaphoresValid, signalSemaphores, signalSemaphoresCount] =
            GetHandleArray(&submitInfo.pSignalSemaphores);
        if (signalSemaphoresValid)
        {
            for (size_t j = 0; j < signalSemaphoresCount; ++j)
            {
                auto semaphore = signalSemaphores[j];
                auto semaphoreId = context.GetSemaphoreId(semaphore);

                std::optional<int64_t> value = std::nullopt;
                if (signalValuesValid && j < signalValuesCount)
                {
                    value = static_cast<int64_t>(signalValues[j]);
                }

                statements.InsertQueueSubmitSemaphoreSignal(queueSubmitBatchId, j, value, semaphoreId);
            }
        }
    }
}

void VulkanSqliteConsumerExt::ProcessQueueSubmit2Info(
    const ApiCallInfo& callInfo,
    VkResult returnValue,
    format::HandleId queue,
    uint32_t submitCount,
    StructPointerDecoder<Decoded_VkSubmitInfo2>* pSubmits,
    format::HandleId fence
)
{
    auto queueIter = context.queueHandleToId.find(ToInt64(queue));
    if (queueIter == context.queueHandleToId.end())
    {
        if (returnValue == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to create queue submit, no queue found for handle %" PRIu64, queue);
        }
        return;
    }

    std::optional<int64_t> fenceSyncScopeId = std::nullopt;
    if (fence != format::kNullHandleId)
    {
        auto fenceSyncScopeIter = context.fenceHandleToSyncScopeId.find(ToInt64(fence));
        if (fenceSyncScopeIter == context.fenceHandleToSyncScopeId.end())
        {
            if (returnValue == VK_SUCCESS)
            {
                LOG_CMD_WARNING(
                    "Failed to find fence instance for handle %" PRIu64 " setting foreign key to NULL", fence
                );
            }
        }
        else
        {
            fenceSyncScopeId = fenceSyncScopeIter->second;
        }
    }

    auto queueSubmitId =
        statements.InsertQueueSubmit(queueIter->second, fenceSyncScopeId, context.currentFrame, this->block_index_);

    auto [submitInfosValid, submitInfos, submitInfoCount] = GetMetaStructArray(pSubmits);
    if (!submitInfosValid)
    {
        // pSubmits can be NULL when only performing pipeline synchronization
        return;
    }
    for (size_t i = 0; i < submitInfoCount; ++i)
    {
        // TODO: handle flags (somewhat complicated, as VkSubmitInfo doesn't have flags but instead uses
        // VkProtectedSubmitInfo in the pNext chain)
        auto& submitInfo = submitInfos[i];

        std::optional<int64_t> firstDrawTimestamp = std::nullopt;
        std::optional<int64_t> swapBufferTimestamp = std::nullopt;

        auto pnext = submitInfo.pNext;
        while (pnext != nullptr)
        {
            auto header = reinterpret_cast<const VulkanMetaStructHeader*>(pnext->GetMetaStructPointer());
            if (*header->sType == gfxrecon::util::GetSType<VkAmigoProfilingSubmitInfoSEC>())
            {
                // Spec states this is only supported by VkSubmitInfo not VkSubmitInfo2 but adding this
                // as a defensive no-op in the case a layer adds it anyways
                const auto* pAmigoProfilingSubmitInfo =
                    reinterpret_cast<const Decoded_VkAmigoProfilingSubmitInfoSEC*>(header);
                firstDrawTimestamp = static_cast<int64_t>(pAmigoProfilingSubmitInfo->decoded_value->firstDrawTimestamp);
                swapBufferTimestamp =
                    static_cast<int64_t>(pAmigoProfilingSubmitInfo->decoded_value->swapBufferTimestamp);
            }
            else
            {
                LogUnsupportedPNext(*header->sType);
            }

            pnext = header->pNext;
        }

        auto queueSubmitBatchId =
            statements.InsertQueueSubmitBatch(queueSubmitId, i, firstDrawTimestamp, swapBufferTimestamp);

        auto [commandBufferInfosValid, commandBufferInfos, commandBufferInfosCount] =
            GetMetaStructArray(submitInfo.pCommandBufferInfos);
        if (!commandBufferInfosValid)
        {
            // pCommandBuffers can be NULL when only performing pipeline synchronization
        }
        else
        {
            for (size_t j = 0; j < commandBufferInfosCount; ++j)
            {
                auto& commandBufferInfo = commandBufferInfos[j];
                auto commandBufferRecordingId = context.GetCommandBufferRecordingId(commandBufferInfo.commandBuffer);

                statements.InsertQueueSubmitBuffer(queueSubmitBatchId, j, commandBufferRecordingId);
            }
        }

        auto [waitSemaphoreInfosValid, waitSemaphoreInfos, waitSemaphoreInfosCount] =
            GetMetaStructArray(submitInfo.pWaitSemaphoreInfos);
        if (waitSemaphoreInfosValid)
        {
            for (size_t j = 0; j < waitSemaphoreInfosCount; ++j)
            {
                auto& semaphoreInfo = waitSemaphoreInfos[j];

                LogUnsupportedPNext(semaphoreInfo.pNext);

                auto semaphoreId = context.GetSemaphoreId(semaphoreInfo.semaphore);

                auto stage = static_cast<int64_t>(semaphoreInfo.decoded_value->stageMask);
                auto value = static_cast<int64_t>(semaphoreInfo.decoded_value->value);
                statements.InsertQueueSubmitSemaphoreWait(queueSubmitBatchId, j, stage, value, semaphoreId);
            }
        }

        auto [signalSemaphoreInfosValid, signalSemaphoreInfos, signalSemaphoreInfosCount] =
            GetMetaStructArray(submitInfo.pSignalSemaphoreInfos);
        if (signalSemaphoreInfosValid)
        {
            for (size_t j = 0; j < signalSemaphoreInfosCount; ++j)
            {
                auto& semaphoreInfo = signalSemaphoreInfos[j];

                LogUnsupportedPNext(semaphoreInfo.pNext);

                auto semaphoreId = context.GetSemaphoreId(semaphoreInfo.semaphore);

                auto value = static_cast<int64_t>(semaphoreInfo.decoded_value->value);
                statements.InsertQueueSubmitSemaphoreSignal(queueSubmitBatchId, j, value, semaphoreId);
            }
        }
    }
}

void VulkanSqliteConsumerExt::Process_vkQueueSubmit2(const ApiCallInfo& callInfo, args::QueueSubmit2& args)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkQueueSubmit2(callInfo, args);

    ProcessQueueSubmit2Info(callInfo, args.result, args.queue, args.submitCount, &args.pSubmits, args.fence);
}

void VulkanSqliteConsumerExt::Process_vkQueueSubmit2KHR(const ApiCallInfo& callInfo, args::QueueSubmit2KHR& args)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkQueueSubmit2KHR(callInfo, args);

    ProcessQueueSubmit2Info(callInfo, args.result, args.queue, args.submitCount, &args.pSubmits, args.fence);
}

void VulkanSqliteConsumerExt::Process_vkQueuePresentKHR(const ApiCallInfo& callInfo, args::QueuePresentKHR& args)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkQueuePresentKHR(callInfo, args);

    auto queueIter = context.queueHandleToId.find(ToInt64(args.queue));
    if (queueIter == context.queueHandleToId.end())
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to create queue debug label, no queue found for handle %" PRIu64, args.queue);
        }
        return;
    }

    auto [presentInfoValid, presentInfo] = GetMetaStructPointer(&args.pPresentInfo);

    const HandlePointerDecoder<VkFence>* pFences = nullptr;
    const Decoded_VkDisplayPresentInfoKHR* displayPresentInfo = nullptr;
    const Decoded_VkPresentIdKHR* presentIdInfo = nullptr;
    const Decoded_VkPresentTimesInfoGOOGLE* presentTimesInfo = nullptr;
    const Decoded_VkSwapchainPresentModeInfoKHR* presentModeInfo = nullptr;
    const Decoded_VkPresentRegionsKHR* presentRegionsInfo = nullptr;

    if (presentInfoValid)
    {
        auto pnext = presentInfo->pNext;
        while (pnext != nullptr)
        {
            auto header = reinterpret_cast<const VulkanMetaStructHeader*>(pnext->GetMetaStructPointer());
            if (*header->sType == gfxrecon::util::GetSType<VkSwapchainPresentFenceInfoKHR>())
            {
                const auto* fenceInfo = reinterpret_cast<const Decoded_VkSwapchainPresentFenceInfoKHR*>(header);
                pFences = &fenceInfo->pFences;
            }
            else if (*header->sType == gfxrecon::util::GetSType<VkDisplayPresentInfoKHR>())
            {
                displayPresentInfo = reinterpret_cast<const Decoded_VkDisplayPresentInfoKHR*>(header);
            }
            else if (*header->sType == gfxrecon::util::GetSType<VkPresentIdKHR>())
            {
                presentIdInfo = reinterpret_cast<const Decoded_VkPresentIdKHR*>(header);
            }
            else if (*header->sType == gfxrecon::util::GetSType<VkPresentTimesInfoGOOGLE>())
            {
                presentTimesInfo = reinterpret_cast<const Decoded_VkPresentTimesInfoGOOGLE*>(header);
            }
            else if (*header->sType == gfxrecon::util::GetSType<VkSwapchainPresentModeInfoKHR>())
            {
                presentModeInfo = reinterpret_cast<const Decoded_VkSwapchainPresentModeInfoKHR*>(header);
            }
            else if (*header->sType == gfxrecon::util::GetSType<VkPresentRegionsKHR>())
            {
                presentRegionsInfo = reinterpret_cast<const Decoded_VkPresentRegionsKHR*>(header);
            }
            else
            {
                LogUnsupportedPNext(*header->sType);
            }

            pnext = header->pNext;
        }
    }

    bool persistent = displayPresentInfo != nullptr && displayPresentInfo->decoded_value->persistent == VK_TRUE;
    auto presentId =
        statements.InsertQueuePresent(queueIter->second, context.currentFrame, this->block_index_, persistent);

    if (!presentInfoValid)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to create additional queue queuePresentId info, invalid pPresentInfo struct");
        }
        return;
    }

    if (displayPresentInfo != nullptr)
    {
        const auto& srcRect = displayPresentInfo->decoded_value->srcRect;
        const auto& dstRect = displayPresentInfo->decoded_value->dstRect;
        statements.InsertQueuePresentRect(
            presentId,
            srcRect.offset.x,
            srcRect.offset.y,
            srcRect.extent.width,
            srcRect.extent.height,
            dstRect.offset.x,
            dstRect.offset.y,
            dstRect.extent.width,
            dstRect.extent.height
        );
    }

    auto [fencesValid, fences, fencesCount] = GetHandleArray(pFences);

    auto [semaphoreWaitsValid, semaphoreWaits, semaphoreWaitsCount] = GetHandleArray(&presentInfo->pWaitSemaphores);
    if (semaphoreWaitsValid)
    {
        for (size_t i = 0; i < semaphoreWaitsCount; ++i)
        {
            auto semaphore = semaphoreWaits[i];
            auto semaphoreId = context.GetSemaphoreId(semaphore);
            statements.InsertQueuePresentSemaphoreWait(presentId, i, semaphoreId);
        }
    }

    auto [presentIdsValid, presentIds, presentIdsCount] = presentIdInfo != nullptr
        ? GetPointerArray(&presentIdInfo->pPresentIds)
        : PointerArray<uint64_t>(false, nullptr, 0);

    auto [presentTimesValid, presentTimes, presentTimesCount] =
        GetMetaStructArray(presentTimesInfo != nullptr ? presentTimesInfo->pTimes : nullptr);

    auto [presentModesValid, presentModes, presentModesCount] = presentModeInfo != nullptr
        ? GetPointerArray(&presentModeInfo->pPresentModes)
        : PointerArray<VkPresentModeKHR>(false, nullptr, 0);

    auto [presentRegionsValid, presentRegions, presentRegionsCount] =
        GetMetaStructArray(presentRegionsInfo != nullptr ? presentRegionsInfo->pRegions : nullptr);

    auto [swapchainsValid, swapchains, swapchainsCount] = GetHandleArray(&presentInfo->pSwapchains);
    auto [imageIndicesValid, imageIndices, imageIndicesCount] = GetPointerArray(&presentInfo->pImageIndices);
    if (swapchainsValid && imageIndicesValid)
    {
        for (size_t i = 0; i < swapchainsCount && i < imageIndicesCount; ++i)
        {
            auto swapchain = swapchains[i];
            auto swapchainId = context.GetSwapchainId(swapchain, true);
            auto imageIndex = imageIndices[i];
            std::optional<int64_t> fenceId = std::nullopt;
            if (fencesValid && i < fencesCount)
            {
                fenceId = context.GetFenceId(fences[i], true);
            }

            std::optional<int64_t> vulkanPresentId = std::nullopt;
            if (presentIdsValid && i < presentIdsCount)
            {
                vulkanPresentId = static_cast<int64_t>(presentIds[i]);
            }

            std::optional<int64_t> googlePresentId = std::nullopt;
            std::optional<int64_t> desiredPresentTime = std::nullopt;
            if (presentTimesValid && i < presentTimesCount)
            {
                const auto& presentTime = presentTimes[i];
                googlePresentId = static_cast<int64_t>(presentTime.decoded_value->presentID);
                desiredPresentTime = static_cast<int64_t>(presentTime.decoded_value->desiredPresentTime);
            }

            std::optional<int64_t> presentMode = std::nullopt;
            if (presentModesValid && i < presentModesCount)
            {
                presentMode = static_cast<int64_t>(presentModes[i]);
            }

            auto queuePresentSwapchainId = statements.InsertQueuePresentSwapchain(
                presentId,
                static_cast<uint32_t>(i),
                swapchainId,
                imageIndex,
                fenceId,
                vulkanPresentId,
                googlePresentId,
                desiredPresentTime,
                presentMode
            );

            if (presentRegionsValid && i < presentRegionsCount)
            {
                const auto& region = presentRegions[i];
                auto [rectsValid, rects, rectsCount] = GetMetaStructArray(region.pRectangles);
                if (rectsValid)
                {
                    for (size_t j = 0; j < rectsCount; ++j)
                    {
                        const auto& rect = rects[j];
                        statements.InsertQueuePresentSwapchainRegion(
                            queuePresentSwapchainId,
                            rect.decoded_value->offset.x,
                            rect.decoded_value->offset.y,
                            rect.decoded_value->extent.width,
                            rect.decoded_value->extent.height,
                            rect.decoded_value->layer
                        );
                    }
                }
            }
        }
    }
}

void VulkanSqliteConsumerExt::Process_vkCreateFence(const ApiCallInfo& callInfo, args::CreateFence& args)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCreateFence(callInfo, args);

    auto [fenceValid, fence] = GetHandle(&args.pFence);
    if (!fenceValid)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to create fence, invalid pFence");
        }
        return;
    }

    auto [createInfoValid, createInfo] = GetMetaStructPointer(&args.pCreateInfo);
    if (!createInfoValid)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to create fence, invalid pCreateInfo struct");
        }
        return;
    }

    std::optional<int64_t> handleTypes = std::nullopt;

    auto pnext = createInfo->pNext;
    while (pnext != nullptr)
    {
        auto header = reinterpret_cast<const VulkanMetaStructHeader*>(pnext->GetMetaStructPointer());
        if (*header->sType == gfxrecon::util::GetSType<VkExportFenceCreateInfo>())
        {
            const auto* pExportFenceCreateInfo = reinterpret_cast<const Decoded_VkExportFenceCreateInfo*>(header);
            handleTypes = static_cast<int64_t>(pExportFenceCreateInfo->decoded_value->handleTypes);
        }
        else
        {
            LogUnsupportedPNext(*header->sType);
        }

        pnext = header->pNext;
    }

    auto flags = createInfo->decoded_value->flags;

    auto fenceId = statements.InsertFence(fence, args.device, flags, handleTypes, this->block_index_);

    statements.InsertFenceSyncScope(ToInt64(fence), fenceId, this->block_index_);
}

void VulkanSqliteConsumerExt::Process_vkDestroyFence(const ApiCallInfo& callInfo, args::DestroyFence& args)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkDestroyFence(callInfo, args);

    if (auto id = context.ExtractId(args.fence, context.fenceHandleToId, "fence", this->block_index_))
    {
        statements.DestroyObject(statements.destroyFenceUpdateStatement, this->block_index_, *id);
        context.ExtractId(args.fence, context.fenceHandleToSyncScopeId, "fence instance", this->block_index_);
    }
}

void VulkanSqliteConsumerExt::Process_vkResetFences(const ApiCallInfo& callInfo, args::ResetFences& args)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkResetFences(callInfo, args);

    auto [fencesValid, fences, fencesCount] = GetHandleArray(&args.pFences);
    if (!fencesValid)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to reset fences, invalid pFences array");
        }
        return;
    }

    for (size_t i = 0; i < fencesCount; ++i)
    {
        // update the old fence instance
        auto fence = fences[i];
        if (auto fenceSyncScopeId =
                context.ExtractId(fence, context.fenceHandleToSyncScopeId, "fence instance", this->block_index_))
        {
            statements.ResetFenceSyncScope(*fenceSyncScopeId, this->block_index_);
        }

        // create a new fence instance
        auto fenceHandle = ToInt64(fence);
        auto fenceId = context.GetFenceId(fence, args.result != VK_SUCCESS);
        if (!fenceId)
        {
            return;
        }
        statements.InsertFenceSyncScope(fenceHandle, *fenceId, this->block_index_);
    }
}

void VulkanSqliteConsumerExt::Process_vkWaitForFences(const ApiCallInfo& callInfo, args::WaitForFences& args)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkWaitForFences(callInfo, args);

    auto [fencesValid, fences, fencesCount] = GetHandleArray(&args.pFences);
    if (!fencesValid)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to wait for fences, invalid pFences array");
        }
        return;
    }

    for (size_t i = 0; i < fencesCount; ++i)
    {
        // update the old fence instance
        auto fence = fences[i];
        if (auto fenceSyncScopeId = context.GetFenceSyncScopeId(fence))
        {
            statements.WaitFenceSyncScope(*fenceSyncScopeId, this->block_index_);
        }
    }
}

void VulkanSqliteConsumerExt::Process_vkCreateSemaphore(const ApiCallInfo& callInfo, args::CreateSemaphore& args)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCreateSemaphore(callInfo, args);

    auto [semaphoreValid, semaphore] = GetHandle(&args.pSemaphore);
    if (!semaphoreValid)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to create semaphore, invalid pSemaphore");
        }
        return;
    }

    auto [createInfoValid, createInfo] = GetMetaStructPointer(&args.pCreateInfo);
    if (!createInfoValid)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to create semaphore, invalid pCreateInfo struct");
        }
        return;
    }

    auto semaphoreType = VK_SEMAPHORE_TYPE_BINARY;
    uint64_t initialValue = 0;
    std::optional<int64_t> handleTypes = std::nullopt;

    auto pnext = createInfo->pNext;
    while (pnext != nullptr)
    {
        auto header = reinterpret_cast<const VulkanMetaStructHeader*>(pnext->GetMetaStructPointer());
        if (*header->sType == gfxrecon::util::GetSType<VkSemaphoreTypeCreateInfo>())
        {
            const auto* pSemaphoreCreateInfo = reinterpret_cast<const Decoded_VkSemaphoreTypeCreateInfo*>(header);
            semaphoreType = pSemaphoreCreateInfo->decoded_value->semaphoreType;
            initialValue = pSemaphoreCreateInfo->decoded_value->initialValue;
        }
        else if (*header->sType == gfxrecon::util::GetSType<VkExportSemaphoreCreateInfo>())
        {
            const auto* pExportSemaphoreCreateInfo =
                reinterpret_cast<const Decoded_VkExportSemaphoreCreateInfo*>(header);
            handleTypes = static_cast<int64_t>(pExportSemaphoreCreateInfo->decoded_value->handleTypes);
        }
        else
        {
            LogUnsupportedPNext(*header->sType);
        }

        pnext = header->pNext;
    }

    auto semaphoreId = statements.InsertSemaphore(
        semaphore, args.device, semaphoreType, initialValue, handleTypes, this->block_index_
    );

    // This line incorrectly generates warning C26813 "Use 'bitwise and' to check if a flag is set" unless it is
    // suppressed before Vulkan headers are included. VkSemaphoreType is not a bit flag enum (it just only has members
    // with values 0 and 1)
    if (semaphoreType == VK_SEMAPHORE_TYPE_TIMELINE)
    {
        statements.InsertSemaphoreSignal(semaphoreId, initialValue, this->block_index_);
    }
}

void VulkanSqliteConsumerExt::Process_vkDestroySemaphore(const ApiCallInfo& callInfo, args::DestroySemaphore& args)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkDestroySemaphore(callInfo, args);

    if (auto id = context.ExtractId(args.semaphore, context.semaphoreHandleToId, "semaphore", this->block_index_))
    {
        statements.DestroyObject(statements.destroySemaphoreUpdateStatement, this->block_index_, *id);
    }
}

void VulkanSqliteConsumerExt::Process_VkSemaphoreWaitInfo(
    const ApiCallInfo& callInfo,
    VkResult returnValue,
    format::HandleId device,
    StructPointerDecoder<Decoded_VkSemaphoreWaitInfo>* pWaitInfo,
    uint64_t timeout
)
{
    auto [waitInfoValid, waitInfo] = GetMetaStructPointer(pWaitInfo);
    if (!waitInfoValid)
    {
        if (returnValue == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to create semaphore wait, invalid pWaitInfo struct");
        }
        return;
    }

    LogUnsupportedPNext(waitInfo->pNext);

    auto [semaphoresValid, semaphores, semaphoresCount] = GetHandleArray(&waitInfo->pSemaphores);
    if (!semaphoresValid)
    {
        if (returnValue == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to create semaphore wait, invalid pSemaphores array");
        }
        return;
    }

    auto [valuesValid, values, valuesCount] = GetPointerArray(&waitInfo->pValues);
    if (!valuesValid)
    {
        if (returnValue == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to create semaphore wait, invalid pValues array");
        }
        return;
    }

    for (size_t i = 0; i < semaphoresCount; ++i)
    {
        auto semaphore = semaphores[i];
        // TODO: waitFlags corresponds to info about this specific wait call, not the specific semaphore; storing it in
        // semaphoreWaits may not make sense
        auto waitFlags = waitInfo->decoded_value->flags;

        // pValues may have fewer elements than pSemaphores (e.g. binary semaphores with NULL pValues decoded as
        // single element), so guard against OOB access
        const auto value = (i < valuesCount) ? values[i] : uint64_t(0);

        statements.InsertSemaphoreWait(semaphore, value, i, waitFlags, timeout, this->block_index_);
    }
}

void VulkanSqliteConsumerExt::Process_VkSemaphoreSignalInfo(
    const ApiCallInfo& callInfo,
    VkResult returnValue,
    format::HandleId device,
    StructPointerDecoder<Decoded_VkSemaphoreSignalInfo>* pSignalInfo
)
{
    auto [signalInfoValid, signalInfo] = GetMetaStructPointer(pSignalInfo);
    if (!signalInfoValid)
    {
        if (returnValue == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to create semaphore signal, invalid pSignal struct");
        }
        return;
    }

    LogUnsupportedPNext(signalInfo->pNext);

    auto semaphore = signalInfo->semaphore;
    auto semaphoreId = context.GetSemaphoreId(semaphore);

    auto value = signalInfo->decoded_value->value;

    statements.InsertSemaphoreSignal(semaphoreId, value, this->block_index_);
}

void VulkanSqliteConsumerExt::Process_vkWaitSemaphores(const ApiCallInfo& callInfo, args::WaitSemaphores& args)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkWaitSemaphores(callInfo, args);

    Process_VkSemaphoreWaitInfo(callInfo, args.result, args.device, &args.pWaitInfo, args.timeout);
}

void VulkanSqliteConsumerExt::Process_vkSignalSemaphore(const ApiCallInfo& callInfo, args::SignalSemaphore& args)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkSignalSemaphore(callInfo, args);

    Process_VkSemaphoreSignalInfo(callInfo, args.result, args.device, &args.pSignalInfo);
}

void VulkanSqliteConsumerExt::Process_vkWaitSemaphoresKHR(const ApiCallInfo& callInfo, args::WaitSemaphoresKHR& args)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkWaitSemaphoresKHR(callInfo, args);

    Process_VkSemaphoreWaitInfo(callInfo, args.result, args.device, &args.pWaitInfo, args.timeout);
}

void VulkanSqliteConsumerExt::Process_vkSignalSemaphoreKHR(const ApiCallInfo& callInfo, args::SignalSemaphoreKHR& args)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkSignalSemaphoreKHR(callInfo, args);

    Process_VkSemaphoreSignalInfo(callInfo, args.result, args.device, &args.pSignalInfo);
}

void VulkanSqliteConsumerExt::Process_vkCreateEvent(const ApiCallInfo& callInfo, args::CreateEvent& args)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCreateEvent(callInfo, args);

    auto [eventValid, event] = GetHandle(&args.pEvent);
    if (!eventValid)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to create event, invalid pEvent");
        }
        return;
    }

    auto [createInfoValid, createInfo] = GetMetaStructPointer(&args.pCreateInfo);
    if (!createInfoValid)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to create event, invalid pCreateInfo struct");
        }
        return;
    }

    LogUnsupportedPNext(createInfo->pNext);

    auto flags = createInfo->decoded_value->flags;
    statements.InsertEvent(event, args.device, flags, this->block_index_);
}

void VulkanSqliteConsumerExt::Process_vkDestroyEvent(const ApiCallInfo& callInfo, args::DestroyEvent& args)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkDestroyEvent(callInfo, args);

    if (auto id = context.ExtractId(args.event, context.eventHandleToId, "event", this->block_index_))
    {
        statements.DestroyObject(statements.destroyEventUpdateStatement, this->block_index_, *id);
    }
}

void VulkanSqliteConsumerExt::Process_vkCreateQueryPool(const ApiCallInfo& callInfo, args::CreateQueryPool& args)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCreateQueryPool(callInfo, args);

    auto [queryPoolValid, queryPool] = GetHandle(&args.pQueryPool);
    if (!queryPoolValid)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to create query pool, invalid pQueryPool");
        }
        return;
    }

    auto [createInfoValid, createInfo] = GetMetaStructPointer(&args.pCreateInfo);
    if (!createInfoValid)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to create query pool, invalid pCreateInfo struct");
        }
        return;
    }

    LogUnsupportedPNext(createInfo->pNext);

    auto& ci = *createInfo->decoded_value;

    statements.InsertQueryPool(
        queryPool, args.device, ci.flags, ci.queryType, ci.queryCount, ci.pipelineStatistics, this->block_index_
    );
}

void VulkanSqliteConsumerExt::Process_vkDestroyQueryPool(const ApiCallInfo& callInfo, args::DestroyQueryPool& args)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkDestroyQueryPool(callInfo, args);

    if (auto id = context.ExtractId(args.queryPool, context.queryPoolHandleToId, "queryPool", this->block_index_))
    {
        statements.DestroyObject(statements.destroyQueryPoolUpdateStatement, this->block_index_, *id);
    }
}

void VulkanSqliteConsumerExt::Process_vkCreateShadersEXT(const ApiCallInfo& callInfo, args::CreateShadersEXT& args)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCreateShadersEXT(callInfo, args);

    auto [shadersValid, shaders, shadersCount] = GetHandleArray(&args.pShaders);
    if (!shadersValid)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to create shader objects, invalid pShaders array");
        }
        return;
    }

    auto [createInfosValid, createInfos, createInfosCount] = GetMetaStructArray(&args.pCreateInfos);
    if (!createInfosValid)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to create shader objects, invalid pCreateInfos struct array");
        }
        return;
    }

    for (size_t i = 0; i < createInfosCount; ++i)
    {
        if (shadersCount <= i)
        {
            if (args.result == VK_SUCCESS)
            {
                LOG_CMD_WARNING("Failed to create shader object, invalid pShaders count");
            }
            return;
        }

        auto& createInfo = createInfos[i];

        LogUnsupportedPNext(createInfo.pNext);

        auto flags = createInfo.decoded_value->flags;
        auto stage = createInfo.decoded_value->stage;
        auto nextStage = createInfo.decoded_value->nextStage;
        auto codeType = createInfo.decoded_value->codeType;
        auto codeSize = createInfo.decoded_value->codeSize;
        std::optional<std::string_view> entryPointName;
        if (createInfo.decoded_value->pName != nullptr)
        {
            entryPointName = createInfo.decoded_value->pName;
        }
        else
        {
            LOG_CMD_WARNING("Shader object create info has no pName, setting entryPointName to NULL");
        }

        auto shader = shaders[i];
        auto shaderObjectId = statements.InsertShaderObject(
            shader, args.device, flags, stage, nextStage, codeType, codeSize, entryPointName, this->block_index_
        );

        auto [layoutsValid, layouts, layoutsCount] = GetHandleArray(&createInfo.pSetLayouts);
        if (!layoutsValid)
        {
            if (args.result == VK_SUCCESS)
            {
                LOG_CMD_WARNING("Failed to create shader object descriptor set layout, invalid pSetLayouts array");
            }
        }
        else
        {
            for (size_t j = 0; j < layoutsCount; ++j)
            {
                auto layout = layouts[j];
                auto layoutId = context.GetDescriptorSetLayoutId(layout);

                statements.InsertShaderObjectDescriptorSetLayout(shaderObjectId, j, layoutId);
            }
        }

        auto [pushConstantRangesValid, pushConstantRanges, pushConstantRangesCount] =
            GetMetaStructArray(createInfo.pPushConstantRanges);
        if (!pushConstantRangesValid)
        {
            if (args.result == VK_SUCCESS)
            {
                LOG_CMD_WARNING(
                    "Failed to create shader object push constant ranges, invalid pPushConstantRanges array"
                );
            }
        }
        else
        {
            for (size_t j = 0; j < pushConstantRangesCount; ++j)
            {
                auto& range = pushConstantRanges[j];
                auto stageFlags = range.decoded_value->stageFlags;
                auto offset = range.decoded_value->offset;
                auto size = range.decoded_value->size;

                statements.InsertShaderObjectPushConstantRange(shaderObjectId, j, stageFlags, offset, size);
            }
        }
    }
}

void VulkanSqliteConsumerExt::Process_vkDestroyShaderEXT(const ApiCallInfo& callInfo, args::DestroyShaderEXT& args)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkDestroyShaderEXT(callInfo, args);

    if (auto id = context.ExtractId(args.shader, context.shaderObjectHandleToId, "shader", this->block_index_))
    {
        statements.DestroyObject(statements.destroyShaderObjectUpdateStatement, this->block_index_, *id);
    }
}

void VulkanSqliteConsumerExt::Process_vkCreateShaderModule(const ApiCallInfo& callInfo, args::CreateShaderModule& args)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCreateShaderModule(callInfo, args);

    auto [shaderModuleValid, shaderModule] = GetHandle(&args.pShaderModule);
    if (!shaderModuleValid)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to create shader module, invalid pShaderModule");
        }
        return;
    }

    auto [createInfoValid, createInfo] = GetMetaStructPointer(&args.pCreateInfo);
    if (!createInfoValid)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to create shader module, invalid pCreateInfo");
        }
        return;
    }

    LogUnsupportedPNext(createInfo->pNext);

    auto codeSize = createInfo->decoded_value->codeSize;

    statements.InsertShaderModule(shaderModule, args.device, codeSize, this->block_index_);
}

void VulkanSqliteConsumerExt::Process_vkDestroyShaderModule(
    const ApiCallInfo& callInfo, args::DestroyShaderModule& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkDestroyShaderModule(callInfo, args);

    if (auto id =
            context.ExtractId(args.shaderModule, context.shaderModuleHandleToId, "shaderModule", this->block_index_))
    {
        statements.DestroyObject(statements.destroyShaderModuleUpdateStatement, this->block_index_, *id);
    }
}

void VulkanSqliteConsumerExt::Process_vkCreateValidationCacheEXT(
    const ApiCallInfo& callInfo, args::CreateValidationCacheEXT& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCreateValidationCacheEXT(callInfo, args);

    auto [validationCacheValid, validationCache] = GetHandle(&args.pValidationCache);
    if (!validationCacheValid)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to create validation cache, invalid pValidationCache");
        }
        return;
    }

    auto [createInfoValid, createInfo] = GetMetaStructPointer(&args.pCreateInfo);
    if (!createInfoValid)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to create validation cache, invalid pCreateInfo");
        }
        return;
    }

    LogUnsupportedPNext(createInfo->pNext);

    auto initialDataSize = createInfo->decoded_value->initialDataSize;

    statements.InsertValidationCache(validationCache, args.device, initialDataSize, this->block_index_);
}

void VulkanSqliteConsumerExt::Process_vkDestroyValidationCacheEXT(
    const ApiCallInfo& callInfo, args::DestroyValidationCacheEXT& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkDestroyValidationCacheEXT(callInfo, args);

    if (auto id = context.ExtractId(
            args.validationCache, context.validationCacheHandleToId, "validationCache", this->block_index_
        ))
    {
        statements.DestroyObject(statements.destroyValidationCacheUpdateStatement, this->block_index_, *id);
    }
}

void VulkanSqliteConsumerExt::Process_vkCreatePipelineCache(
    const ApiCallInfo& callInfo, args::CreatePipelineCache& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCreatePipelineCache(callInfo, args);

    auto [pipelineCacheValid, pipelineCache] = GetHandle(&args.pPipelineCache);
    if (!pipelineCacheValid)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to create pipeline cache, invalid pPipelineCache");
        }
        return;
    }

    auto [createInfoValid, createInfo] = GetMetaStructPointer(&args.pCreateInfo);
    if (!createInfoValid)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to create pipeline cache, invalid pCreateInfo");
        }
        return;
    }

    LogUnsupportedPNext(createInfo->pNext);

    auto& ci = *createInfo->decoded_value;

    // TODO need to figure out how to pack the custom structs into the db
    // we may not need the cache data
    // See original vulkan_json_consumer_base.cpp handling for reference

    statements.InsertPipelineCache(pipelineCache, args.device, ci.flags, ci.initialDataSize, this->block_index_);
}

void VulkanSqliteConsumerExt::Process_vkDestroyPipelineCache(
    const ApiCallInfo& callInfo, args::DestroyPipelineCache& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkDestroyPipelineCache(callInfo, args);

    if (auto id =
            context.ExtractId(args.pipelineCache, context.pipelineCacheHandleToId, "pipelineCache", this->block_index_))
    {
        statements.DestroyObject(statements.destroyPipelineCacheUpdateStatement, this->block_index_, *id);
    }
}

std::optional<int64_t> VulkanSqliteConsumerExt::GetBasePipelineId(
    VkResult returnValue,
    const Decoded_VkGraphicsPipelineCreateInfo& createInfo,
    const format::HandleId* pipelines,
    size_t currentPipelineIndex
)
{
    std::optional<int64_t> basePipelineId = std::nullopt;

    if (createInfo.decoded_value->flags & VK_PIPELINE_CREATE_DERIVATIVE_BIT)
    {
        auto basePipelineHandle = createInfo.basePipelineHandle;
        if (basePipelineHandle == format::kNullHandleId)
        {
            if (createInfo.decoded_value->basePipelineIndex < 0)
            {
                if (returnValue == VK_SUCCESS)
                {
                    GFXRECON_SQLITE_LOG_WARNING_AT(
                        this->block_index_,
                        "Derivative pipeline has null basePipelineHandle and basePipelineIndex %d is out of range, "
                        "setting foreign key to NULL",
                        createInfo.decoded_value->basePipelineIndex
                    );
                }
            }
            else if (static_cast<size_t>(createInfo.decoded_value->basePipelineIndex) >= currentPipelineIndex)
            {
                if (returnValue == VK_SUCCESS)
                {
                    GFXRECON_SQLITE_LOG_WARNING_AT(
                        this->block_index_,
                        "Derivative pipeline has null basePipelineHandle and basePipelineIndex %d is for a "
                        "non-created pipeline at index %" PRIu64 ", setting foreign key to NULL",
                        createInfo.decoded_value->basePipelineIndex,
                        currentPipelineIndex
                    );
                }
            }
            else
            {
                basePipelineHandle = pipelines[createInfo.decoded_value->basePipelineIndex];
            }
        }
        else if (returnValue == VK_SUCCESS && createInfo.decoded_value->basePipelineIndex != -1)
        {
            GFXRECON_SQLITE_LOG_WARNING_AT(
                this->block_index_,
                "Derivative pipeline has both basePipelineHandle and basePipelineIndex "
                "set; using basePipelineHandle"
            );
        }

        if (basePipelineHandle != format::kNullHandleId)
        {
            auto basePipelineIter = context.pipelineHandleToId.find(ToInt64(basePipelineHandle));
            if (basePipelineIter == context.pipelineHandleToId.end())
            {
                GFXRECON_SQLITE_LOG_WARNING_AT(
                    this->block_index_,
                    "Failed to find base pipeline with handle %" PRIu64 ", setting foreign key to NULL",
                    basePipelineHandle
                );
            }
            else
            {
                basePipelineId = basePipelineIter->second;
            }
        }
    }

    return basePipelineId;
}

std::unordered_map<VkGraphicsPipelineLibraryFlagBitsEXT, VulkanSqliteConsumerExt::LibraryInfo>
VulkanSqliteConsumerExt::GetPipelineLibraryInfo(
    format::HandleId pipelineHandle, size_t libraryCount, const format::HandleId* libraryHandles
)
{
    std::unordered_map<VkGraphicsPipelineLibraryFlagBitsEXT, VulkanSqliteConsumerExt::LibraryInfo> libraries;

    for (uint64_t libraryIndex = 0; libraryIndex < libraryCount; libraryIndex++)
    {
        auto libraryPipelineIter = context.pipelineHandleToId.find(ToInt64(libraryHandles[libraryIndex]));
        if (libraryPipelineIter == context.pipelineHandleToId.end())
        {
            GFXRECON_SQLITE_LOG_WARNING_AT(
                this->block_index_,
                "Failed to find library pipeline with handle %" PRIu64 "; ignoring",
                libraryHandles[libraryIndex]
            );
            continue;
        }

        auto lookup = statements.LookupPipelineLibraryFlags(libraryPipelineIter->second);

        if (!lookup.found)
        {
            GFXRECON_SQLITE_LOG_WARNING_AT(
                this->block_index_,
                "Failed to look up library pipeline with handle %" PRIu64 "; ignoring",
                libraryHandles[libraryIndex]
            );
            continue;
        }

        LibraryInfo info{};
        info.pipelineHandle = libraryHandles[libraryIndex];
        info.pipelineId = libraryPipelineIter->second;
        if (lookup.flags.has_value())
        {
            info.flags = static_cast<VkPipelineCreateFlagBits2>(lookup.flags.value());
        }
        else
        {
            GFXRECON_SQLITE_LOG_WARNING_AT(
                this->block_index_,
                "Failed to look up library pipeline flags with handle %" PRIu64 "; ignoring",
                libraryHandles[libraryIndex]
            );
            continue;
        }
        if (lookup.libraryFlags.has_value())
        {
            info.libraryFlags = static_cast<VkGraphicsPipelineLibraryFlagsEXT>(lookup.libraryFlags.value());
        }
        else
        {
            GFXRECON_SQLITE_LOG_WARNING_AT(
                this->block_index_,
                "Failed to look up library pipeline library flags with handle %" PRIu64 "; ignoring",
                libraryHandles[libraryIndex]
            );
            continue;
        }
        info.renderPass = lookup.renderPassId;

        for (auto libraryFlag : { VK_GRAPHICS_PIPELINE_LIBRARY_VERTEX_INPUT_INTERFACE_BIT_EXT,
                                  VK_GRAPHICS_PIPELINE_LIBRARY_PRE_RASTERIZATION_SHADERS_BIT_EXT,
                                  VK_GRAPHICS_PIPELINE_LIBRARY_FRAGMENT_SHADER_BIT_EXT,
                                  VK_GRAPHICS_PIPELINE_LIBRARY_FRAGMENT_OUTPUT_INTERFACE_BIT_EXT })
        {
            if (info.libraryFlags & libraryFlag)
            {
                if (libraries.contains(libraryFlag))
                {
                    GFXRECON_SQLITE_LOG_WARNING_AT(
                        this->block_index_,
                        "Pipeline with handle %" PRIu64 " has flag %u on both library %" PRIu64 " and %" PRIu64
                        "; ignoring second",
                        pipelineHandle,
                        libraries[libraryFlag].pipelineHandle,
                        libraryHandles[libraryIndex]
                    );
                    continue;
                }
                else
                {
                    libraries.emplace(libraryFlag, info);
                }
            }
        }
    }

    return libraries;
}

// https://registry.khronos.org/vulkan/specs/latest/man/html/VkGraphicsPipelineCreateInfo.html#pipelines-graphics-subsets-dynamic-state
// The spec is somewhat vague about how dynamic states work with pipeline libraries, saying that dynamic states that are
// "not otherwise statically set by one of the state subsets used to create the pipeline" must be ignored. It doesn't
// provide a list of dynamic states that correspond to each state subset. I did find 3 implementations, though each one
// is slightly different:
// https://github.com/GPUOpen-Drivers/xgl/blob/f1409335d242ba9007b108f10a8c5bdb7372e275/icd/api/graphics_pipeline_common.cpp#L46-L180
// (+https://github.com/GPUOpen-Drivers/xgl/blob/f1409335d242ba9007b108f10a8c5bdb7372e275/icd/api/graphics_pipeline_common.cpp#L451-L487)
// https://github.com/KhronosGroup/VK-GL-CTS/blob/69ec1790cb7c1b72a758a3562aa4e511caaef780/external/vulkancts/framework/vulkan/vkPipelineConstructionUtil.cpp#L2194-L2335
// https://github.com/KhronosGroup/Vulkan-ValidationLayers/blob/9ff27ff9e3652dc0d13cc6c48dd1c8e2253afaec/layers/state_tracker/pipeline_state.cpp#L219-L369
//
// This is not addressed by the original proposal, either:
// https://github.com/KhronosGroup/Vulkan-Docs/blob/main/proposals/VK_EXT_graphics_pipeline_library.adoc
//
// An additional complication is that the spec states that "Any linked library that has dynamic state enabled that same
// dynamic state must also be enabled in all the other linked libraries to which that dynamic state applies." This does
// not appear to be enforced by any validation rule currently, and the different implementations disagree as to what
// dynamic states apply to multiple pipeline state subsets. We handle this by treating a state dynamic state as enabled
// if it is enabled in any of the linked libraries.
//
// See spec issue at https://github.com/KhronosGroup/Vulkan-Docs/issues/2504
static const std::unordered_set<VkDynamicState> VERTEX_INPUT_DYNAMIC_STATES{
    VK_DYNAMIC_STATE_PRIMITIVE_RESTART_ENABLE,
    VK_DYNAMIC_STATE_PRIMITIVE_TOPOLOGY,
    VK_DYNAMIC_STATE_VERTEX_INPUT_BINDING_STRIDE,
    VK_DYNAMIC_STATE_VERTEX_INPUT_EXT
};
static const std::unordered_set<VkDynamicState> PRE_RASTERIZATION_SHADERS_DYNAMIC_STATES{
    // Only listed here in Vulkan-ValidationLayers. Also listed in fragment shader and fragment output
    VK_DYNAMIC_STATE_ATTACHMENT_FEEDBACK_LOOP_ENABLE_EXT,
    VK_DYNAMIC_STATE_CONSERVATIVE_RASTERIZATION_MODE_EXT,
    VK_DYNAMIC_STATE_CULL_MODE,
    VK_DYNAMIC_STATE_DEPTH_BIAS,
    VK_DYNAMIC_STATE_DEPTH_BIAS_ENABLE,
    VK_DYNAMIC_STATE_DEPTH_CLAMP_ENABLE_EXT,
    VK_DYNAMIC_STATE_DEPTH_CLAMP_RANGE_EXT,
    VK_DYNAMIC_STATE_DEPTH_CLIP_ENABLE_EXT,
    VK_DYNAMIC_STATE_DEPTH_CLIP_NEGATIVE_ONE_TO_ONE_EXT,
    VK_DYNAMIC_STATE_DISCARD_RECTANGLE_ENABLE_EXT, // Only listed in Vulkan-ValidationLayers
    VK_DYNAMIC_STATE_DISCARD_RECTANGLE_EXT,
    VK_DYNAMIC_STATE_DISCARD_RECTANGLE_MODE_EXT,  // Only listed in Vulkan-ValidationLayers
    VK_DYNAMIC_STATE_EXCLUSIVE_SCISSOR_ENABLE_NV, // Only listed in Vulkan-ValidationLayers
    VK_DYNAMIC_STATE_EXCLUSIVE_SCISSOR_NV,
    VK_DYNAMIC_STATE_EXTRA_PRIMITIVE_OVERESTIMATION_SIZE_EXT,
    // Also listed in fragment shader and fragment output
    VK_DYNAMIC_STATE_FRAGMENT_SHADING_RATE_KHR,
    VK_DYNAMIC_STATE_FRONT_FACE,
    VK_DYNAMIC_STATE_LINE_RASTERIZATION_MODE_EXT,
    VK_DYNAMIC_STATE_LINE_STIPPLE,
    VK_DYNAMIC_STATE_LINE_STIPPLE_ENABLE_EXT,
    VK_DYNAMIC_STATE_LINE_WIDTH,
    VK_DYNAMIC_STATE_PATCH_CONTROL_POINTS_EXT,
    VK_DYNAMIC_STATE_POLYGON_MODE_EXT,
    VK_DYNAMIC_STATE_PROVOKING_VERTEX_MODE_EXT,
    VK_DYNAMIC_STATE_RASTERIZATION_STREAM_EXT,
    VK_DYNAMIC_STATE_RASTERIZER_DISCARD_ENABLE,
    VK_DYNAMIC_STATE_SCISSOR,
    VK_DYNAMIC_STATE_SCISSOR_WITH_COUNT,
    VK_DYNAMIC_STATE_SHADING_RATE_IMAGE_ENABLE_NV,
    VK_DYNAMIC_STATE_TESSELLATION_DOMAIN_ORIGIN_EXT,
    VK_DYNAMIC_STATE_VIEWPORT,
    VK_DYNAMIC_STATE_VIEWPORT_COARSE_SAMPLE_ORDER_NV,
    VK_DYNAMIC_STATE_VIEWPORT_SHADING_RATE_PALETTE_NV,
    VK_DYNAMIC_STATE_VIEWPORT_SWIZZLE_NV,
    VK_DYNAMIC_STATE_VIEWPORT_WITH_COUNT,
    VK_DYNAMIC_STATE_VIEWPORT_W_SCALING_ENABLE_NV,
    VK_DYNAMIC_STATE_VIEWPORT_W_SCALING_NV
};
static const std::unordered_set<VkDynamicState> FRAGMENT_SHADER_DYNAMIC_STATES{
    VK_DYNAMIC_STATE_ALPHA_TO_COVERAGE_ENABLE_EXT, // Also listed in fragment output
    VK_DYNAMIC_STATE_ALPHA_TO_ONE_ENABLE_EXT,      // Also listed in fragment output
    // Only listed here in Vulkan-ValidationLayers. Also listed in pre-rasterization shader and fragment output
    VK_DYNAMIC_STATE_ATTACHMENT_FEEDBACK_LOOP_ENABLE_EXT,
    VK_DYNAMIC_STATE_COVERAGE_MODULATION_MODE_NV,         // Also listed in fragment output
    VK_DYNAMIC_STATE_COVERAGE_MODULATION_TABLE_ENABLE_NV, // Also listed in fragment output
    VK_DYNAMIC_STATE_COVERAGE_MODULATION_TABLE_NV,        // Also listed in fragment output
    VK_DYNAMIC_STATE_COVERAGE_REDUCTION_MODE_NV,          // Also listed in fragment output
    VK_DYNAMIC_STATE_COVERAGE_TO_COLOR_ENABLE_NV,         // Also listed in fragment output
    VK_DYNAMIC_STATE_COVERAGE_TO_COLOR_LOCATION_NV,       // Also listed in fragment output
    VK_DYNAMIC_STATE_DEPTH_BOUNDS,
    VK_DYNAMIC_STATE_DEPTH_BOUNDS_TEST_ENABLE,
    VK_DYNAMIC_STATE_DEPTH_COMPARE_OP,
    VK_DYNAMIC_STATE_DEPTH_TEST_ENABLE,
    VK_DYNAMIC_STATE_DEPTH_WRITE_ENABLE,
    // Also listed in pre-rasterization shader and fragment output
    VK_DYNAMIC_STATE_FRAGMENT_SHADING_RATE_KHR,
    VK_DYNAMIC_STATE_RASTERIZATION_SAMPLES_EXT,              // Also listed in fragment output
    VK_DYNAMIC_STATE_REPRESENTATIVE_FRAGMENT_TEST_ENABLE_NV, // Also listed in fragment output
    VK_DYNAMIC_STATE_SAMPLE_LOCATIONS_ENABLE_EXT,            // Also listed in fragment output
    VK_DYNAMIC_STATE_SAMPLE_LOCATIONS_EXT,                   // Also listed in fragment output
    VK_DYNAMIC_STATE_SAMPLE_MASK_EXT,                        // Also listed in fragment output
    VK_DYNAMIC_STATE_STENCIL_COMPARE_MASK,
    VK_DYNAMIC_STATE_STENCIL_OP,
    VK_DYNAMIC_STATE_STENCIL_REFERENCE,
    VK_DYNAMIC_STATE_STENCIL_TEST_ENABLE,
    VK_DYNAMIC_STATE_STENCIL_WRITE_MASK
};
static std::unordered_set<VkDynamicState> FRAGMENT_OUTPUT_DYNAMIC_STATES{
    VK_DYNAMIC_STATE_ALPHA_TO_COVERAGE_ENABLE_EXT, // Also listed in fragment shader
    VK_DYNAMIC_STATE_ALPHA_TO_ONE_ENABLE_EXT,      // Also listed in fragment shader
    // Also listed in pre-rasterization shader and fragment shader
    VK_DYNAMIC_STATE_ATTACHMENT_FEEDBACK_LOOP_ENABLE_EXT,
    VK_DYNAMIC_STATE_BLEND_CONSTANTS,
    VK_DYNAMIC_STATE_COLOR_BLEND_ADVANCED_EXT,
    VK_DYNAMIC_STATE_COLOR_BLEND_ENABLE_EXT,
    VK_DYNAMIC_STATE_COLOR_BLEND_EQUATION_EXT,
    VK_DYNAMIC_STATE_COLOR_WRITE_ENABLE_EXT,
    VK_DYNAMIC_STATE_COLOR_WRITE_MASK_EXT,
    VK_DYNAMIC_STATE_COVERAGE_MODULATION_MODE_NV,         // Also listed in fragment shader
    VK_DYNAMIC_STATE_COVERAGE_MODULATION_TABLE_ENABLE_NV, // Also listed in fragment shader
    VK_DYNAMIC_STATE_COVERAGE_MODULATION_TABLE_NV,        // Also listed in fragment shader
    VK_DYNAMIC_STATE_COVERAGE_REDUCTION_MODE_NV,          // Also listed in fragment shader
    VK_DYNAMIC_STATE_COVERAGE_TO_COLOR_ENABLE_NV,         // Also listed in fragment shader
    VK_DYNAMIC_STATE_COVERAGE_TO_COLOR_LOCATION_NV,       // Also listed in fragment shader
    // Only listed here in VK-GL-CTS; also listed in pre-rasterization shader and fragment shader
    VK_DYNAMIC_STATE_FRAGMENT_SHADING_RATE_KHR,
    VK_DYNAMIC_STATE_LOGIC_OP_ENABLE_EXT,
    VK_DYNAMIC_STATE_LOGIC_OP_EXT,
    VK_DYNAMIC_STATE_RASTERIZATION_SAMPLES_EXT, // Also listed in fragment shader
    // Only listed here in VK-GL-CTS; also listed in fragment shader
    VK_DYNAMIC_STATE_REPRESENTATIVE_FRAGMENT_TEST_ENABLE_NV,
    VK_DYNAMIC_STATE_SAMPLE_LOCATIONS_ENABLE_EXT, // Also listed in fragment shader
    VK_DYNAMIC_STATE_SAMPLE_LOCATIONS_EXT,        // Also listed in fragment shader
    VK_DYNAMIC_STATE_SAMPLE_MASK_EXT              // Also listed in fragment shader
};
static std::unordered_set<VkDynamicState> RAY_TRACING_DYNAMIC_STATES{
    VK_DYNAMIC_STATE_RAY_TRACING_PIPELINE_STACK_SIZE_KHR
};

void VulkanSqliteConsumerExt::ProcessPipelineDynamicStateCreateInfo(
    const StructPointerDecoder<Decoded_VkPipelineDynamicStateCreateInfo>* createInfo,
    int64_t pipelineId,
    const std::unordered_set<VkDynamicState>& stage_states
)
{
    auto [dynamicStateInfoValid, dynamicStateInfo] = GetMetaStructPointer(createInfo);
    if (dynamicStateInfoValid)
    {
        LogUnsupportedPNext(dynamicStateInfo->pNext);

        auto [dynamicStatesValid, dynamicStates, dynamicStatesCount] =
            GetPointerArray(&dynamicStateInfo->pDynamicStates);
        if (dynamicStatesValid)
        {
            for (size_t j = 0; j < dynamicStatesCount; ++j)
            {
                if (stage_states.contains(dynamicStates[j]))
                {
                    // Although VUID-VkPipelineDynamicStateCreateInfo-pDynamicStates-01442 requires unique states, some
                    // states appear in multiple pipeline state subsets, and thus would be duplicated for non-library
                    // pipelines. INSERT OR IGNORE with a UNIQUE constraint on pipelineDynamicStates avoids this.
                    statements.InsertPipelineDynamicState(pipelineId, dynamicStates[j]);

                    // Also cache the dynamic state in memory for fast lookup during pipeline binding
                    context.pipelineIdToDynamicStates[pipelineId].insert(dynamicStates[j]);
                }
            }
        }
    }
}

bool VulkanSqliteConsumerExt::PipelineEnablesDynamicState(
    const StructPointerDecoder<Decoded_VkPipelineDynamicStateCreateInfo>* createInfo, VkDynamicState state
)
{
    auto [dynamicStateInfoValid, dynamicStateInfo] = GetMetaStructPointer(createInfo);
    if (!dynamicStateInfoValid)
    {
        return false;
    }

    auto [dynamicStatesValid, dynamicStates, dynamicStatesCount] = GetPointerArray(&dynamicStateInfo->pDynamicStates);
    if (!dynamicStatesValid)
    {
        return false;
    }

    for (size_t j = 0; j < dynamicStatesCount; ++j)
    {
        if (dynamicStates[j] == state)
        {
            return true;
        }
    }
    return false;
}

void VulkanSqliteConsumerExt::CopyPipelineDynamicStates(int64_t pipelineId, int64_t libraryPipelineId)
{
    // We don't need to do any filtering here because a pipeline library will already be filtered down to dynamic states
    // valid for that library state subset by ProcessPipelineDynamicStateCreateInfo.
    // If a library is created that has multiple pipeline state subsets (e.g. both vertex input and pre-rasterization
    // shaders), this function will be called twice, and will attempt to copy all dynamic states both times; the second
    // time will be ignored due to the UNIQUE constraint on pipelineDynamicStates.
    statements.InsertPipelineDynamicStatesFromLibrary(pipelineId, libraryPipelineId);

    // Also copy the dynamic states to the in-memory cache
    auto libraryStatesIter = context.pipelineIdToDynamicStates.find(libraryPipelineId);
    if (libraryStatesIter != context.pipelineIdToDynamicStates.end())
    {
        context.pipelineIdToDynamicStates[pipelineId].insert(
            libraryStatesIter->second.begin(), libraryStatesIter->second.end()
        );
    }
}

VulkanSqliteConsumerExt::GraphicsPipelineVertexInputState
VulkanSqliteConsumerExt::ProcessGraphicsPipelineVertexInputState(
    VkResult returnValue, const Decoded_VkGraphicsPipelineCreateInfo& createInfo, int64_t pipelineId
)
{
    GraphicsPipelineVertexInputState result;

    auto [vertexInputStateInfoValid, vertexInputStateInfo] = GetMetaStructPointer(createInfo.pVertexInputState);
    if (!vertexInputStateInfoValid)
    {
        if (returnValue == VK_SUCCESS &&
            !PipelineEnablesDynamicState(createInfo.pDynamicState, VK_DYNAMIC_STATE_VERTEX_INPUT_EXT))
        {
            GFXRECON_SQLITE_LOG_WARNING_AT(
                this->block_index_, "Failed to create vertex input state, invalid pVertexInputState struct"
            );
        }
    }
    else
    {
        bool vertexBindingDivisorsValid = false;
        const Decoded_VkVertexInputBindingDivisorDescription* vertexBindingDivisors = nullptr;
        uint64_t vertexBindingDivisorsCount = 0;

        auto pnext = vertexInputStateInfo->pNext;
        while (pnext != nullptr)
        {
            auto header = reinterpret_cast<const VulkanMetaStructHeader*>(pnext->GetMetaStructPointer());
            if (*header->sType == gfxrecon::util::GetSType<VkPipelineVertexInputDivisorStateCreateInfo>())
            {
                const auto* divisorStateInfo =
                    reinterpret_cast<const Decoded_VkPipelineVertexInputDivisorStateCreateInfo*>(header);
                std::tie(vertexBindingDivisorsValid, vertexBindingDivisors, vertexBindingDivisorsCount) =
                    GetMetaStructArray(divisorStateInfo->pVertexBindingDivisors);
            }
            else
            {
                LogUnsupportedPNext(*header->sType);
            }

            pnext = header->pNext;
        }

        auto vertexInputStateId = statements.InsertVertexInputState(pipelineId);

        result.vertexInputStateId = vertexInputStateId;

        auto [bindingDescriptionsValid, bindingDescriptions, bindingDescriptionsCount] =
            GetMetaStructArray(vertexInputStateInfo->pVertexBindingDescriptions);
        if (bindingDescriptionsValid)
        {
            for (size_t j = 0; j < bindingDescriptionsCount; ++j)
            {
                auto& bindingDescription = bindingDescriptions[j];
                auto binding = bindingDescription.decoded_value->binding;
                auto stride = bindingDescription.decoded_value->stride;
                auto inputRate = bindingDescription.decoded_value->inputRate;

                // Defaults to 1 (no divisor override) when VkPipelineVertexInputDivisorStateCreateInfo is absent
                // from the pNext chain, or doesn't cover this binding index.
                uint32_t divisor = 1;
                if (vertexBindingDivisorsValid && j < vertexBindingDivisorsCount)
                {
                    divisor = vertexBindingDivisors[j].decoded_value->divisor;
                }

                statements.InsertVertexInputStateBindingDescription(
                    vertexInputStateId, binding, stride, inputRate, divisor
                );
            }
        }

        auto [attributeDescriptionsValid, attributeDescriptions, attributeDescriptionsCount] =
            GetMetaStructArray(vertexInputStateInfo->pVertexAttributeDescriptions);
        if (attributeDescriptionsValid)
        {
            for (size_t j = 0; j < attributeDescriptionsCount; ++j)
            {
                auto& attributeDescription = attributeDescriptions[j];
                auto location = attributeDescription.decoded_value->location;
                auto binding = attributeDescription.decoded_value->binding;
                auto format = attributeDescription.decoded_value->format;
                auto offset = attributeDescription.decoded_value->offset;
                statements.InsertVertexInputStateAttributeDescription(
                    vertexInputStateId, location, binding, format, offset
                );
            }
        }
    }

    auto [inputAssemblyStateInfoValid, inputAssemblyStateInfo] = GetMetaStructPointer(createInfo.pInputAssemblyState);
    if (inputAssemblyStateInfoValid)
    {
        LogUnsupportedPNext(inputAssemblyStateInfo->pNext);

        auto topology = inputAssemblyStateInfo->decoded_value->topology;
        auto primitiveRestartEnable = inputAssemblyStateInfo->decoded_value->primitiveRestartEnable;
        auto inputAssemblyStateId = statements.InsertInputAssemblyState(pipelineId, topology, primitiveRestartEnable);

        result.inputAssemblyStateId = inputAssemblyStateId;
    }

    ProcessPipelineDynamicStateCreateInfo(createInfo.pDynamicState, pipelineId, VERTEX_INPUT_DYNAMIC_STATES);

    return result;
}

VulkanSqliteConsumerExt::GraphicsPipelineVertexInputState VulkanSqliteConsumerExt::CopyGraphicsPipelineVertexInputState(
    int64_t pipelineId, int64_t libraryPipelineId
)
{
    GraphicsPipelineVertexInputState libraryState;
    GraphicsPipelineVertexInputState result;

    auto lookup = statements.LookupGraphicsPipelineVertexInputState(libraryPipelineId);

    if (!lookup.found)
    {
        GFXRECON_SQLITE_LOG_WARNING_AT(
            this->block_index_,
            "Failed to look up library vertex input state + input assembly state for pipeline %" PRId64
            "/library %" PRId64 "; treating as NULL",
            pipelineId,
            libraryPipelineId
        );
        return result;
    }

    // pVertexInputState/pInputAssemblyState are allowed to be null with extensions; don't log a warning
    libraryState.vertexInputStateId = lookup.vertexInputStateId;
    libraryState.inputAssemblyStateId = lookup.inputAssemblyStateId;

    // We need to do a deep copy, as the existing entries in these tables refer to the original pipeline library
    if (libraryState.inputAssemblyStateId.has_value())
    {
        auto inputAssemblyStateId =
            statements.InsertInputAssemblyStateFromLibrary(pipelineId, libraryState.inputAssemblyStateId.value());
        result.inputAssemblyStateId = inputAssemblyStateId;
    }
    if (libraryState.vertexInputStateId.has_value())
    {
        auto vertexInputStateId = statements.InsertVertexInputState(pipelineId);

        statements.InsertVertexInputStateBindingDescriptionFromLibrary(
            vertexInputStateId, libraryState.vertexInputStateId.value()
        );
        statements.InsertVertexInputStateAttributeDescriptionFromLibrary(
            vertexInputStateId, libraryState.vertexInputStateId.value()
        );

        result.vertexInputStateId = vertexInputStateId;
    }

    CopyPipelineDynamicStates(pipelineId, libraryPipelineId);

    return result;
}

VulkanSqliteConsumerExt::GraphicsPipelinePreRasterizationShaderState
VulkanSqliteConsumerExt::ProcessGraphicsPipelinePreRasterizationShaderState(
    std::optional<int64_t> deviceId,
    const Decoded_VkGraphicsPipelineCreateInfo& createInfo,
    int64_t pipelineId,
    int64_t pipelineHandle,
    const PipelineCreationFeedback& feedback
)
{
    GraphicsPipelinePreRasterizationShaderState result;

    auto [tessellationStateStateInfoValid, tessellationStateInfo] = GetMetaStructPointer(createInfo.pTessellationState);
    if (tessellationStateStateInfoValid)
    {
        LogUnsupportedPNext(tessellationStateInfo->pNext);

        auto patchControlPoints = tessellationStateInfo->decoded_value->patchControlPoints;
        auto tessellationStateId = statements.InsertTessellationState(pipelineId, patchControlPoints);

        result.tessellationStateId = tessellationStateId;
    }

    auto [viewportStateStateInfoValid, viewportStateInfo] = GetMetaStructPointer(createInfo.pViewportState);
    if (viewportStateStateInfoValid)
    {
        // These viewport depth-clip / depth-clamp settings are only present when their respective extension
        // structs are chained onto the viewport state's pNext. Defaults match the Vulkan spec when absent:
        // negativeOneToOne defaults to VK_FALSE and depthClampMode to VK_DEPTH_CLAMP_MODE_VIEWPORT_RANGE_EXT (0).
        // The depth clamp range is optional even when the clamp control struct is present, so its min/max stay
        // null unless pDepthClampRange is set.
        VkBool32 depthClipNegativeToOne = VK_FALSE;
        VkDepthClampModeEXT depthClampMode = VK_DEPTH_CLAMP_MODE_VIEWPORT_RANGE_EXT;
        std::optional<float> minDepthClamp = std::nullopt;
        std::optional<float> maxDepthClamp = std::nullopt;

        auto viewportPNext = viewportStateInfo->pNext;
        while (viewportPNext != nullptr)
        {
            auto header = reinterpret_cast<const VulkanMetaStructHeader*>(viewportPNext->GetMetaStructPointer());
            if (*header->sType == gfxrecon::util::GetSType<VkPipelineViewportDepthClipControlCreateInfoEXT>())
            {
                depthClipNegativeToOne =
                    reinterpret_cast<const Decoded_VkPipelineViewportDepthClipControlCreateInfoEXT*>(header)
                        ->decoded_value->negativeOneToOne;
            }
            else if (*header->sType == gfxrecon::util::GetSType<VkPipelineViewportDepthClampControlCreateInfoEXT>())
            {
                const auto* clampInfo =
                    reinterpret_cast<const Decoded_VkPipelineViewportDepthClampControlCreateInfoEXT*>(header);
                depthClampMode = clampInfo->decoded_value->depthClampMode;

                auto [clampRangeValid, clampRange] = GetMetaStructPointer(clampInfo->pDepthClampRange);
                if (clampRangeValid)
                {
                    minDepthClamp = clampRange->decoded_value->minDepthClamp;
                    maxDepthClamp = clampRange->decoded_value->maxDepthClamp;
                }
            }
            else
            {
                LogUnsupportedPNext(*header->sType);
            }

            viewportPNext = header->pNext;
        }

        auto viewportStateId = statements.InsertViewportState(
            pipelineId, depthClipNegativeToOne, depthClampMode, minDepthClamp, maxDepthClamp
        );

        result.viewportStateId = viewportStateId;

        auto [viewportsValid, viewports, viewportsCount] = GetMetaStructArray(viewportStateInfo->pViewports);
        if (viewportsValid)
        {
            for (size_t j = 0; j < viewportsCount; ++j)
            {
                auto& viewport = viewports[j];
                auto x = viewport.decoded_value->x;
                auto y = viewport.decoded_value->y;
                auto width = viewport.decoded_value->width;
                auto height = viewport.decoded_value->height;
                auto minDepth = viewport.decoded_value->minDepth;
                auto maxDepth = viewport.decoded_value->maxDepth;
                statements.InsertViewportStateViewport(viewportStateId, j, x, y, width, height, minDepth, maxDepth);
            }
        }

        auto [scissorsValid, scissors, scissorsCount] = GetMetaStructArray(viewportStateInfo->pScissors);
        if (scissorsValid)
        {
            for (size_t j = 0; j < scissorsCount; ++j)
            {
                auto& scissor = scissors[j];
                auto x = scissor.decoded_value->offset.x;
                auto y = scissor.decoded_value->offset.y;
                auto width = scissor.decoded_value->extent.width;
                auto height = scissor.decoded_value->extent.height;
                statements.InsertViewportStateScissor(viewportStateId, j, x, y, width, height);
            }
        }
    }

    auto [rasterizationStateInfoValid, rasterizationStateInfo] = GetMetaStructPointer(createInfo.pRasterizationState);
    if (rasterizationStateInfoValid)
    {
        auto depthClampEnable = rasterizationStateInfo->decoded_value->depthClampEnable;
        auto rasterizationDiscardEnable = rasterizationStateInfo->decoded_value->rasterizerDiscardEnable;
        auto polygonMode = rasterizationStateInfo->decoded_value->polygonMode;
        auto cullMode = rasterizationStateInfo->decoded_value->cullMode;
        auto frontFace = rasterizationStateInfo->decoded_value->frontFace;
        auto depthBiasEnable = rasterizationStateInfo->decoded_value->depthBiasEnable;
        auto depthBiasConstantFactor = rasterizationStateInfo->decoded_value->depthBiasConstantFactor;
        auto depthBiasClamp = rasterizationStateInfo->decoded_value->depthBiasClamp;
        auto depthBiasSlopeFactor = rasterizationStateInfo->decoded_value->depthBiasSlopeFactor;
        auto lineWidth = rasterizationStateInfo->decoded_value->lineWidth;

        // These line / provoking-vertex / stream settings are only present when their respective extension
        // structs are chained onto the rasterization state's pNext. Defaults match the Vulkan spec when absent:
        // lineRasterizationMode defaults to VK_LINE_RASTERIZATION_MODE_DEFAULT (0) and stippledLineEnable to
        // VK_FALSE, with the stipple factor / pattern left null; provokingVertexMode defaults to
        // VK_PROVOKING_VERTEX_MODE_FIRST_VERTEX_EXT (0) and rasterizationStream to 0.
        VkLineRasterizationMode lineRasterizationMode = VK_LINE_RASTERIZATION_MODE_DEFAULT;
        VkBool32 stippledLineEnable = VK_FALSE;
        std::optional<uint32_t> lineStippleFactor = std::nullopt;
        std::optional<uint32_t> lineStipplePattern = std::nullopt;
        VkProvokingVertexModeEXT provokingVertexMode = VK_PROVOKING_VERTEX_MODE_FIRST_VERTEX_EXT;
        uint32_t rasterizationStream = 0;

        auto rasterizationPNext = rasterizationStateInfo->pNext;
        while (rasterizationPNext != nullptr)
        {
            auto header = reinterpret_cast<const VulkanMetaStructHeader*>(rasterizationPNext->GetMetaStructPointer());
            if (*header->sType == gfxrecon::util::GetSType<VkPipelineRasterizationLineStateCreateInfo>())
            {
                const auto* lineInfo =
                    reinterpret_cast<const Decoded_VkPipelineRasterizationLineStateCreateInfo*>(header);
                lineRasterizationMode = lineInfo->decoded_value->lineRasterizationMode;
                stippledLineEnable = lineInfo->decoded_value->stippledLineEnable;
                lineStippleFactor = lineInfo->decoded_value->lineStippleFactor;
                lineStipplePattern = lineInfo->decoded_value->lineStipplePattern;
            }
            else if (*header->sType ==
                     gfxrecon::util::GetSType<VkPipelineRasterizationProvokingVertexStateCreateInfoEXT>())
            {
                provokingVertexMode =
                    reinterpret_cast<const Decoded_VkPipelineRasterizationProvokingVertexStateCreateInfoEXT*>(header)
                        ->decoded_value->provokingVertexMode;
            }
            else if (*header->sType == gfxrecon::util::GetSType<VkPipelineRasterizationStateStreamCreateInfoEXT>())
            {
                rasterizationStream =
                    reinterpret_cast<const Decoded_VkPipelineRasterizationStateStreamCreateInfoEXT*>(header)
                        ->decoded_value->rasterizationStream;
            }
            else
            {
                LogUnsupportedPNext(*header->sType);
            }

            rasterizationPNext = header->pNext;
        }

        auto rasterizationStateId = statements.InsertRasterizationState(
            pipelineId,
            depthClampEnable,
            rasterizationDiscardEnable,
            polygonMode,
            cullMode,
            frontFace,
            depthBiasEnable,
            depthBiasConstantFactor,
            depthBiasClamp,
            depthBiasSlopeFactor,
            lineWidth,
            lineRasterizationMode,
            stippledLineEnable,
            lineStippleFactor,
            lineStipplePattern,
            provokingVertexMode,
            rasterizationStream
        );

        result.rasterizationStateId = rasterizationStateId;
    }

    auto [stagesValid, stages, stageCount] = GetMetaStructArray(createInfo.pStages);
    if (stagesValid)
    {
        for (size_t stageIndex = 0; stageIndex < stageCount; ++stageIndex)
        {
            const auto& stage = stages[stageIndex];
            // Don't use the original stageIndex, as CopyGraphicsPipelineFragmentShaderState assumes that fragment
            // shaders are always after the pre-rasterization shaders, but the spec makes no guarantees on what
            // stage is at what stageIndex, other than uniqueness (VUID-VkGraphicsPipelineCreateInfo-stage-06897).
            if (stage.decoded_value->stage != VK_SHADER_STAGE_FRAGMENT_BIT)
            {
                auto [stageFeedbackFlags, stageCreateDuration] = GetStageCreationFeedback(feedback, stageIndex);
                ProcessPipelineShaderStageCreateInfo(
                    deviceId,
                    pipelineId,
                    pipelineHandle,
                    stages[stageIndex],
                    result.numShaderStages,
                    stageFeedbackFlags,
                    stageCreateDuration
                );
                result.numShaderStages++;
            }
        }
    }

    ProcessPipelineDynamicStateCreateInfo(
        createInfo.pDynamicState, pipelineId, PRE_RASTERIZATION_SHADERS_DYNAMIC_STATES
    );

    return result;
}

VulkanSqliteConsumerExt::GraphicsPipelinePreRasterizationShaderState
VulkanSqliteConsumerExt::CopyGraphicsPipelinePreRasterizationShaderState(int64_t pipelineId, int64_t libraryPipelineId)
{
    GraphicsPipelinePreRasterizationShaderState libraryState;
    GraphicsPipelinePreRasterizationShaderState result;

    // VUID-VkGraphicsPipelineCreateInfo-pStages-06896 requires all stages to either be pre-rasterization or fragment
    // VUID-VkGraphicsPipelineCreateInfo-pStages-06894 says that pre-rasterization only can't have fragment
    // Thus, check stage != VK_SHADER_STAGE_FRAGMENT_BIT instead of using the list at
    // https://registry.khronos.org/vulkan/specs/latest/man/html/VkGraphicsPipelineCreateInfo.html#pipelines-graphics-subsets-pre-rasterization
    auto lookup =
        statements.LookupGraphicsPipelinePreRasterizationShaderState(libraryPipelineId, VK_SHADER_STAGE_FRAGMENT_BIT);

    if (!lookup.found)
    {
        GFXRECON_SQLITE_LOG_WARNING_AT(
            this->block_index_,
            "Failed to look up library pre rasterization shader state for pipeline %" PRId64 "/library %" PRId64
            "; treating as NULL",
            pipelineId,
            libraryPipelineId
        );
        return result;
    }

    // pViewportState/pRasterizationState/pTessellationState are allowed to be null with extensions; don't log a
    // warning
    libraryState.viewportStateId = lookup.viewportStateId;
    libraryState.rasterizationStateId = lookup.rasterizationStateId;
    libraryState.tessellationStateId = lookup.tessellationStateId;
    libraryState.numShaderStages = lookup.numShaderStages;

    // We need to do a deep copy, as the existing entries in these tables refer to the original pipeline library
    if (libraryState.viewportStateId.has_value())
    {
        auto viewportStateId =
            statements.InsertViewportStateFromLibrary(pipelineId, libraryState.viewportStateId.value());

        statements.InsertViewportStateViewportFromLibrary(viewportStateId, libraryState.viewportStateId.value());
        statements.InsertViewportStateScissorFromLibrary(viewportStateId, libraryState.viewportStateId.value());

        result.viewportStateId = viewportStateId;
    }
    if (libraryState.rasterizationStateId.has_value())
    {
        auto rasterizationStateId =
            statements.InsertRasterizationStateFromLibrary(pipelineId, libraryState.rasterizationStateId.value());
        result.rasterizationStateId = rasterizationStateId;
    }
    if (libraryState.tessellationStateId.has_value())
    {
        auto tessellationStateId =
            statements.InsertTessellationStateFromLibrary(pipelineId, libraryState.tessellationStateId.value());
        result.tessellationStateId = tessellationStateId;
    }
    if (libraryState.numShaderStages != 0)
    {
        // This logic assumes that the fragment shader has the stageIndex value, and thus the pre-rasterization stages
        // all appear in order before it. The vulkan spec doesn't guarantee seem to make any requirements on the order
        // of entries in pStages (other than uniqueness (VUID-VkGraphicsPipelineCreateInfo-stage-06897)), but we
        // guarantee this by inserting the pre-rasterization shaders in
        // ProcessGraphicsPipelinePreRasterizationShaderState before we insert the fragment shader in
        // ProcessGraphicsPipelineFragmentShaderState.
        statements.InsertPipelineStagesExcludingStageFromLibrary(
            pipelineId, libraryPipelineId, VK_SHADER_STAGE_FRAGMENT_BIT
        );

        result.numShaderStages = libraryState.numShaderStages;
    }

    CopyPipelineDynamicStates(pipelineId, libraryPipelineId);

    return result;
}

VulkanSqliteConsumerExt::GraphicsPipelineFragmentShaderState
VulkanSqliteConsumerExt::ProcessGraphicsPipelineFragmentShaderState(
    std::optional<int64_t> deviceId,
    const Decoded_VkGraphicsPipelineCreateInfo& createInfo,
    int64_t pipelineId,
    int64_t pipelineHandle,
    size_t numPreRasterizationShaders,
    const PipelineCreationFeedback& feedback
)
{
    GraphicsPipelineFragmentShaderState result;

    auto [depthStencilStateInfoValid, depthStencilStateInfo] = GetMetaStructPointer(createInfo.pDepthStencilState);
    if (depthStencilStateInfoValid)
    {
        LogUnsupportedPNext(depthStencilStateInfo->pNext);

        auto flags = depthStencilStateInfo->decoded_value->flags;
        auto depthTestEnable = depthStencilStateInfo->decoded_value->depthTestEnable;
        auto depthWriteEnable = depthStencilStateInfo->decoded_value->depthWriteEnable;
        auto depthCompareOp = depthStencilStateInfo->decoded_value->depthCompareOp;
        auto depthBoundsTestEnable = depthStencilStateInfo->decoded_value->depthBoundsTestEnable;
        auto stencilTestEnable = depthStencilStateInfo->decoded_value->stencilTestEnable;
        auto frontFailOp = depthStencilStateInfo->decoded_value->front.failOp;
        auto frontPassOp = depthStencilStateInfo->decoded_value->front.passOp;
        auto frontDepthFailOp = depthStencilStateInfo->decoded_value->front.depthFailOp;
        auto frontCompareOp = depthStencilStateInfo->decoded_value->front.compareOp;
        auto frontCompareMask = depthStencilStateInfo->decoded_value->front.compareMask;
        auto frontWriteMask = depthStencilStateInfo->decoded_value->front.writeMask;
        auto frontReference = depthStencilStateInfo->decoded_value->front.reference;
        auto backFailOp = depthStencilStateInfo->decoded_value->back.failOp;
        auto backPassOp = depthStencilStateInfo->decoded_value->back.passOp;
        auto backDepthFailOp = depthStencilStateInfo->decoded_value->back.depthFailOp;
        auto backCompareOp = depthStencilStateInfo->decoded_value->back.compareOp;
        auto backCompareMask = depthStencilStateInfo->decoded_value->back.compareMask;
        auto backWriteMask = depthStencilStateInfo->decoded_value->back.writeMask;
        auto backReference = depthStencilStateInfo->decoded_value->back.reference;
        auto minDepthBounds = depthStencilStateInfo->decoded_value->minDepthBounds;
        auto maxDepthBounds = depthStencilStateInfo->decoded_value->maxDepthBounds;

        auto depthStencilStateId = statements.InsertDepthStencilState(
            pipelineId,
            flags,
            depthTestEnable,
            depthWriteEnable,
            depthCompareOp,
            depthBoundsTestEnable,
            stencilTestEnable,
            frontFailOp,
            frontPassOp,
            frontDepthFailOp,
            frontCompareOp,
            frontCompareMask,
            frontWriteMask,
            frontReference,
            backFailOp,
            backPassOp,
            backDepthFailOp,
            backCompareOp,
            backCompareMask,
            backWriteMask,
            backReference,
            minDepthBounds,
            maxDepthBounds
        );

        result.depthStencilStateId = depthStencilStateId;
    }

    auto [stagesValid, stages, stageCount] = GetMetaStructArray(createInfo.pStages);
    if (stagesValid)
    {
        for (size_t stageIndex = 0; stageIndex < stageCount; ++stageIndex)
        {
            const auto& stage = stages[stageIndex];
            // Don't use the original stageIndex, as CopyGraphicsPipelineFragmentShaderState assumes that fragment
            // shaders are always after the pre-rasterization shaders, but the spec makes no guarantees on what
            // stage is at what stageIndex, other than uniqueness (VUID-VkGraphicsPipelineCreateInfo-stage-06897).
            if (stage.decoded_value->stage == VK_SHADER_STAGE_FRAGMENT_BIT)
            {
                auto [stageFeedbackFlags, stageCreateDuration] = GetStageCreationFeedback(feedback, stageIndex);
                ProcessPipelineShaderStageCreateInfo(
                    deviceId,
                    pipelineId,
                    pipelineHandle,
                    stages[stageIndex],
                    numPreRasterizationShaders + result.numShaderStages,
                    stageFeedbackFlags,
                    stageCreateDuration
                );
                result.numShaderStages++;
            }
        }
    }

    ProcessPipelineDynamicStateCreateInfo(createInfo.pDynamicState, pipelineId, FRAGMENT_SHADER_DYNAMIC_STATES);

    return result;
}

VulkanSqliteConsumerExt::GraphicsPipelineFragmentShaderState
VulkanSqliteConsumerExt::CopyGraphicsPipelineFragmentShaderState(
    int64_t pipelineId, int64_t libraryPipelineId, size_t numPreRasterizationShaders
)
{
    GraphicsPipelineFragmentShaderState libraryState;
    GraphicsPipelineFragmentShaderState result;

    // VUID-VkGraphicsPipelineCreateInfo-pStages-06896 requires all stages to either be pre-rasterization or fragment
    // (at least, I think that applies in this case)
    // VUID-VkGraphicsPipelineCreateInfo-pStages-06895 says that fragment only only can't have pre-rasterization
    // So, for the fragment shader state, the only valid stage is fragment shader, which matches the text at
    // https://registry.khronos.org/vulkan/specs/latest/man/html/VkGraphicsPipelineCreateInfo.html#pipelines-graphics-subsets-fragment-shader
    auto lookup = statements.LookupGraphicsPipelineFragmentShaderState(libraryPipelineId, VK_SHADER_STAGE_FRAGMENT_BIT);

    if (!lookup.found)
    {
        GFXRECON_SQLITE_LOG_WARNING_AT(
            this->block_index_,
            "Failed to look up library fragment shader state for pipeline %" PRId64 "/library %" PRId64
            "; treating as NULL",
            pipelineId,
            libraryPipelineId
        );
        return result;
    }

    // pDepthStencilState is allowed to be null with extensions; don't log a warning
    libraryState.depthStencilStateId = lookup.depthStencilStateId;

    if (lookup.numShaderStages <= 1)
    {
        libraryState.numShaderStages = lookup.numShaderStages;
    }
    else
    {
        // This is illegal per VUID-VkGraphicsPipelineCreateInfo-stage-06897
        GFXRECON_SQLITE_LOG_WARNING_AT(
            this->block_index_,
            "Library %" PRId64 " for pipeline %" PRId64 " has more than 1 fragment shader stage (%" PRId64
            "); this breaks stageIndex logic so treating as 0 fragment shader stages",
            libraryPipelineId,
            pipelineId,
            lookup.numShaderStages
        );
    }

    // We need to do a deep copy, as the existing entries in these tables refer to the original pipeline library
    if (libraryState.depthStencilStateId.has_value())
    {
        auto depthStencilStateId =
            statements.InsertDepthStencilStateFromLibrary(pipelineId, libraryState.depthStencilStateId.value());
        result.depthStencilStateId = depthStencilStateId;
    }
    if (libraryState.numShaderStages != 0)
    {
        // We can use numPreRasterizationShaders as stageIndex because
        // ProcessGraphicsPipelinePreRasterizationShaderState and CopyGraphicsPipelinePreRasterizationShaderState
        // guarantee that there are no gaps in the stage index before then.
        // VUID-VkGraphicsPipelineCreateInfo-stage-06897 and above checks require that there be at most 1 fragment
        // shader, so numPreRasterizationShaders will be used for exactly one shader here.
        statements.InsertPipelineStageFromLibrary(
            pipelineId, numPreRasterizationShaders, libraryPipelineId, VK_SHADER_STAGE_FRAGMENT_BIT
        );

        result.numShaderStages = libraryState.numShaderStages;
    }

    CopyPipelineDynamicStates(pipelineId, libraryPipelineId);

    return result;
}

VulkanSqliteConsumerExt::GraphicsPipelineFragmentOutputState
VulkanSqliteConsumerExt::ProcessGraphicsPipelineFragmentOutputState(
    const Decoded_VkGraphicsPipelineCreateInfo& createInfo, int64_t pipelineId
)
{
    GraphicsPipelineFragmentOutputState result;

    auto [colorBlendStateInfoValid, colorBlendStateInfo] = GetMetaStructPointer(createInfo.pColorBlendState);
    if (colorBlendStateInfoValid)
    {
        LogUnsupportedPNext(colorBlendStateInfo->pNext);

        auto flags = colorBlendStateInfo->decoded_value->flags;
        auto logicOpEnable = colorBlendStateInfo->decoded_value->logicOpEnable;
        // Allowed to be garbage if logicOpEnable is false:
        // https://registry.khronos.org/vulkan/specs/latest/man/html/VkPipelineColorBlendStateCreateInfo.html#VUID-VkPipelineColorBlendStateCreateInfo-logicOpEnable-00606
        auto logicOp =
            logicOpEnable ? std::make_optional<int64_t>(colorBlendStateInfo->decoded_value->logicOp) : std::nullopt;
        auto colorBlendStateId = statements.InsertColorBlendState(
            pipelineId, flags, logicOpEnable, logicOp, colorBlendStateInfo->decoded_value->blendConstants
        );

        result.colorBlendStateId = colorBlendStateId;

        const auto* colorWriteCreateInfo =
            GetPNextMetaStruct<Decoded_VkPipelineColorWriteCreateInfoEXT>(colorBlendStateInfo->pNext);

        bool colorWriteEnablesValid = false;
        VkBool32* colorWriteEnables = nullptr;
        uint64_t colorWriteEnablesCount = 0;
        if (colorWriteCreateInfo != nullptr)
        {
            std::tie(colorWriteEnablesValid, colorWriteEnables, colorWriteEnablesCount) =
                GetPointerArray(&colorWriteCreateInfo->pColorWriteEnables);
        }

        auto [attachmentsValid, attachments, attachmentsCount] = GetMetaStructArray(colorBlendStateInfo->pAttachments);
        if (attachmentsValid)
        {
            for (size_t j = 0; j < attachmentsCount; ++j)
            {
                auto& attachment = attachments[j];
                auto blendEnable = attachment.decoded_value->blendEnable;
                auto srcColorBlendFactor = attachment.decoded_value->srcColorBlendFactor;
                auto dstColorBlendFactor = attachment.decoded_value->dstColorBlendFactor;
                auto colorBlendOp = attachment.decoded_value->colorBlendOp;
                auto srcAlphaBlendFactor = attachment.decoded_value->srcAlphaBlendFactor;
                auto dstAlphaBlendFactor = attachment.decoded_value->dstAlphaBlendFactor;
                auto alphaBlendOp = attachment.decoded_value->alphaBlendOp;
                auto colorWriteMask = attachment.decoded_value->colorWriteMask;
                VkBool32 colorWriteEnable = VK_TRUE;
                if (colorWriteEnablesValid && j < colorWriteEnablesCount)
                {
                    colorWriteEnable = colorWriteEnables[j];
                }
                statements.InsertColorBlendStateAttachmentState(
                    colorBlendStateId,
                    j,
                    blendEnable,
                    srcColorBlendFactor,
                    dstColorBlendFactor,
                    colorBlendOp,
                    srcAlphaBlendFactor,
                    dstAlphaBlendFactor,
                    alphaBlendOp,
                    colorWriteMask,
                    colorWriteEnable
                );
            }
        }
    }

    ProcessPipelineDynamicStateCreateInfo(createInfo.pDynamicState, pipelineId, FRAGMENT_OUTPUT_DYNAMIC_STATES);

    return result;
}

VulkanSqliteConsumerExt::GraphicsPipelineFragmentOutputState
VulkanSqliteConsumerExt::CopyGraphicsPipelineFragmentOutputState(int64_t pipelineId, int64_t libraryPipelineId)
{
    GraphicsPipelineFragmentOutputState libraryState;
    GraphicsPipelineFragmentOutputState result;

    auto lookup = statements.LookupGraphicsPipelineFragmentOutputState(libraryPipelineId);

    if (!lookup.found)
    {
        GFXRECON_SQLITE_LOG_WARNING_AT(
            this->block_index_,
            "Failed to look up library fragment output state for pipeline %" PRId64 "/library %" PRId64
            "; treating as NULL",
            pipelineId,
            libraryPipelineId
        );
        return result;
    }

    // pColorBlendState is allowed to be null with extensions; don't log a warning
    libraryState.colorBlendStateId = lookup.colorBlendStateId;

    // We need to do a deep copy, as the existing entries in these tables refer to the original pipeline library
    if (libraryState.colorBlendStateId.has_value())
    {
        auto colorBlendStateId =
            statements.InsertColorBlendStateFromLibrary(pipelineId, libraryState.colorBlendStateId.value());
        statements.InsertColorBlendStateAttachmentStateFromLibrary(
            colorBlendStateId, libraryState.colorBlendStateId.value()
        );

        result.colorBlendStateId = colorBlendStateId;
    }

    CopyPipelineDynamicStates(pipelineId, libraryPipelineId);

    return result;
}

std::optional<int64_t> VulkanSqliteConsumerExt::ProcessGraphicsPipelineMultisampleState(
    const Decoded_VkGraphicsPipelineCreateInfo& createInfo, int64_t pipelineId
)
{
    auto [multisampleStateInfoValid, multisampleStateInfo] = GetMetaStructPointer(createInfo.pMultisampleState);
    if (multisampleStateInfoValid)
    {
        LogUnsupportedPNext(multisampleStateInfo->pNext);

        auto rasterizationSamples = multisampleStateInfo->decoded_value->rasterizationSamples;
        auto sampleShadingEnable = multisampleStateInfo->decoded_value->sampleShadingEnable;
        auto minSampleShading = multisampleStateInfo->decoded_value->minSampleShading;
        auto alphaToCoverageEnable = multisampleStateInfo->decoded_value->alphaToCoverageEnable;
        auto alphaToOneEnable = multisampleStateInfo->decoded_value->alphaToOneEnable;

        auto multisampleStateId = statements.InsertMultisampleState(
            pipelineId,
            rasterizationSamples,
            sampleShadingEnable,
            minSampleShading,
            alphaToCoverageEnable,
            alphaToOneEnable
        );

        auto [sampleMasksValid, sampleMasks, sampleMasksCount] = GetPointerArray(&multisampleStateInfo->pSampleMask);
        if (sampleMasksValid)
        {
            for (size_t j = 0; j < sampleMasksCount; ++j)
            {
                statements.InsertMultisampleStateSampleMask(multisampleStateId, j, sampleMasks[j]);
            }
        }

        return multisampleStateId;
    }
    else
    {
        return std::nullopt;
    }
}

std::optional<int64_t> VulkanSqliteConsumerExt::CopyGraphicsPipelineMultisampleState(
    int64_t pipelineId, int64_t libraryPipelineId
)
{
    auto lookup = statements.LookupGraphicsPipelineMultisampleState(libraryPipelineId);

    if (!lookup.found)
    {
        GFXRECON_SQLITE_LOG_WARNING_AT(
            this->block_index_,
            "Failed to look up library fragment output state for pipeline %" PRId64 "/library %" PRId64
            "; treating as NULL",
            pipelineId,
            libraryPipelineId
        );
        return std::nullopt;
    }

    // pMultisampleState is allowed to be null with extensions; don't log a warning
    // Multisample state must be identically defined for all libraries, so we don't need to check other libraries if
    // it is null in one.
    std::optional<int64_t> original_multisample_state = lookup.multisampleStateId;

    if (original_multisample_state.has_value())
    {
        auto multisampleStateId =
            statements.InsertMultisampleStateFromLibrary(pipelineId, original_multisample_state.value());
        statements.InsertMultisampleStateSampleMasksFromLibrary(multisampleStateId, original_multisample_state.value());

        return multisampleStateId;
    }
    else
    {
        return std::nullopt;
    }
}

VulkanSqliteConsumerExt::PipelineCreationFeedback VulkanSqliteConsumerExt::ReadPipelineCreationFeedback(
    const Decoded_VkPipelineCreationFeedbackCreateInfo* feedbackCreateInfo
)
{
    PipelineCreationFeedback feedback;
    if (feedbackCreateInfo == nullptr)
    {
        return feedback;
    }

    // Per the spec, a VkPipelineCreationFeedback only carries meaningful flags/duration when its
    // VK_PIPELINE_CREATION_FEEDBACK_VALID_BIT is set; otherwise the values (commonly 0) are undefined and we
    // leave the columns NULL rather than storing a misleading 0.
    auto [pipelineFeedbackValid, pipelineFeedback] =
        GetMetaStructPointer(feedbackCreateInfo->pPipelineCreationFeedback);
    if (pipelineFeedbackValid && pipelineFeedback->decoded_value != nullptr &&
        (pipelineFeedback->decoded_value->flags & VK_PIPELINE_CREATION_FEEDBACK_VALID_BIT) != 0)
    {
        feedback.pipelineFlags = static_cast<int64_t>(pipelineFeedback->decoded_value->flags);
        feedback.pipelineDuration = static_cast<int64_t>(pipelineFeedback->decoded_value->duration);
    }

    auto [stageFeedbacksValid, stageFeedbacks, stageFeedbackCount] =
        GetMetaStructArray(feedbackCreateInfo->pPipelineStageCreationFeedbacks);
    if (stageFeedbacksValid)
    {
        feedback.stageFeedbacks = stageFeedbacks;
        feedback.stageFeedbackCount = stageFeedbackCount;
    }

    return feedback;
}

std::pair<std::optional<int64_t>, std::optional<int64_t>> VulkanSqliteConsumerExt::GetStageCreationFeedback(
    const PipelineCreationFeedback& feedback, size_t stageIndex
)
{
    if (feedback.stageFeedbacks == nullptr || stageIndex >= feedback.stageFeedbackCount)
    {
        return { std::nullopt, std::nullopt };
    }
    const auto* stageFeedback = feedback.stageFeedbacks[stageIndex].decoded_value;
    // Only treat the stage feedback as present when VK_PIPELINE_CREATION_FEEDBACK_VALID_BIT is set; otherwise
    // the flags/duration are undefined (often 0) and the columns should remain NULL.
    if (stageFeedback == nullptr || (stageFeedback->flags & VK_PIPELINE_CREATION_FEEDBACK_VALID_BIT) == 0)
    {
        return { std::nullopt, std::nullopt };
    }
    return { static_cast<int64_t>(stageFeedback->flags), static_cast<int64_t>(stageFeedback->duration) };
}

void VulkanSqliteConsumerExt::ProcessPipelineShaderStageCreateInfo(
    std::optional<int64_t> deviceId,
    int64_t pipelineId,
    int64_t pipelineHandle,
    const Decoded_VkPipelineShaderStageCreateInfo& stage,
    size_t stageIndex,
    std::optional<int64_t> feedbackFlags,
    std::optional<int64_t> createDuration
)
{
    auto pnext = stage.pNext;

    std::optional<int64_t> shaderModule;
    while (pnext != nullptr)
    {
        auto header = reinterpret_cast<const VulkanMetaStructHeader*>(pnext->GetMetaStructPointer());
        if (*header->sType == gfxrecon::util::GetSType<VkShaderModuleCreateInfo>())
        {
            // This comes from VK_EXT_graphics_pipeline_library, and creates an anonymous shader module.
            // https://github.com/KhronosGroup/Vulkan-Docs/blob/main/proposals/VK_EXT_graphics_pipeline_library.adoc#deprecating-shader-modules
            if (stage.module != format::kNullHandleId)
            {
                GFXRECON_SQLITE_LOG_WARNING_AT(
                    this->block_index_,
                    "Shader stage has non-null module but also chains VkShaderModuleCreateInfo; using chained shader"
                );
            }

            const auto* moduleCreateInfo = reinterpret_cast<const Decoded_VkShaderModuleCreateInfo*>(header);

            auto codeSize = moduleCreateInfo->decoded_value->codeSize;

            // No VkShaderModule handle exists for this. Instead, use the pipeline ID and the stage, which matches the
            // format shader extraction and replacement uses since https://github.com/LunarG/gfxreconstruct/pull/1758.
            // (There is nothing to store in shaderModuleHandleToId, since nothing can look it up without a handle.)
            std::string shaderModuleHandle =
                std::to_string(pipelineHandle) + "_" + std::to_string(stage.decoded_value->stage);
            // Note that this->block_index_ is the vkCreateGraphicsPipelines (or similar) call
            shaderModule = statements.InsertShaderModuleWithStringHandle(
                shaderModuleHandle, deviceId, codeSize, this->block_index_
            );
        }
        else
        {
            LogUnsupportedPNext(*header->sType);
        }

        pnext = header->pNext;
    }

    if (!shaderModule.has_value())
    {
        if (stage.module != format::kNullHandleId)
        {
            auto shaderModuleIter = context.shaderModuleHandleToId.find(ToInt64(stage.module));
            if (shaderModuleIter == context.shaderModuleHandleToId.end())
            {
                GFXRECON_SQLITE_LOG_WARNING_AT(
                    this->block_index_,
                    "Failed to find shader module with handle %" PRIu64 ", setting foreign key to NULL",
                    stage.module
                );
            }
            else
            {
                shaderModule = shaderModuleIter->second;
            }
        }
        else
        {
            // TODO: There are other cases where this can happen beyond chaining VkShaderModuleCreateInfo:
            // https://registry.khronos.org/vulkan/specs/latest/man/html/VkPipelineShaderStageCreateInfo.html#VUID-VkPipelineShaderStageCreateInfo-stage-06845
            GFXRECON_SQLITE_LOG_WARNING_AT(
                this->block_index_,
                "Pipeline stage is missing shader module and lacks chained VkShaderModuleCreateInfo",
                stage.module
            );
        }
    }

    auto flags = stage.decoded_value->flags;
    auto stageFlag = stage.decoded_value->stage;
    // not a default constructed string_view, its null data() would bind as NULL, and entryPointName is NOT NULL
    std::string_view entryPointName = "";
    if (stage.pName.GetPointer() != nullptr)
    {
        entryPointName = stage.pName.GetPointer();
    }
    else
    {
        GFXRECON_SQLITE_LOG_WARNING_AT(
            this->block_index_, "Pipeline stage %zu has no pName, setting entryPointName to ''", stageIndex
        );
    }
    statements.InsertPipelineStage(
        pipelineId, stageIndex, flags, stageFlag, shaderModule, entryPointName, feedbackFlags, createDuration
    );
}

void VulkanSqliteConsumerExt::Process_vkCreateGraphicsPipelines(
    const ApiCallInfo& callInfo, args::CreateGraphicsPipelines& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCreateGraphicsPipelines(callInfo, args);

    auto [pipelinesValid, pipelines, pipelineCount] = GetHandleArray(&args.pPipelines);
    if (!pipelinesValid)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to create graphics pipeline, invalid args.pPipelines array");
        }
        return;
    }

    auto [createInfosValid, createInfos, createInfosCount] = GetMetaStructArray(&args.pCreateInfos);
    if (!createInfosValid)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to create graphics pipeline, invalid args.pCreateInfos struct array");
        }
        return;
    }

    for (size_t i = 0; i < pipelineCount; ++i)
    {
        auto& createInfo = createInfos[i];

        auto pnext = createInfo.pNext;
        std::optional<VkGraphicsPipelineLibraryFlagsEXT> graphicsLibraryFlagsOptional = std::nullopt;
        const Decoded_VkPipelineRenderingCreateInfo* pipelineRenderingCreateInfo = nullptr;
        const Decoded_VkPipelineCreationFeedbackCreateInfo* feedbackCreateInfo = nullptr;
        format::HandleId* libraryHandles = nullptr;
        uint64_t libraryCount = 0;
        while (pnext != nullptr)
        {
            auto header = reinterpret_cast<const VulkanMetaStructHeader*>(pnext->GetMetaStructPointer());
            if (*header->sType == gfxrecon::util::GetSType<VkPipelineLibraryCreateInfoKHR>())
            {
                const auto* pLibraryCreateInfo =
                    reinterpret_cast<const Decoded_VkPipelineLibraryCreateInfoKHR*>(header);
                bool librariesValid;
                std::tie(librariesValid, libraryHandles, libraryCount) =
                    GetHandleArray(&pLibraryCreateInfo->pLibraries);
                if (!librariesValid)
                {
                    if (args.result == VK_SUCCESS)
                    {
                        LOG_CMD_WARNING("Failed to create graphics pipeline, invalid pLibraries struct array");
                    }
                    return;
                }
            }
            else if (*header->sType == gfxrecon::util::GetSType<VkGraphicsPipelineLibraryCreateInfoEXT>())
            {
                graphicsLibraryFlagsOptional =
                    reinterpret_cast<const Decoded_VkGraphicsPipelineLibraryCreateInfoEXT*>(header)
                        ->decoded_value->flags;
            }
            else if (*header->sType == gfxrecon::util::GetSType<VkPipelineRenderingCreateInfo>())
            {
                pipelineRenderingCreateInfo = reinterpret_cast<const Decoded_VkPipelineRenderingCreateInfo*>(header);
            }
            else if (*header->sType == gfxrecon::util::GetSType<VkPipelineCreationFeedbackCreateInfo>())
            {
                feedbackCreateInfo = reinterpret_cast<const Decoded_VkPipelineCreationFeedbackCreateInfo*>(header);
            }
            else
            {
                LogUnsupportedPNext(*header->sType);
            }

            pnext = header->pNext;
        }

        auto feedback = ReadPipelineCreationFeedback(feedbackCreateInfo);

        auto pipelineFlags = createInfo.decoded_value->flags;

        VkGraphicsPipelineLibraryFlagsEXT graphicsLibraryFlags;
        if (graphicsLibraryFlagsOptional.has_value())
        {
            graphicsLibraryFlags = graphicsLibraryFlagsOptional.value();
        }
        else
        {
            // https://registry.khronos.org/vulkan/specs/latest/man/html/VkGraphicsPipelineLibraryCreateInfoEXT.html#_description
            if ((pipelineFlags & VK_PIPELINE_CREATE_LIBRARY_BIT_KHR) || libraryCount > 0)
            {
                graphicsLibraryFlags = 0;
            }
            else
            {
                graphicsLibraryFlags = VK_GRAPHICS_PIPELINE_LIBRARY_VERTEX_INPUT_INTERFACE_BIT_EXT |
                    VK_GRAPHICS_PIPELINE_LIBRARY_PRE_RASTERIZATION_SHADERS_BIT_EXT |
                    VK_GRAPHICS_PIPELINE_LIBRARY_FRAGMENT_SHADER_BIT_EXT |
                    VK_GRAPHICS_PIPELINE_LIBRARY_FRAGMENT_OUTPUT_INTERFACE_BIT_EXT;
            }
        }

        std::unordered_map<VkGraphicsPipelineLibraryFlagBitsEXT, LibraryInfo> libraries =
            GetPipelineLibraryInfo(pipelines[i], libraryCount, libraryHandles);

        std::optional<int64_t> basePipelineId = GetBasePipelineId(args.result, createInfo, pipelines, i);

        // When using libraries, there are rules for when the layouts can differ; see info near
        // https://registry.khronos.org/vulkan/specs/latest/man/html/VkGraphicsPipelineCreateInfo.html#pipelines-graphics-subsets-complete
        // https://registry.khronos.org/vulkan/specs/latest/man/html/VkGraphicsPipelineCreateInfo.html#VUID-VkGraphicsPipelineCreateInfo-flags-06612
        // However, the layout must always be explicitly provided on the linked pipeline and the pre-rasterization and
        // fragment shader libraries; we don't need to implement those rules and can assume the layout is compatible.
        // https://registry.khronos.org/vulkan/specs/latest/man/html/VkGraphicsPipelineCreateInfo.html#VUID-VkGraphicsPipelineCreateInfo-layout-07827
        // https://registry.khronos.org/vulkan/specs/latest/man/html/VkGraphicsPipelineCreateInfo.html#VUID-VkGraphicsPipelineCreateInfo-None-07826
        std::optional<int64_t> pipelineLayout;
        auto pipelineLayoutIter = context.pipelineLayoutHandleToId.find(ToInt64(createInfo.layout));
        if (pipelineLayoutIter == context.pipelineLayoutHandleToId.end())
        {
            if ((graphicsLibraryFlags & VK_GRAPHICS_PIPELINE_LIBRARY_PRE_RASTERIZATION_SHADERS_BIT_EXT) ||
                (graphicsLibraryFlags & VK_GRAPHICS_PIPELINE_LIBRARY_FRAGMENT_SHADER_BIT_EXT) ||
                libraries.contains(VK_GRAPHICS_PIPELINE_LIBRARY_PRE_RASTERIZATION_SHADERS_BIT_EXT) ||
                libraries.contains(VK_GRAPHICS_PIPELINE_LIBRARY_FRAGMENT_SHADER_BIT_EXT))
            {
                LOG_CMD_WARNING(
                    "Failed to find pipeline layout with handle %" PRIu64 ", setting foreign key to NULL",
                    createInfo.layout
                );
            }
        }
        else
        {
            pipelineLayout = pipelineLayoutIter->second;
        }

        auto deviceId = context.GetDeviceId(args.device);

        std::optional<int64_t> renderPass;
        // NOTE dynamic rendering will not have a renderPass assigned
        if (!deviceId.has_value() || !context.IsDeviceFeatureEnabled(deviceId.value(), "dynamicRendering"))
        {
            if ((graphicsLibraryFlags & VK_GRAPHICS_PIPELINE_LIBRARY_PRE_RASTERIZATION_SHADERS_BIT_EXT) ||
                (graphicsLibraryFlags & VK_GRAPHICS_PIPELINE_LIBRARY_FRAGMENT_SHADER_BIT_EXT) ||
                (graphicsLibraryFlags & VK_GRAPHICS_PIPELINE_LIBRARY_FRAGMENT_OUTPUT_INTERFACE_BIT_EXT))
            {

                auto renderPassIter = context.renderPassHandleToId.find(ToInt64(createInfo.renderPass));
                if (renderPassIter == context.renderPassHandleToId.end())
                {
                    LOG_CMD_WARNING(
                        "Failed to find render pass with handle %" PRIu64 ", setting foreign key to NULL",
                        createInfo.renderPass
                    );
                }
                else
                {
                    renderPass = renderPassIter->second;
                }
            }
            else
            {
                // There is no combination logic for these; the render pass simply needs to be compatible.
                // Pre-rasterization shader state is always required, so use that one.
                // https://registry.khronos.org/vulkan/specs/latest/man/html/VkGraphicsPipelineCreateInfo.html#VUID-VkGraphicsPipelineCreateInfo-pLibraries-06628
                if (auto library = libraries.find(VK_GRAPHICS_PIPELINE_LIBRARY_PRE_RASTERIZATION_SHADERS_BIT_EXT);
                    library != libraries.end())
                {
                    renderPass = library->second.renderPass;
                }
            }
        }

        std::optional<uint32_t> viewMask = std::nullopt;
        std::optional<VkFormat> depthAttachmentFormat = std::nullopt;
        std::optional<VkFormat> stencilAttachmentFormat = std::nullopt;
        if (pipelineRenderingCreateInfo)
        {
            auto renderingCreateInfo = pipelineRenderingCreateInfo->decoded_value;
            viewMask = renderingCreateInfo->viewMask;
            depthAttachmentFormat = renderingCreateInfo->depthAttachmentFormat;
            stencilAttachmentFormat = renderingCreateInfo->stencilAttachmentFormat;
        }

        auto pipeline = pipelines[i];
        auto pipelineHandle = ToInt64(pipeline);
        auto pipelineId = statements.InsertPipelineGraphics(
            pipelineHandle,
            deviceId,
            pipelineFlags,
            basePipelineId,
            pipelineLayout,
            renderPass,
            viewMask.has_value() ? std::make_optional<int64_t>(viewMask.value()) : std::nullopt,
            depthAttachmentFormat.has_value() ? std::make_optional<int64_t>(depthAttachmentFormat.value())
                                              : std::nullopt,
            stencilAttachmentFormat.has_value() ? std::make_optional<int64_t>(stencilAttachmentFormat.value())
                                                : std::nullopt,
            feedback.pipelineFlags,
            feedback.pipelineDuration,
            this->block_index_
        );

        if (pipelineRenderingCreateInfo)
        {
            auto renderingCreateInfo = pipelineRenderingCreateInfo->decoded_value;
            for (uint64_t colorIndex = 0; colorIndex < renderingCreateInfo->colorAttachmentCount; ++colorIndex)
            {
                statements.InsertPipelineColorAttachmentFormat(
                    pipelineId, colorIndex, renderingCreateInfo->pColorAttachmentFormats[colorIndex]
                );
            }
        }

        for (uint64_t libraryIndex = 0; libraryIndex < libraryCount; libraryIndex++)
        {
            auto libraryPipelineIter = context.pipelineHandleToId.find(ToInt64(libraryHandles[libraryIndex]));
            if (libraryPipelineIter == context.pipelineHandleToId.end())
            {
                LOG_CMD_WARNING(
                    "Failed to find library pipeline with handle %" PRIu64 "; ignoring", libraryHandles[libraryIndex]
                );
                continue;
            }

            statements.InsertPipelineLibrary(pipelineId, libraryPipelineIter->second);
        }

        GraphicsPipelineVertexInputState vertexInputStateId;
        GraphicsPipelinePreRasterizationShaderState preRasterizationShaderState;
        GraphicsPipelineFragmentShaderState fragmentShaderState;
        GraphicsPipelineFragmentOutputState fragmentOutputState;
        std::optional<int64_t> multisampleStateId;

        if (graphicsLibraryFlags & VK_GRAPHICS_PIPELINE_LIBRARY_VERTEX_INPUT_INTERFACE_BIT_EXT)
        {
            vertexInputStateId = ProcessGraphicsPipelineVertexInputState(args.result, createInfo, pipelineId);
        }
        else
        {
            if (auto library = libraries.find(VK_GRAPHICS_PIPELINE_LIBRARY_VERTEX_INPUT_INTERFACE_BIT_EXT);
                library != libraries.end())
            {
                vertexInputStateId = CopyGraphicsPipelineVertexInputState(pipelineId, library->second.pipelineId);
            }
            else if (!(pipelineFlags & VK_PIPELINE_CREATE_LIBRARY_BIT_KHR))
            {
                // TODO: This is allowed if the pipeline lacks a vertex shader
                LOG_CMD_WARNING("Pipeline is missing vertex input state, but is not a library");
            }
        }
        if (graphicsLibraryFlags & VK_GRAPHICS_PIPELINE_LIBRARY_PRE_RASTERIZATION_SHADERS_BIT_EXT)
        {
            preRasterizationShaderState = ProcessGraphicsPipelinePreRasterizationShaderState(
                deviceId, createInfo, pipelineId, pipelineHandle, feedback
            );
        }
        else
        {
            if (auto library = libraries.find(VK_GRAPHICS_PIPELINE_LIBRARY_PRE_RASTERIZATION_SHADERS_BIT_EXT);
                library != libraries.end())
            {
                preRasterizationShaderState =
                    CopyGraphicsPipelinePreRasterizationShaderState(pipelineId, library->second.pipelineId);
            }
            else if (!(pipelineFlags & VK_PIPELINE_CREATE_LIBRARY_BIT_KHR))
            {
                // This is always required.
                LOG_CMD_WARNING("Pipeline is missing pre rasterization shader state, but is not a library");
            }
        }
        if (graphicsLibraryFlags & VK_GRAPHICS_PIPELINE_LIBRARY_FRAGMENT_SHADER_BIT_EXT)
        {
            fragmentShaderState = ProcessGraphicsPipelineFragmentShaderState(
                deviceId, createInfo, pipelineId, pipelineHandle, preRasterizationShaderState.numShaderStages, feedback
            );
        }
        else
        {
            if (auto library = libraries.find(VK_GRAPHICS_PIPELINE_LIBRARY_FRAGMENT_SHADER_BIT_EXT);
                library != libraries.end())
            {
                fragmentShaderState = CopyGraphicsPipelineFragmentShaderState(
                    pipelineId, library->second.pipelineId, preRasterizationShaderState.numShaderStages
                );
            }
            else if (!(pipelineFlags & VK_PIPELINE_CREATE_LIBRARY_BIT_KHR))
            {
                // TODO: This is technically optional (but doing so discards all fragments)
                LOG_CMD_WARNING("Pipeline is missing fragment shader state, but is not a library");
            }
        }
        if (graphicsLibraryFlags & VK_GRAPHICS_PIPELINE_LIBRARY_FRAGMENT_OUTPUT_INTERFACE_BIT_EXT)
        {
            fragmentOutputState = ProcessGraphicsPipelineFragmentOutputState(createInfo, pipelineId);
        }
        else
        {
            if (auto library = libraries.find(VK_GRAPHICS_PIPELINE_LIBRARY_FRAGMENT_OUTPUT_INTERFACE_BIT_EXT);
                library != libraries.end())
            {
                fragmentOutputState = CopyGraphicsPipelineFragmentOutputState(pipelineId, library->second.pipelineId);
            }
            else if (!(pipelineFlags & VK_PIPELINE_CREATE_LIBRARY_BIT_KHR))
            {
                // TODO: This is technically optional (but doing so discards all fragments)
                LOG_CMD_WARNING("Pipeline is missing fragment output state, but is not a library");
            }
        }
        // Multisample state must be identically defined between fragment shader state and fragment output state; this
        // also implies that if one is null all are null. See VUID-VkGraphicsPipelineCreateInfo-flags-06633,
        // VUID-VkGraphicsPipelineCreateInfo-pLibraries-06635, VUID-VkGraphicsPipelineCreateInfo-pLibraries-06636.
        // We prefer the one directly in the create info for convenience.
        //
        // TODO:
        // https://registry.khronos.org/vulkan/specs/latest/man/html/VkGraphicsPipelineCreateInfo.html#VUID-VkGraphicsPipelineCreateInfo-pRasterizationState-09039
        // claims that multisample state is also queuePresentId in pre-rasterization shader state, but this may be a
        // mistake in the spec: https://github.com/KhronosGroup/Vulkan-Docs/issues/2498
        if ((graphicsLibraryFlags & VK_GRAPHICS_PIPELINE_LIBRARY_FRAGMENT_SHADER_BIT_EXT) ||
            (graphicsLibraryFlags & VK_GRAPHICS_PIPELINE_LIBRARY_FRAGMENT_OUTPUT_INTERFACE_BIT_EXT))
        {
            multisampleStateId = ProcessGraphicsPipelineMultisampleState(createInfo, pipelineId);
        }
        else
        {
            // However, since both Fragment Shader State and Fragment Output State are optional, we need to check both
            // libraries. Not containing that state is different from containing that state but having a null
            // pMultisampleState.
            if (auto shaderLibrary = libraries.find(VK_GRAPHICS_PIPELINE_LIBRARY_FRAGMENT_SHADER_BIT_EXT);
                shaderLibrary != libraries.end())
            {
                multisampleStateId = CopyGraphicsPipelineMultisampleState(pipelineId, shaderLibrary->second.pipelineId);
            }
            else if (auto outputLibrary =
                         libraries.find(VK_GRAPHICS_PIPELINE_LIBRARY_FRAGMENT_OUTPUT_INTERFACE_BIT_EXT);
                     outputLibrary != libraries.end())
            {
                multisampleStateId = CopyGraphicsPipelineMultisampleState(pipelineId, outputLibrary->second.pipelineId);
            }
            else
            {
                // Both are optional, and a warning would have already been logged above regardless
            }
        }

        auto subpassIndex = createInfo.decoded_value->subpass;
        statements.InsertGraphicsPipelineInfo(
            pipelineId,
            graphicsLibraryFlags,
            subpassIndex,
            vertexInputStateId.inputAssemblyStateId,
            vertexInputStateId.vertexInputStateId,
            preRasterizationShaderState.tessellationStateId,
            preRasterizationShaderState.viewportStateId,
            preRasterizationShaderState.rasterizationStateId,
            multisampleStateId,
            fragmentShaderState.depthStencilStateId,
            fragmentOutputState.colorBlendStateId
        );
    }
}

void VulkanSqliteConsumerExt::Process_vkCreateComputePipelines(
    const ApiCallInfo& callInfo, args::CreateComputePipelines& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCreateComputePipelines(callInfo, args);

    auto [pipelinesValid, pipelines, pipelineCount] = GetHandleArray(&args.pPipelines);
    if (!pipelinesValid)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to create compute pipeline, invalid args.pPipelines array");
        }
        return;
    }

    auto [createInfosValid, createInfos, createInfosCount] = GetMetaStructArray(&args.pCreateInfos);
    if (!createInfosValid)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to create compute pipeline, invalid args.pCreateInfos struct array");
        }
        return;
    }

    for (size_t i = 0; i < pipelineCount; ++i)
    {
        auto& createInfo = createInfos[i];

        auto pipelineFlags = createInfo.decoded_value->flags;

        const Decoded_VkPipelineCreationFeedbackCreateInfo* feedbackCreateInfo = nullptr;
        auto pnext = createInfo.pNext;
        while (pnext != nullptr)
        {
            auto header = reinterpret_cast<const VulkanMetaStructHeader*>(pnext->GetMetaStructPointer());
            if (*header->sType == gfxrecon::util::GetSType<VkPipelineCreationFeedbackCreateInfo>())
            {
                feedbackCreateInfo = reinterpret_cast<const Decoded_VkPipelineCreationFeedbackCreateInfo*>(header);
            }
            else
            {
                LogUnsupportedPNext(*header->sType);
            }

            pnext = header->pNext;
        }
        auto feedback = ReadPipelineCreationFeedback(feedbackCreateInfo);

        std::optional<int64_t> basePipelineId = std::nullopt;
        if (pipelineFlags & VK_PIPELINE_CREATE_DERIVATIVE_BIT)
        {
            auto basePipelineHandle = createInfo.basePipelineHandle;
            if (basePipelineHandle == format::kNullHandleId)
            {
                if (createInfo.decoded_value->basePipelineIndex < 0)
                {
                    if (args.result == VK_SUCCESS)
                    {
                        LOG_CMD_WARNING(
                            "Derivative pipeline has null basePipelineHandle and basePipelineIndex %d is out of range, "
                            "setting foreign key to NULL",
                            createInfo.decoded_value->basePipelineIndex
                        );
                    }
                }
                else if (static_cast<size_t>(createInfo.decoded_value->basePipelineIndex) >= i)
                {
                    if (args.result == VK_SUCCESS)
                    {
                        LOG_CMD_WARNING(
                            "Derivative pipeline has null basePipelineHandle and basePipelineIndex %d is for a "
                            "non-created pipeline at index %" PRIu64 ", setting foreign key to NULL",
                            createInfo.decoded_value->basePipelineIndex,
                            i
                        );
                    }
                }
                else
                {
                    basePipelineHandle = pipelines[createInfo.decoded_value->basePipelineIndex];
                }
            }
            else if (args.result == VK_SUCCESS && createInfo.decoded_value->basePipelineIndex != -1)
            {
                LOG_CMD_WARNING(
                    "Derivative pipeline has both basePipelineHandle and basePipelineIndex "
                    "set; using basePipelineHandle"
                );
            }

            if (basePipelineHandle != format::kNullHandleId)
            {
                auto basePipelineIter = context.pipelineHandleToId.find(ToInt64(basePipelineHandle));
                if (basePipelineIter == context.pipelineHandleToId.end())
                {
                    LOG_CMD_WARNING(
                        "Failed to find base pipeline with handle %" PRIu64 ", setting foreign key to NULL",
                        basePipelineHandle
                    );
                }
                else
                {
                    basePipelineId = basePipelineIter->second;
                }
            }
        }

        std::optional<int64_t> pipelineLayout = std::nullopt;
        auto pipelineLayoutIter = context.pipelineLayoutHandleToId.find(ToInt64(createInfo.layout));
        if (pipelineLayoutIter == context.pipelineLayoutHandleToId.end())
        {
            LOG_CMD_WARNING(
                "Failed to find pipeline layout with handle %" PRIu64 ", setting foreign key to NULL", createInfo.layout
            );
        }
        else
        {
            pipelineLayout = pipelineLayoutIter->second;
        }

        auto pipeline = pipelines[i];
        auto pipelineHandle = ToInt64(pipeline);
        auto deviceId = context.GetDeviceId(args.device);
        auto pipelineId = statements.InsertPipelineCompute(
            pipelineHandle,
            deviceId,
            pipelineFlags,
            basePipelineId,
            pipelineLayout,
            feedback.pipelineFlags,
            feedback.pipelineDuration,
            this->block_index_
        );

        statements.InsertComputePipelineInfo(pipelineId);

        // process stage - compute only has one
        auto stageInfo = createInfo.stage;
        if (!stageInfo)
        {
            if (args.result == VK_SUCCESS)
            {
                LOG_CMD_WARNING(
                    "Failed to create compute pipeline stage for pipeline with handle %" PRIu64 ", invalid stage info",
                    pipeline
                );
            }
        }
        else
        {
            auto [stageFeedbackFlags, stageCreateDuration] = GetStageCreationFeedback(feedback, 0);
            ProcessPipelineShaderStageCreateInfo(
                deviceId, pipelineId, pipelineHandle, *stageInfo, 0, stageFeedbackFlags, stageCreateDuration
            );
        }
    }
}

void VulkanSqliteConsumerExt::Process_vkCreateRayTracingPipelinesNV(
    const ApiCallInfo& callInfo, args::CreateRayTracingPipelinesNV& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCreateRayTracingPipelinesNV(callInfo, args);

    auto [pipelinesValid, pipelines, pipelineCount] = GetHandleArray(&args.pPipelines);
    if (!pipelinesValid)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to create raytracing pipeline, invalid args.pPipelines array");
        }
        return;
    }

    auto [createInfosValid, createInfos, createInfosCount] = GetMetaStructArray(&args.pCreateInfos);
    if (!createInfosValid)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to create raytracing pipeline, invalid args.pCreateInfos struct array");
        }
        return;
    }

    for (size_t i = 0; i < pipelineCount; ++i)
    {
        auto& createInfo = createInfos[i];

        auto pipelineFlags = createInfo.decoded_value->flags;

        const Decoded_VkPipelineCreationFeedbackCreateInfo* feedbackCreateInfo = nullptr;
        auto pnext = createInfo.pNext;
        while (pnext != nullptr)
        {
            auto header = reinterpret_cast<const VulkanMetaStructHeader*>(pnext->GetMetaStructPointer());
            if (*header->sType == gfxrecon::util::GetSType<VkPipelineCreationFeedbackCreateInfo>())
            {
                feedbackCreateInfo = reinterpret_cast<const Decoded_VkPipelineCreationFeedbackCreateInfo*>(header);
            }
            else
            {
                LogUnsupportedPNext(*header->sType);
            }

            pnext = header->pNext;
        }
        auto feedback = ReadPipelineCreationFeedback(feedbackCreateInfo);

        std::optional<int64_t> basePipelineId = std::nullopt;
        if (pipelineFlags & VK_PIPELINE_CREATE_DERIVATIVE_BIT)
        {
            auto basePipelineHandle = createInfo.basePipelineHandle;
            if (basePipelineHandle == format::kNullHandleId)
            {
                if (createInfo.decoded_value->basePipelineIndex < 0)
                {
                    if (args.result == VK_SUCCESS)
                    {
                        LOG_CMD_WARNING(
                            "Derivative pipeline has null basePipelineHandle and basePipelineIndex %d is out of range, "
                            "setting foreign key to NULL",
                            createInfo.decoded_value->basePipelineIndex
                        );
                    }
                }
                else if (static_cast<size_t>(createInfo.decoded_value->basePipelineIndex) >= i)
                {
                    if (args.result == VK_SUCCESS)
                    {
                        LOG_CMD_WARNING(
                            "Derivative pipeline has null basePipelineHandle and basePipelineIndex %d is for a "
                            "non-created pipeline at index %" PRIu64 ", setting foreign key to NULL",
                            createInfo.decoded_value->basePipelineIndex,
                            i
                        );
                    }
                }
                else
                {
                    basePipelineHandle = pipelines[createInfo.decoded_value->basePipelineIndex];
                }
            }
            else if (args.result == VK_SUCCESS && createInfo.decoded_value->basePipelineIndex != -1)
            {
                LOG_CMD_WARNING(
                    "Derivative pipeline has both basePipelineHandle and basePipelineIndex "
                    "set; using basePipelineHandle"
                );
            }

            if (basePipelineHandle != format::kNullHandleId)
            {
                auto basePipelineIter = context.pipelineHandleToId.find(ToInt64(basePipelineHandle));
                if (basePipelineIter == context.pipelineHandleToId.end())
                {
                    LOG_CMD_WARNING(
                        "Failed to find base pipeline with handle %" PRIu64 ", setting foreign key to NULL",
                        basePipelineHandle
                    );
                }
                else
                {
                    basePipelineId = basePipelineIter->second;
                }
            }
        }

        std::optional<int64_t> pipelineLayout = std::nullopt;
        auto pipelineLayoutIter = context.pipelineLayoutHandleToId.find(ToInt64(createInfo.layout));
        if (pipelineLayoutIter == context.pipelineLayoutHandleToId.end())
        {
            LOG_CMD_WARNING(
                "Failed to find pipeline layout with handle %" PRIu64 ", setting foreign key to NULL", createInfo.layout
            );
        }
        else
        {
            pipelineLayout = pipelineLayoutIter->second;
        }

        auto pipeline = pipelines[i];
        auto pipelineHandle = ToInt64(pipeline);
        auto deviceId = context.GetDeviceId(args.device);
        auto pipelineId = statements.InsertPipelineRayTracingNV(
            pipelineHandle,
            deviceId,
            pipelineFlags,
            basePipelineId,
            pipelineLayout,
            feedback.pipelineFlags,
            feedback.pipelineDuration,
            this->block_index_
        );

        auto maxRecursionDepth = createInfo.decoded_value->maxRecursionDepth;
        statements.InsertRaytracingPipelineInfo(pipelineId, maxRecursionDepth, std::nullopt, std::nullopt);

        auto [stagesValid, stageInfos, stageCount] = GetMetaStructArray(createInfo.pStages);
        if (!stagesValid)
        {
            if (args.result == VK_SUCCESS)
            {
                LOG_CMD_WARNING(
                    "Failed to create raytracing stage for pipeline with handle %" PRIu64 ", invalid pStages array",
                    pipeline
                );
            }
        }
        else
        {
            for (size_t stageIndex = 0; stageIndex < stageCount; ++stageIndex)
            {
                auto [stageFeedbackFlags, stageCreateDuration] = GetStageCreationFeedback(feedback, stageIndex);
                ProcessPipelineShaderStageCreateInfo(
                    deviceId,
                    pipelineId,
                    pipelineHandle,
                    stageInfos[stageIndex],
                    stageIndex,
                    stageFeedbackFlags,
                    stageCreateDuration
                );
            }
        }
    }
}

void VulkanSqliteConsumerExt::Process_vkCreateRayTracingPipelinesKHR(
    const ApiCallInfo& callInfo, args::CreateRayTracingPipelinesKHR& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCreateRayTracingPipelinesKHR(callInfo, args);

    auto [pipelinesValid, pipelines, pipelineCount] = GetHandleArray(&args.pPipelines);
    if (!pipelinesValid)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to create raytracing pipeline, invalid args.pPipelines array");
        }
        return;
    }

    auto [createInfosValid, createInfos, createInfosCount] = GetMetaStructArray(&args.pCreateInfos);
    if (!createInfosValid)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to create raytracing pipeline, invalid args.pCreateInfos struct array");
        }
        return;
    }

    for (size_t i = 0; i < pipelineCount; ++i)
    {
        auto& createInfo = createInfos[i];

        auto pipelineFlags = createInfo.decoded_value->flags;

        const Decoded_VkPipelineCreationFeedbackCreateInfo* feedbackCreateInfo = nullptr;
        auto pnext = createInfo.pNext;
        while (pnext != nullptr)
        {
            auto header = reinterpret_cast<const VulkanMetaStructHeader*>(pnext->GetMetaStructPointer());
            if (*header->sType == gfxrecon::util::GetSType<VkPipelineCreationFeedbackCreateInfo>())
            {
                feedbackCreateInfo = reinterpret_cast<const Decoded_VkPipelineCreationFeedbackCreateInfo*>(header);
            }
            else
            {
                LogUnsupportedPNext(*header->sType);
            }

            pnext = header->pNext;
        }
        auto feedback = ReadPipelineCreationFeedback(feedbackCreateInfo);

        std::optional<int64_t> basePipelineId = std::nullopt;
        if (pipelineFlags & VK_PIPELINE_CREATE_DERIVATIVE_BIT)
        {
            auto basePipelineHandle = createInfo.basePipelineHandle;
            if (basePipelineHandle == format::kNullHandleId)
            {
                if (createInfo.decoded_value->basePipelineIndex < 0)
                {
                    if (args.result == VK_SUCCESS)
                    {
                        LOG_CMD_WARNING(
                            "Derivative pipeline has null basePipelineHandle and basePipelineIndex %d is out of range, "
                            "setting foreign key to NULL",
                            createInfo.decoded_value->basePipelineIndex
                        );
                    }
                }
                else if (static_cast<size_t>(createInfo.decoded_value->basePipelineIndex) >= i)
                {
                    if (args.result == VK_SUCCESS)
                    {
                        LOG_CMD_WARNING(
                            "Derivative pipeline has null basePipelineHandle and basePipelineIndex %d is for a "
                            "non-created pipeline at index %" PRIu64 ", setting foreign key to NULL",
                            createInfo.decoded_value->basePipelineIndex,
                            i
                        );
                    }
                }
                else
                {
                    basePipelineHandle = pipelines[createInfo.decoded_value->basePipelineIndex];
                }
            }
            else if (args.result == VK_SUCCESS && createInfo.decoded_value->basePipelineIndex != -1)
            {
                LOG_CMD_WARNING(
                    "Derivative pipeline has both basePipelineHandle and basePipelineIndex "
                    "set; using basePipelineHandle"
                );
            }

            if (basePipelineHandle != format::kNullHandleId)
            {
                auto basePipelineIter = context.pipelineHandleToId.find(ToInt64(basePipelineHandle));
                if (basePipelineIter == context.pipelineHandleToId.end())
                {
                    LOG_CMD_WARNING(
                        "Failed to find base pipeline with handle %" PRIu64 ", setting foreign key to NULL",
                        basePipelineHandle
                    );
                }
                else
                {
                    basePipelineId = basePipelineIter->second;
                }
            }
        }

        std::optional<int64_t> pipelineLayout = std::nullopt;
        auto pipelineLayoutIter = context.pipelineLayoutHandleToId.find(ToInt64(createInfo.layout));
        if (pipelineLayoutIter == context.pipelineLayoutHandleToId.end())
        {
            LOG_CMD_WARNING(
                "Failed to find pipeline layout with handle %" PRIu64 ", setting foreign key to NULL", createInfo.layout
            );
        }
        else
        {
            pipelineLayout = pipelineLayoutIter->second;
        }

        auto pipeline = pipelines[i];
        auto pipelineHandle = ToInt64(pipeline);
        auto deviceId = context.GetDeviceId(args.device);
        auto pipelineId = statements.InsertPipelineRayTracing(
            pipelineHandle,
            deviceId,
            pipelineFlags,
            basePipelineId,
            pipelineLayout,
            feedback.pipelineFlags,
            feedback.pipelineDuration,
            this->block_index_
        );

        auto [stagesValid, stageInfos, stageCount] = GetMetaStructArray(createInfo.pStages);
        if (!stagesValid)
        {
            if (args.result == VK_SUCCESS)
            {
                LOG_CMD_WARNING(
                    "Failed to create raytracing stage for pipeline with handle %" PRIu64 ", invalid pStages array",
                    pipeline
                );
            }
        }
        else
        {
            for (size_t stageIndex = 0; stageIndex < stageCount; ++stageIndex)
            {
                auto [stageFeedbackFlags, stageCreateDuration] = GetStageCreationFeedback(feedback, stageIndex);
                ProcessPipelineShaderStageCreateInfo(
                    deviceId,
                    pipelineId,
                    pipelineHandle,
                    stageInfos[stageIndex],
                    stageIndex,
                    stageFeedbackFlags,
                    stageCreateDuration
                );
            }
        }

        ProcessPipelineDynamicStateCreateInfo(createInfo.pDynamicState, pipelineId, RAY_TRACING_DYNAMIC_STATES);

        auto maxRecursionDepth = createInfo.decoded_value->maxPipelineRayRecursionDepth;
        auto [libraryInterfaceValid, libraryInterface] = GetMetaStructPointer(createInfo.pLibraryInterface);
        std::optional<int64_t> maxPipelineRayPayloadSize = std::nullopt;
        std::optional<int64_t> maxPipelineRayHitAttributeSize = std::nullopt;
        if (libraryInterfaceValid)
        {
            LogUnsupportedPNext(libraryInterface->pNext);

            maxPipelineRayPayloadSize = libraryInterface->decoded_value->maxPipelineRayPayloadSize;
            maxPipelineRayHitAttributeSize = libraryInterface->decoded_value->maxPipelineRayHitAttributeSize;
        }

        auto raytracingPipelineId = statements.InsertRaytracingPipelineInfo(
            pipelineId, maxRecursionDepth, maxPipelineRayPayloadSize, maxPipelineRayHitAttributeSize
        );

        auto [groupsValid, groups, groupCount] = GetMetaStructArray(createInfo.pGroups);
        if (groupsValid)
        {
            for (size_t groupIndex = 0; groupIndex < groupCount; ++groupIndex)
            {
                auto& group = groups[groupIndex];
                auto groupType = group.decoded_value->type;
                auto generalShaderIndex = group.decoded_value->generalShader;
                auto closestHitShaderIndex = group.decoded_value->closestHitShader;
                auto anyHitShaderIndex = group.decoded_value->anyHitShader;
                auto intersectionShaderIndex = group.decoded_value->intersectionShader;

                statements.InsertRaytracingShaderGroup(
                    raytracingPipelineId,
                    pipelineId,
                    groupType,
                    generalShaderIndex,
                    closestHitShaderIndex,
                    anyHitShaderIndex,
                    intersectionShaderIndex
                );
            }
        }

        auto [libraryInfoValid2, libraryInfo2] = GetMetaStructPointer(createInfo.pLibraryInfo);
        if (libraryInfoValid2)
        {
            LogUnsupportedPNext(libraryInfo2->pNext);

            auto [librariesValid, libraries, libraryCount2] = GetHandleArray(&libraryInfo2->pLibraries);
            if (librariesValid)
            {
                for (size_t libraryIndex = 0; libraryIndex < libraryCount2; ++libraryIndex)
                {
                    auto library = libraries[libraryIndex];
                    auto libraryPipelineIter = context.pipelineHandleToId.find(ToInt64(library));
                    if (libraryPipelineIter == context.pipelineHandleToId.end())
                    {
                        LOG_CMD_WARNING("Failed to find library pipeline with handle %" PRIu64 ", ignoring", library);
                        continue;
                    }
                    statements.InsertPipelineLibrary(pipelineId, libraryPipelineIter->second);
                }
            }
        }
    }
}

void VulkanSqliteConsumerExt::Process_vkDestroyPipeline(const ApiCallInfo& callInfo, args::DestroyPipeline& args)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkDestroyPipeline(callInfo, args);

    if (auto id = context.ExtractId(args.pipeline, context.pipelineHandleToId, "pipeline", this->block_index_))
    {
        statements.DestroyObject(statements.destroyPipelineUpdateStatement, this->block_index_, *id);
        // This applies to anonymous shader modules created during vkCreateGraphicsPipelines et al (implemented in
        // ProcessPipelineShaderStageCreateInfo). It doesn't apply to normal shader modules from vkCreateShaderModule.
        statements.DestroyObject(
            statements.destroyPipelineAnonymousShaderModulesUpdateStatement, this->block_index_, *id
        );
    }
}

void VulkanSqliteConsumerExt::Process_vkCreatePipelineLayout(
    const ApiCallInfo& callInfo, args::CreatePipelineLayout& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCreatePipelineLayout(callInfo, args);

    auto [pipelineLayoutValid, pipelineLayout] = GetHandle(&args.pPipelineLayout);
    if (!pipelineLayoutValid)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to create pipeline layout, invalid pPipelineLayout handle");
        }
        return;
    }

    auto [createInfoValid, createInfo] = GetMetaStructPointer(&args.pCreateInfo);
    if (!createInfoValid)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to create pipeline layout info, invalid pCreateInfo");
        }
    }
    else
    {
        auto flags = createInfo->decoded_value->flags;

        auto pipelineLayoutHandle = ToInt64(pipelineLayout);
        auto deviceId = context.GetDeviceId(args.device);
        auto pipelineLayoutId =
            statements.InsertPipelineLayout(pipelineLayoutHandle, deviceId, flags, this->block_index_);

        LogUnsupportedPNext(createInfo->pNext);

        auto [setLayoutsValid, setLayouts, setLayoutCount] = GetHandleArray(&createInfo->pSetLayouts);
        if (setLayoutsValid)
        {
            for (size_t setIndex = 0; setIndex < setLayoutCount; ++setIndex)
            {
                auto layout = setLayouts[setIndex];
                std::optional<int64_t> layoutId = std::nullopt;
                if (layout != format::kNullHandleId)
                {
                    layoutId = context.GetDescriptorSetLayoutId(layout);
                }
                else
                {
                    // Null descriptor set layouts are allowed with VK_PIPELINE_LAYOUT_CREATE_INDEPENDENT_SETS_BIT_EXT
                }

                if (layoutId.has_value())
                {
                    context.pipelineLayoutSetIndexToLayoutId[pipelineLayoutId][setIndex] = layoutId.value();
                }

                statements.InsertPipelineDescriptorSetLayout(pipelineLayoutId, setIndex, layoutId);
            }
        }

        auto [pushConstantRangesValid, pushConstantRanges, pushConstantRangesCount] =
            GetMetaStructArray(createInfo->pPushConstantRanges);
        if (pushConstantRangesValid)
        {
            for (size_t i = 0; i < pushConstantRangesCount; ++i)
            {
                auto& pushConstantRange = pushConstantRanges[i];
                auto stageFlags = pushConstantRange.decoded_value->stageFlags;
                auto offset = pushConstantRange.decoded_value->offset;
                auto size = pushConstantRange.decoded_value->size;
                statements.InsertPipelinePushConstantRange(pipelineLayoutId, i, stageFlags, offset, size);
            }
        }
    }
}

void VulkanSqliteConsumerExt::Process_vkDestroyPipelineLayout(
    const ApiCallInfo& callInfo, args::DestroyPipelineLayout& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkDestroyPipelineLayout(callInfo, args);

    if (auto id = context.ExtractId(
            args.pipelineLayout, context.pipelineLayoutHandleToId, "pipelineLayout", this->block_index_
        ))
    {
        statements.DestroyObject(statements.destroyPipelineLayoutUpdateStatement, this->block_index_, *id);
    }
}

void VulkanSqliteConsumerExt::Process_vkCreateDescriptorSetLayout(
    const ApiCallInfo& callInfo, args::CreateDescriptorSetLayout& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCreateDescriptorSetLayout(callInfo, args);

    auto [setLayoutValid, setLayout] = GetHandle(&args.pSetLayout);
    if (!setLayoutValid)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to create descriptor set layout, invalid pSetLayout handle");
        }
        return;
    }

    auto [createInfoValid, createInfo] = GetMetaStructPointer(&args.pCreateInfo);
    if (!createInfoValid)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to create descriptor set layout info, invalid pCreateInfo");
        }
        return;
    }

    auto [bindingsValid, bindings, bindingsCount] = GetMetaStructArray(createInfo->pBindings);
    const VkDescriptorBindingFlags* bindingFlagsPointer = nullptr;

    auto pnext = createInfo->pNext;
    while (pnext != nullptr)
    {
        auto header = reinterpret_cast<const VulkanMetaStructHeader*>(pnext->GetMetaStructPointer());
        if (*header->sType == gfxrecon::util::GetSType<VkDescriptorSetLayoutBindingFlagsCreateInfo>())
        {
            auto* flagsCreateInfo =
                reinterpret_cast<const Decoded_VkDescriptorSetLayoutBindingFlagsCreateInfo*>(header);
            auto [flagsValid, flags, flagsCount] = GetPointerArray(&flagsCreateInfo->pBindingFlags);
            if (flagsValid)
            {
                if (flagsCount == bindingsCount)
                {
                    bindingFlagsPointer = flags;
                }
                else if (flagsCount != 0)
                {
                    // https://registry.khronos.org/vulkan/specs/latest/man/html/VkDescriptorSetLayoutBindingFlagsCreateInfo.html#VUID-VkDescriptorSetLayoutBindingFlagsCreateInfo-bindingCount-03002
                    GFXRECON_SQLITE_LOG_WARNING_AT(
                        this->block_index_,
                        "Unexpected bindingCount for flags (%" PRIu64 ") vs bindings (%" PRIu64
                        ") when creating descriptor set layout",
                        flagsCount,
                        bindingsCount
                    );
                }
            }
        }
        else
        {
            // VkMutableDescriptorTypeCreateInfoEXT
            LogUnsupportedPNext(*header->sType);
        }

        pnext = header->pNext;
    }

    auto flags = createInfo->decoded_value->flags;

    auto descriptorSetLayoutHandle = ToInt64(setLayout);
    auto deviceId = context.GetDeviceId(args.device);
    auto descriptorSetLayoutId =
        statements.InsertDescriptorSetLayout(descriptorSetLayoutHandle, deviceId, flags, this->block_index_);

    VulkanSqliteConsumerContext::DescriptorSetLayoutInfo info{};
    info.flags = flags;

    for (size_t i = 0; i < bindingsCount; ++i)
    {
        auto& binding = bindings[i];
        auto bindingValue = binding.decoded_value->binding;
        auto descriptorType = binding.decoded_value->descriptorType;
        auto descriptorCount = binding.decoded_value->descriptorCount;
        auto stageFlags = binding.decoded_value->stageFlags;
        auto bindingFlags = (bindingFlagsPointer != nullptr) ? bindingFlagsPointer[i] : 0;
        info.bindings[bindingValue] = { .descriptorType = descriptorType,
                                        .stageFlags = stageFlags,
                                        .descriptorCount = descriptorCount,
                                        .flags = bindingFlags };
        // TODO: handle pImmutableSamplers
        statements.InsertDescriptorSetLayoutBinding(
            descriptorSetLayoutId, bindingValue, descriptorType, descriptorCount, stageFlags, bindingFlags
        );
    }

    context.descriptorSetLayoutToInfo.emplace(descriptorSetLayoutId, std::move(info));
}

void VulkanSqliteConsumerExt::Process_vkDestroyDescriptorSetLayout(
    const ApiCallInfo& callInfo, args::DestroyDescriptorSetLayout& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkDestroyDescriptorSetLayout(callInfo, args);

    if (auto id = context.ExtractId(
            args.descriptorSetLayout, context.descriptorSetLayoutHandleToId, "descriptorSetLayout", this->block_index_
        ))
    {
        statements.DestroyObject(statements.destroyDescriptorSetLayoutUpdateStatement, this->block_index_, *id);
        context.descriptorSetLayoutToInfo.erase(*id);
    }
}

void VulkanSqliteConsumerExt::Process_vkCreateDescriptorPool(
    const ApiCallInfo& callInfo, args::CreateDescriptorPool& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCreateDescriptorPool(callInfo, args);

    auto [poolValid, descriptorPool] = GetHandle(&args.pDescriptorPool);
    if (!poolValid)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to create descriptor pool, invalid pDescriptorPool handle");
        }
        return;
    }

    auto [createInfoValid, createInfo] = GetMetaStructPointer(&args.pCreateInfo);
    if (!createInfoValid)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to set descriptor pool info, invalid pCreateInfo");
        }
        return;
    }

    LogUnsupportedPNext(createInfo->pNext);

    auto& ci = *createInfo->decoded_value;
    // TODO: Handle poolSizeCount and pPoolSizes

    statements.InsertDescriptorPool(descriptorPool, args.device, ci.flags, ci.maxSets, this->block_index_);
}

void VulkanSqliteConsumerExt::Process_vkDestroyDescriptorPool(
    const ApiCallInfo& callInfo, args::DestroyDescriptorPool& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkDestroyDescriptorPool(callInfo, args);

    if (auto id = context.ExtractId(
            args.descriptorPool, context.descriptorPoolHandleToId, "descriptor pool", this->block_index_
        ))
    {
        statements.DestroyObject(statements.destroyDescriptorPoolUpdateStatement, this->block_index_, *id);
        // update all un-freed associated descriptor sets as they are now implicitly freed
        // TODO: this bulk cascade doesn't erase context.descriptorSetHandleToInfo for the sets it
        // implicitly frees - unlike Process_vkFreeDescriptorSets, which erases that map per handle
        // on the fully-explicit path. A handle freed this way stays resolvable in memory as a
        // now-stale reference until the driver reuses it for a new descriptor set. Known, deferred
        // leak - see the same TODO on VulkanSqliteConsumerExt::ReleaseInstanceDependents, which
        // generalizes this exact bulk-cascade idiom to the rest of the object graph.
        statements.DestroyObject(statements.freePoolDescriptorSetsUpdateStatement, this->block_index_, *id);
    }
}

void VulkanSqliteConsumerExt::Process_vkResetDescriptorPool(
    const ApiCallInfo& callInfo, args::ResetDescriptorPool& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkResetDescriptorPool(callInfo, args);

    auto descriptorPoolIter = context.descriptorPoolHandleToId.find(ToInt64(args.descriptorPool));
    if (descriptorPoolIter == context.descriptorPoolHandleToId.end())
    {
        LOG_CMD_WARNING(
            "Failed to reset descriptor pool, no descriptor pool found with handle %" PRIu64, args.descriptorPool
        );
        return;
    }

    // update all un-freed associated descriptor sets as they are now implicitly freed
    // TODO: same context.descriptorSetHandleToInfo leak as in Process_vkDestroyDescriptorPool above.
    statements.DestroyObject(
        statements.freePoolDescriptorSetsUpdateStatement, this->block_index_, descriptorPoolIter->second
    );
}

void VulkanSqliteConsumerExt::Process_vkAllocateDescriptorSets(
    const ApiCallInfo& callInfo, args::AllocateDescriptorSets& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkAllocateDescriptorSets(callInfo, args);

    auto [descriptorSetsValid, descriptorSets, descriptorSetCount] = GetHandleArray(&args.pDescriptorSets);
    if (!descriptorSetsValid)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to allocate descriptor sets, invalid pDescriptorSets");
        }
        return;
    }

    auto [allocateInfoValid, allocateInfo] = GetMetaStructPointer(&args.pAllocateInfo);
    if (!allocateInfo)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to allocate descriptor sets, invalid pAllocateInfo");
        }
        return;
    }

    LogUnsupportedPNext(allocateInfo->pNext);

    auto [descriptorSetLayoutsValid, descriptorSetLayouts, descriptorSetLayoutCount] =
        GetHandleArray(&allocateInfo->pSetLayouts);
    if (!descriptorSetLayoutsValid)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to allocate descriptor sets, invalid pSetLayouts");
        }
        return;
    }
    if (descriptorSetCount != descriptorSetLayoutCount)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING(
                "descriptor set count does not match descriptor set layout count, using minimum of "
                "values to create descriptor sets"
            );
        }
    }

    std::optional<int64_t> descriptorPoolId = std::nullopt;
    auto descriptorPoolIter = context.descriptorPoolHandleToId.find(ToInt64(allocateInfo->descriptorPool));
    if (descriptorPoolIter == context.descriptorPoolHandleToId.end())
    {
        LOG_CMD_WARNING(
            "Failed to find descriptor pool for handle %" PRIu64 ", setting foreign key to NULL",
            allocateInfo->descriptorPool
        );
    }
    else
    {
        descriptorPoolId = descriptorPoolIter->second;
    }

    for (size_t i = 0; i < std::min(descriptorSetCount, descriptorSetLayoutCount); ++i)
    {
        auto layout = descriptorSetLayouts[i];
        // layoutId must not be NULL per VUID-VkDescriptorSetAllocateInfo-pSetLayouts-parameter
        auto layoutId = context.GetDescriptorSetLayoutId(layout);

        auto descriptorSet = descriptorSets[i];
        auto descriptorSetHandle = ToInt64(descriptorSet);

        statements.InsertDescriptorSet(descriptorSetHandle, descriptorPoolId, layoutId, this->block_index_);
    }
}

void VulkanSqliteConsumerExt::Process_vkFreeDescriptorSets(const ApiCallInfo& callInfo, args::FreeDescriptorSets& args)
{

    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkFreeDescriptorSets(callInfo, args);

    auto [descriptorSetsValid, descriptorSets, descriptorSetsCount] = GetHandleArray(&args.pDescriptorSets);
    if (!descriptorSetsValid)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to free descriptor set, invalid pDescriptorSets");
        }
        return;
    }
    for (size_t i = 0; i < descriptorSetsCount; ++i)
    {
        auto descriptorSet = descriptorSets[i];
        if (descriptorSet == format::kNullHandleId)
        {
            continue;
        }
        auto descriptorSetIter = context.descriptorSetHandleToInfo.find(ToInt64(descriptorSet));
        if (descriptorSetIter == context.descriptorSetHandleToInfo.end())
        {
            LOG_CMD_WARNING(
                "Failed to free descriptor set, failed to find descriptor set for handle %" PRIu64, descriptorSet
            );
            continue;
        }
        statements.DestroyObject(
            statements.freeDescriptorSetUpdateStatement, this->block_index_, descriptorSetIter->second.descriptorSetId
        );
        context.descriptorSetHandleToInfo.erase(descriptorSetIter);
    }
}

template <typename T>
    requires std::same_as<T, Decoded_VkRenderPassCreateInfo> || std::same_as<T, Decoded_VkRenderPassCreateInfo2>
void VulkanSqliteConsumerExt::CreateRenderPass(
    VkResult returnValue,
    format::HandleId device,
    StructPointerDecoder<T>* pCreateInfo,
    HandlePointerDecoder<VkRenderPass>* pRenderPass
)
{
    auto [renderPassValid, renderPass] = GetHandle(pRenderPass);
    if (!renderPassValid)
    {
        if (returnValue == VK_SUCCESS)
        {
            GFXRECON_SQLITE_LOG_WARNING_AT(
                this->block_index_, "Failed to create render pass, invalid pRenderPass handle"
            );
        }
        return;
    }
    // For IntelliSense, use GetMetaStructPointer((StructPointerDecoder<Decoded_VkRenderPassCreateInfo2>*)pCreateInfo)
    auto [createInfoValid, createInfo] = GetMetaStructPointer(pCreateInfo);
    if (!createInfoValid)
    {
        if (returnValue == VK_SUCCESS)
        {
            GFXRECON_SQLITE_LOG_WARNING_AT(this->block_index_, "Failed to create render pass, invalid pCreateInfo");
        }
        return;
    }

    LogUnsupportedPNext(createInfo->pNext);

    auto deviceId = context.GetDeviceId(device);
    auto renderPassId =
        statements.InsertRenderPass(renderPass, deviceId, createInfo->decoded_value->flags, this->block_index_);

    auto [attachmentsValid, attachments, attachmentsCount] = GetMetaStructArray(createInfo->pAttachments);
    if (attachmentsValid)
    {
        for (size_t i = 0; i < attachmentsCount; ++i)
        {
            auto& attachment = attachments[i];
            statements.InsertRenderPassAttachment(
                renderPassId,
                i,
                attachment.decoded_value->flags,
                attachment.decoded_value->format,
                attachment.decoded_value->samples,
                attachment.decoded_value->loadOp,
                attachment.decoded_value->storeOp,
                attachment.decoded_value->stencilLoadOp,
                attachment.decoded_value->stencilStoreOp,
                attachment.decoded_value->initialLayout,
                attachment.decoded_value->finalLayout
            );
        }
    }

    auto [subpassesValid, subpasses, subpassesCount] = GetMetaStructArray(createInfo->pSubpasses);
    if (subpassesValid)
    {
        for (size_t subpassIndex = 0; subpassIndex < subpassesCount; ++subpassIndex)
        {
            auto& subpass = subpasses[subpassIndex];
            if constexpr (std::is_same_v<T, Decoded_VkRenderPassCreateInfo2>)
            {
                LogUnsupportedPNext(subpass.pNext);
            }
            auto flags = subpass.decoded_value->flags;
            auto pipelineBindPoint = subpass.decoded_value->pipelineBindPoint;
            statements.InsertRenderSubpass(renderPassId, subpassIndex, flags, pipelineBindPoint);

            // Each array is recorded verbatim, including VK_ATTACHMENT_UNUSED entries, so that the position of a
            // reference (idx) can be mapped back to a shader's attachment location/index.
            auto [inputAttachmentsValid, inputAttachments, inputAttachmentCount] =
                GetMetaStructArray(subpass.pInputAttachments);
            if (inputAttachmentsValid)
            {
                for (size_t j = 0; j < inputAttachmentCount; ++j)
                {
                    auto& inputAttachment = inputAttachments[j];
                    if constexpr (std::is_same_v<T, Decoded_VkRenderPassCreateInfo2>)
                    {
                        LogUnsupportedPNext(inputAttachment.pNext);
                    }
                    statements.InsertSubpassAttachmentReference(
                        statements.renderSubpassInputAttachmentReferenceInsertStatement,
                        renderPassId,
                        subpassIndex,
                        j,
                        inputAttachment.decoded_value->attachment,
                        inputAttachment.decoded_value->layout
                    );
                }
            }
            auto [colorAttachmentsValid, colorAttachments, colorAttachmentCount] =
                GetMetaStructArray(subpass.pColorAttachments);
            if (colorAttachmentsValid)
            {
                for (size_t j = 0; j < colorAttachmentCount; ++j)
                {
                    auto& colorAttachment = colorAttachments[j];
                    if constexpr (std::is_same_v<T, Decoded_VkRenderPassCreateInfo2>)
                    {
                        LogUnsupportedPNext(colorAttachment.pNext);
                    }
                    statements.InsertSubpassAttachmentReference(
                        statements.renderSubpassColorAttachmentReferenceInsertStatement,
                        renderPassId,
                        subpassIndex,
                        j,
                        colorAttachment.decoded_value->attachment,
                        colorAttachment.decoded_value->layout
                    );
                }
            }
            auto [resolveAttachmentsValid, resolveAttachments, resolveAttachmentCount] =
                GetMetaStructArray(subpass.pResolveAttachments);
            if (resolveAttachmentsValid)
            {
                for (size_t j = 0; j < resolveAttachmentCount; ++j)
                {
                    auto& resolveAttachment = resolveAttachments[j];
                    if constexpr (std::is_same_v<T, Decoded_VkRenderPassCreateInfo2>)
                    {
                        LogUnsupportedPNext(resolveAttachment.pNext);
                    }
                    statements.InsertSubpassAttachmentReference(
                        statements.renderSubpassResolveAttachmentReferenceInsertStatement,
                        renderPassId,
                        subpassIndex,
                        j,
                        resolveAttachment.decoded_value->attachment,
                        resolveAttachment.decoded_value->layout
                    );
                }
            }
            auto [preserveAttachmentsValid, preserveAttachments, preserveAttachmentCount] =
                GetPointerArray(&subpass.pPreserveAttachments);
            if (preserveAttachmentCount)
            {
                for (size_t j = 0; j < preserveAttachmentCount; ++j)
                {
                    statements.InsertSubpassPreserveAttachment(renderPassId, subpassIndex, preserveAttachments[j]);
                }
            }
            auto [depthStencilAttachmentValid, depthStencilAttachment] =
                GetMetaStructPointer(subpass.pDepthStencilAttachment);
            if (depthStencilAttachmentValid)
            {
                if constexpr (std::is_same_v<T, Decoded_VkRenderPassCreateInfo2>)
                {
                    LogUnsupportedPNext(depthStencilAttachment->pNext);
                }
                statements.InsertSubpassDepthStencilAttachmentReference(
                    renderPassId,
                    subpassIndex,
                    depthStencilAttachment->decoded_value->attachment,
                    depthStencilAttachment->decoded_value->layout
                );
            }
        }
    }

    auto [dependenciesValid, dependencies, dependenciesCount] = GetMetaStructArray(createInfo->pDependencies);
    if (dependenciesValid)
    {
        for (size_t i = 0; i < dependenciesCount; ++i)
        {
            auto& dependency = dependencies[i];
            if constexpr (std::is_same_v<T, Decoded_VkRenderPassCreateInfo2>)
            {
                LogUnsupportedPNext(dependency.pNext);
            }
            statements.InsertSubpassDependencies(
                renderPassId,
                dependency.decoded_value->srcSubpass,
                dependency.decoded_value->dstSubpass,
                dependency.decoded_value->srcStageMask,
                dependency.decoded_value->dstStageMask,
                dependency.decoded_value->srcAccessMask,
                dependency.decoded_value->dstAccessMask,
                dependency.decoded_value->dependencyFlags
            );
        }
    }
}

void VulkanSqliteConsumerExt::Process_vkCreateRenderPass(const ApiCallInfo& callInfo, args::CreateRenderPass& args)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCreateRenderPass(callInfo, args);

    CreateRenderPass(args.result, args.device, &args.pCreateInfo, &args.pRenderPass);
}

void VulkanSqliteConsumerExt::Process_vkCreateRenderPass2(const ApiCallInfo& callInfo, args::CreateRenderPass2& args)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCreateRenderPass2(callInfo, args);

    CreateRenderPass(args.result, args.device, &args.pCreateInfo, &args.pRenderPass);
}

void VulkanSqliteConsumerExt::Process_vkCreateRenderPass2KHR(
    const ApiCallInfo& callInfo, args::CreateRenderPass2KHR& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCreateRenderPass2KHR(callInfo, args);

    CreateRenderPass(args.result, args.device, &args.pCreateInfo, &args.pRenderPass);
}

void VulkanSqliteConsumerExt::Process_vkDestroyRenderPass(const ApiCallInfo& callInfo, args::DestroyRenderPass& args)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkDestroyRenderPass(callInfo, args);

    if (auto id = context.ExtractId(args.renderPass, context.renderPassHandleToId, "renderPass", this->block_index_))
    {
        statements.DestroyObject(statements.destroyRenderPassUpdateStatement, this->block_index_, *id);
    }
}

void VulkanSqliteConsumerExt::CreateSamplerYcbcrConversion(
    VkResult returnValue,
    format::HandleId device,
    StructPointerDecoder<Decoded_VkSamplerYcbcrConversionCreateInfo>* pCreateInfo,
    HandlePointerDecoder<VkSamplerYcbcrConversion>* pYcbcrConversion
)
{
    auto [conversionValid, conversion] = GetHandle(pYcbcrConversion);
    if (!conversionValid)
    {
        if (returnValue == VK_SUCCESS)
        {
            GFXRECON_SQLITE_LOG_WARNING_AT(
                this->block_index_, "Failed to create sampler ycbcr conversion, invalid pSamplerYcbcrConversion handle"
            );
        }
        return;
    }

    auto [createInfoValid, createInfo] = GetMetaStructPointer(pCreateInfo);
    if (!createInfoValid)
    {
        if (returnValue == VK_SUCCESS)
        {
            GFXRECON_SQLITE_LOG_WARNING_AT(
                this->block_index_, "Failed to create sampler ycbcr conversion, invalid pCreateInfo"
            );
        }
        return;
    }

    LogUnsupportedPNext(createInfo->pNext);

    statements.InsertSamplerYcbcrConversion(
        conversion,
        device,
        createInfo->decoded_value->format,
        createInfo->decoded_value->ycbcrModel,
        createInfo->decoded_value->ycbcrRange,
        createInfo->decoded_value->components,
        createInfo->decoded_value->xChromaOffset,
        createInfo->decoded_value->yChromaOffset,
        createInfo->decoded_value->chromaFilter,
        createInfo->decoded_value->forceExplicitReconstruction,
        this->block_index_
    );
}

void VulkanSqliteConsumerExt::Process_vkCreateSamplerYcbcrConversion(
    const ApiCallInfo& callInfo, args::CreateSamplerYcbcrConversion& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCreateSamplerYcbcrConversion(callInfo, args);

    CreateSamplerYcbcrConversion(args.result, args.device, &args.pCreateInfo, &args.pYcbcrConversion);
}

void VulkanSqliteConsumerExt::Process_vkCreateSamplerYcbcrConversionKHR(
    const ApiCallInfo& callInfo, args::CreateSamplerYcbcrConversionKHR& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCreateSamplerYcbcrConversionKHR(callInfo, args);

    CreateSamplerYcbcrConversion(args.result, args.device, &args.pCreateInfo, &args.pYcbcrConversion);
}

void VulkanSqliteConsumerExt::DestroySamplerYcbcrConversion(format::HandleId ycbcrConversion)
{
    if (auto id = context.ExtractId(
            ycbcrConversion, context.samplerYcbcrConversionHandleToId, "ycbcrConversion", this->block_index_
        ))
    {
        statements.DestroyObject(statements.destroySamplerYcbcrConversionUpdateStatement, this->block_index_, *id);
    }
}

void VulkanSqliteConsumerExt::Process_vkDestroySamplerYcbcrConversion(
    const ApiCallInfo& callInfo, args::DestroySamplerYcbcrConversion& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkDestroySamplerYcbcrConversion(callInfo, args);

    DestroySamplerYcbcrConversion(args.ycbcrConversion);
}

void VulkanSqliteConsumerExt::Process_vkDestroySamplerYcbcrConversionKHR(
    const ApiCallInfo& callInfo, args::DestroySamplerYcbcrConversionKHR& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkDestroySamplerYcbcrConversionKHR(callInfo, args);

    DestroySamplerYcbcrConversion(args.ycbcrConversion);
}

void VulkanSqliteConsumerExt::CreatePrivateDataSlot(
    VkResult returnValue,
    format::HandleId device,
    StructPointerDecoder<Decoded_VkPrivateDataSlotCreateInfo>* pCreateInfo,
    HandlePointerDecoder<VkPrivateDataSlot>* pPrivateDataSlot
)
{
    auto [dataSlotValid, dataSlot] = GetHandle(pPrivateDataSlot);
    if (!dataSlotValid)
    {
        if (returnValue == VK_SUCCESS)
        {
            GFXRECON_SQLITE_LOG_WARNING_AT(
                this->block_index_, "Failed to create private data slot, invalid pPrivateDataSlot handle"
            );
        }
        return;
    }

    auto [createInfoValid, createInfo] = GetMetaStructPointer(pCreateInfo);
    if (!createInfoValid)
    {
        if (returnValue == VK_SUCCESS)
        {
            GFXRECON_SQLITE_LOG_WARNING_AT(
                this->block_index_, "Failed to create private data slot, invalid pCreateInfo"
            );
        }
        return;
    }

    LogUnsupportedPNext(createInfo->pNext);

    statements.InsertPrivateDataSlot(dataSlot, device, this->block_index_);
}

void VulkanSqliteConsumerExt::Process_vkCreatePrivateDataSlot(
    const ApiCallInfo& callInfo, args::CreatePrivateDataSlot& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCreatePrivateDataSlot(callInfo, args);

    CreatePrivateDataSlot(args.result, args.device, &args.pCreateInfo, &args.pPrivateDataSlot);
}

void VulkanSqliteConsumerExt::Process_vkCreatePrivateDataSlotEXT(
    const ApiCallInfo& callInfo, args::CreatePrivateDataSlotEXT& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCreatePrivateDataSlotEXT(callInfo, args);

    CreatePrivateDataSlot(args.result, args.device, &args.pCreateInfo, &args.pPrivateDataSlot);
}

void VulkanSqliteConsumerExt::DestroyPrivateDataSlot(format::HandleId privateDataSlot)
{
    if (auto id = context.ExtractId(
            privateDataSlot, context.privateDataSlotHandleToId, "privateDataSlot", this->block_index_
        ))
    {
        statements.DestroyObject(statements.destroyPrivateDataSlotUpdateStatement, this->block_index_, *id);
    }
}

void VulkanSqliteConsumerExt::Process_vkDestroyPrivateDataSlot(
    const ApiCallInfo& callInfo, args::DestroyPrivateDataSlot& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkDestroyPrivateDataSlot(callInfo, args);

    DestroyPrivateDataSlot(args.privateDataSlot);
}

void VulkanSqliteConsumerExt::Process_vkDestroyPrivateDataSlotEXT(
    const ApiCallInfo& callInfo, args::DestroyPrivateDataSlotEXT& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkDestroyPrivateDataSlotEXT(callInfo, args);

    DestroyPrivateDataSlot(args.privateDataSlot);
}

VkShaderStageFlags VulkanSqliteConsumerExt::StageFlagsForBindPoint(VkPipelineBindPoint bindPoint)
{
    switch (bindPoint)
    {
        case VK_PIPELINE_BIND_POINT_GRAPHICS:
            return VK_SHADER_STAGE_ALL_GRAPHICS | VK_SHADER_STAGE_TASK_BIT_EXT | VK_SHADER_STAGE_MESH_BIT_EXT |
                VK_SHADER_STAGE_CLUSTER_CULLING_BIT_HUAWEI;
        case VK_PIPELINE_BIND_POINT_COMPUTE:
            return VK_SHADER_STAGE_COMPUTE_BIT;
        case VK_PIPELINE_BIND_POINT_RAY_TRACING_KHR:
            return VK_SHADER_STAGE_RAYGEN_BIT_KHR | VK_SHADER_STAGE_ANY_HIT_BIT_KHR |
                VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR | VK_SHADER_STAGE_MISS_BIT_KHR |
                VK_SHADER_STAGE_INTERSECTION_BIT_KHR | VK_SHADER_STAGE_CALLABLE_BIT_KHR;
        case VK_PIPELINE_BIND_POINT_SUBPASS_SHADING_HUAWEI:
            return VK_SHADER_STAGE_SUBPASS_SHADING_BIT_HUAWEI;
        default:
            return 0;
    }
}

void VulkanSqliteConsumerExt::Process_vkCmdBindDescriptorSets(
    const ApiCallInfo& callInfo, args::CmdBindDescriptorSets& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdBindDescriptorSets(callInfo, args);

    auto [descriptorSetsValid, descriptorSets, descriptorSetsCount] = GetHandleArray(&args.pDescriptorSets);
    if (!descriptorSetsValid)
    {
        LOG_CMD_WARNING("Failed to bind descriptor sets, invalid pDescriptorSets");
        return;
    }

    auto commandBufferRecordingIter = context.commandBufferHandleToRecordingId.find(ToInt64(args.commandBuffer));
    if (commandBufferRecordingIter == context.commandBufferHandleToRecordingId.end())
    {
        LOG_CMD_WARNING(
            "Failed to bind descriptor sets, failed to find command buffer recording for command buffer with handle "
            "%" PRIi64,
            args.commandBuffer
        );
        return;
    }
    auto pipelineLayoutIter = context.pipelineLayoutHandleToId.find(ToInt64(args.layout));
    if (pipelineLayoutIter == context.pipelineLayoutHandleToId.end())
    {
        LOG_CMD_WARNING(
            "Failed to bind descriptor sets, failed to find pipeline layout with handle %" PRIi64, args.layout
        );
        return;
    }

    auto [dynamicOffsetValid, dynamicOffsets, dynamicOffsetsCount] = GetPointerArray(&args.pDynamicOffsets);
    uint32_t dynamicOffsetIndex = 0;

    for (size_t i = 0; i < descriptorSetsCount; ++i)
    {
        auto descriptorSet = descriptorSets[i];
        auto descriptorSetIter = context.descriptorSetHandleToInfo.find(ToInt64(descriptorSet));
        if (descriptorSetIter == context.descriptorSetHandleToInfo.end())
        {
            LOG_CMD_WARNING(
                "Failed to bind descriptor set, failed to find descriptor set with handle %" PRIi64, descriptorSet
            );
            continue;
        }
        auto setIndex = args.firstSet + static_cast<uint32_t>(i);

        // we need to generate stage flags based on the pipeline bind point since that is used
        // for filtering and vkCmdBindDescriptorSets does not configure at the stage level
        // we simply gather all stages that apply to the given bind point.
        VkShaderStageFlags stageFlags = StageFlagsForBindPoint(args.pipelineBindPoint);
        if (stageFlags == 0)
        {
            LOG_CMD_WARNING(
                "Failed to set descriptor set stage flags, unknown pipeline bind point %" PRIi64, args.pipelineBindPoint
            );
        }

        auto stateId = statements.InsertStateDescriptorSetBinding(
            this->block_index_,
            commandBufferRecordingIter->second,
            setIndex,
            stageFlags,
            pipelineLayoutIter->second,
            descriptorSetIter->second.descriptorSetId
        );

        auto descriptorSetLayoutIter = context.descriptorSetLayoutToInfo.find(descriptorSetIter->second.layoutId);
        if (descriptorSetLayoutIter != context.descriptorSetLayoutToInfo.end())
        {
            for (auto descriptorSetLayoutBindingIter = descriptorSetLayoutIter->second.bindings.begin();
                 descriptorSetLayoutBindingIter != descriptorSetLayoutIter->second.bindings.end();
                 ++descriptorSetLayoutBindingIter)
            {
                if (descriptorSetLayoutBindingIter->second.descriptorType ==
                        VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC ||
                    descriptorSetLayoutBindingIter->second.descriptorType == VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC)
                {
                    for (uint32_t j = 0; j < descriptorSetLayoutBindingIter->second.descriptorCount;
                         ++j, ++dynamicOffsetIndex)
                    {
                        if (dynamicOffsetIndex < dynamicOffsetsCount)
                        {
                            statements.InsertStateDescriptorSetBindingDynamicOffset(
                                stateId,
                                static_cast<uint32_t>(descriptorSetLayoutBindingIter->first),
                                j,
                                dynamicOffsets[dynamicOffsetIndex]
                            );
                        }
                        else
                        {
                            LOG_CMD_WARNING(
                                "Failed to add descriptor set dynamic offset, invalid number of dynamic offsets"
                            );
                            break;
                        }
                    }
                }
            }
        }
    }
}

void VulkanSqliteConsumerExt::BindDescriptorSets2(
    format::HandleId commandBuffer, StructPointerDecoder<Decoded_VkBindDescriptorSetsInfo>* pBindDescriptorSetsInfo
)
{
    auto [descriptorSetsInfoValid, descriptorSetsInfo] = GetMetaStructPointer(pBindDescriptorSetsInfo);
    if (!descriptorSetsInfoValid)
    {
        GFXRECON_SQLITE_LOG_WARNING_AT(
            this->block_index_, "Failed to bind descriptor sets, invalid pBindDescriptorSetsInfo"
        );
        return;
    }

    LogUnsupportedPNext(descriptorSetsInfo->pNext);

    auto [descriptorSetsValid, descriptorSets, descriptorSetsCount] =
        GetHandleArray(&descriptorSetsInfo->pDescriptorSets);
    if (!descriptorSetsValid)
    {
        GFXRECON_SQLITE_LOG_WARNING_AT(this->block_index_, "Failed to bind descriptor sets, invalid pDescriptorSets");
        return;
    }
    auto commandBufferRecordingIter = context.commandBufferHandleToRecordingId.find(ToInt64(commandBuffer));
    if (commandBufferRecordingIter == context.commandBufferHandleToRecordingId.end())
    {
        GFXRECON_SQLITE_LOG_WARNING_AT(
            this->block_index_,
            "Failed to bind descriptor sets, failed to find command buffer recording for command buffer with handle "
            "%" PRIi64,
            commandBuffer
        );
        return;
    }
    auto pipelineLayoutIter = context.pipelineLayoutHandleToId.find(ToInt64(descriptorSetsInfo->layout));
    if (pipelineLayoutIter == context.pipelineLayoutHandleToId.end())
    {
        GFXRECON_SQLITE_LOG_WARNING_AT(
            this->block_index_,
            "Failed to bind descriptor sets, failed to find pipeline layout with handle %" PRIi64,
            descriptorSetsInfo->layout
        );
        return;
    }

    auto [dynamicOffsetValid, dynamicOffsets, dynamicOffsetsCount] =
        GetPointerArray(&descriptorSetsInfo->pDynamicOffsets);
    uint32_t dynamicOffsetIndex = 0;

    for (size_t i = 0; i < descriptorSetsCount; ++i)
    {
        auto descriptorSet = descriptorSets[i];
        auto descriptorSetIter = context.descriptorSetHandleToInfo.find(ToInt64(descriptorSet));
        if (descriptorSetIter == context.descriptorSetHandleToInfo.end())
        {
            GFXRECON_SQLITE_LOG_WARNING_AT(
                this->block_index_,
                "Failed to bind descriptor set, failed to find descriptor set with handle %" PRIi64,
                descriptorSet
            );
            continue;
        }
        auto binding = descriptorSetsInfo->decoded_value->firstSet + static_cast<uint32_t>(i);

        auto stateId = statements.InsertStateDescriptorSetBinding(
            this->block_index_,
            commandBufferRecordingIter->second,
            binding,
            descriptorSetsInfo->decoded_value->stageFlags,
            pipelineLayoutIter->second,
            descriptorSetIter->second.descriptorSetId
        );

        auto descriptorSetLayoutIter = context.descriptorSetLayoutToInfo.find(descriptorSetIter->second.layoutId);
        if (descriptorSetLayoutIter != context.descriptorSetLayoutToInfo.end())
        {
            for (auto descriptorSetLayoutBindingIter = descriptorSetLayoutIter->second.bindings.begin();
                 descriptorSetLayoutBindingIter != descriptorSetLayoutIter->second.bindings.end();
                 ++descriptorSetLayoutBindingIter)
            {
                if (descriptorSetLayoutBindingIter->second.descriptorType ==
                        VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC ||
                    descriptorSetLayoutBindingIter->second.descriptorType == VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC)
                {
                    for (uint32_t j = 0; j < descriptorSetLayoutBindingIter->second.descriptorCount;
                         ++j, ++dynamicOffsetIndex)
                    {
                        if (dynamicOffsetIndex < dynamicOffsetsCount)
                        {
                            statements.InsertStateDescriptorSetBindingDynamicOffset(
                                stateId,
                                static_cast<uint32_t>(descriptorSetLayoutBindingIter->first),
                                j,
                                dynamicOffsets[dynamicOffsetIndex]
                            );
                        }
                        else
                        {
                            GFXRECON_SQLITE_LOG_WARNING_AT(
                                this->block_index_,
                                "Failed to add descriptor set dynamic offset, invalid number of dynamic offsets"
                            );
                            break;
                        }
                    }
                }
            }
        }
    }
}

void VulkanSqliteConsumerExt::Process_vkCmdBindDescriptorSets2(
    const ApiCallInfo& callInfo, args::CmdBindDescriptorSets2& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdBindDescriptorSets2(callInfo, args);

    BindDescriptorSets2(args.commandBuffer, &args.pBindDescriptorSetsInfo);
}

void VulkanSqliteConsumerExt::Process_vkCmdBindDescriptorSets2KHR(
    const ApiCallInfo& callInfo, args::CmdBindDescriptorSets2KHR& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdBindDescriptorSets2KHR(callInfo, args);

    BindDescriptorSets2(args.commandBuffer, &args.pBindDescriptorSetsInfo);
}

void VulkanSqliteConsumerExt::CreateDescriptorUpdateTemplate(
    VkResult returnValue,
    format::HandleId device,
    StructPointerDecoder<Decoded_VkDescriptorUpdateTemplateCreateInfo>* pCreateInfo,
    HandlePointerDecoder<VkDescriptorUpdateTemplate>* pDescriptorUpdateTemplate
)
{
    auto [updateTemplateValid, updateTemplate] = GetHandle(pDescriptorUpdateTemplate);
    if (!updateTemplateValid)
    {
        if (returnValue == VK_SUCCESS)
        {
            GFXRECON_SQLITE_LOG_WARNING_AT(
                this->block_index_,
                "Failed to create descriptor update template, invalid pDescriptorUpdateTemplate handle"
            );
        }
        return;
    }

    auto [createInfoValid, createInfo] = GetMetaStructPointer(pCreateInfo);
    if (!createInfoValid)
    {
        if (returnValue == VK_SUCCESS)
        {
            GFXRECON_SQLITE_LOG_WARNING_AT(
                this->block_index_, "Failed to create descriptor update template, invalid pCreateInfo"
            );
        }
        return;
    }

    LogUnsupportedPNext(createInfo->pNext);

    // Some fields are only valid based on templateType, and are ignored otherwise (and may be garbage data).
    std::optional<int64_t> descriptorSetLayout = std::nullopt;
    std::optional<VkPipelineBindPoint> pipelineBindPoint = std::nullopt;
    std::optional<int64_t> pipelineLayout = std::nullopt;
    std::optional<uint32_t> setIndex = std::nullopt;
    if (createInfo->decoded_value->templateType == VK_DESCRIPTOR_UPDATE_TEMPLATE_TYPE_DESCRIPTOR_SET)
    {
        descriptorSetLayout = context.GetDescriptorSetLayoutId(createInfo->descriptorSetLayout);
    }
    else if (createInfo->decoded_value->templateType == VK_DESCRIPTOR_UPDATE_TEMPLATE_TYPE_PUSH_DESCRIPTORS)
    {
        pipelineBindPoint = createInfo->decoded_value->pipelineBindPoint;
        pipelineLayout = context.GetPipelineLayoutId(createInfo->pipelineLayout);
        setIndex = createInfo->decoded_value->set;
    }

    auto descriptorUpdateTemplateId = statements.InsertDescriptorUpdateTemplate(
        updateTemplate,
        device,
        createInfo->decoded_value->flags,
        createInfo->decoded_value->templateType,
        descriptorSetLayout,
        pipelineBindPoint,
        pipelineLayout,
        setIndex,
        this->block_index_
    );

    auto [entriesValid, entries, entryCount] = GetMetaStructArray(createInfo->pDescriptorUpdateEntries);

    if (entriesValid)
    {
        for (size_t i = 0; i < entryCount; ++i)
        {
            statements.InsertDescriptorUpdateTemplateEntry(descriptorUpdateTemplateId, entries[i].decoded_value);
        }
    }

    size_t numBytes = graphics::vulkan_struct_deep_copy(createInfo->decoded_value, 1, nullptr);
    std::unique_ptr<uint8_t[]> createInfoData = std::make_unique<uint8_t[]>(numBytes);
    graphics::vulkan_struct_deep_copy(createInfo->decoded_value, 1, createInfoData.get());
    const auto* copiedCreateInfo = reinterpret_cast<const VkDescriptorUpdateTemplateCreateInfo*>(createInfoData.get());

    context.descriptorUpdateTemplateInfo.emplace(
        descriptorUpdateTemplateId, std::make_pair(copiedCreateInfo, std::move(createInfoData))
    );
}

void VulkanSqliteConsumerExt::Process_vkCreateDescriptorUpdateTemplate(
    const ApiCallInfo& callInfo, args::CreateDescriptorUpdateTemplate& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCreateDescriptorUpdateTemplate(callInfo, args);

    CreateDescriptorUpdateTemplate(args.result, args.device, &args.pCreateInfo, &args.pDescriptorUpdateTemplate);
}

void VulkanSqliteConsumerExt::Process_vkCreateDescriptorUpdateTemplateKHR(
    const ApiCallInfo& callInfo, args::CreateDescriptorUpdateTemplateKHR& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCreateDescriptorUpdateTemplateKHR(callInfo, args);

    CreateDescriptorUpdateTemplate(args.result, args.device, &args.pCreateInfo, &args.pDescriptorUpdateTemplate);
}

void VulkanSqliteConsumerExt::DestroyDescriptorUpdateTemplate(format::HandleId descriptorUpdateTemplate)
{
    if (auto id = context.ExtractId(
            descriptorUpdateTemplate,
            context.descriptorUpdateTemplateHandleToId,
            "descriptorUpdateTemplate",
            this->block_index_
        ))
    {
        statements.DestroyObject(statements.destroyDescriptorUpdateTemplateUpdateStatement, this->block_index_, *id);
        context.descriptorUpdateTemplateInfo.erase(*id);
    }
}

void VulkanSqliteConsumerExt::Process_vkDestroyDescriptorUpdateTemplate(
    const ApiCallInfo& callInfo, args::DestroyDescriptorUpdateTemplate& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkDestroyDescriptorUpdateTemplate(callInfo, args);

    DestroyDescriptorUpdateTemplate(args.descriptorUpdateTemplate);
}

void VulkanSqliteConsumerExt::Process_vkDestroyDescriptorUpdateTemplateKHR(
    const ApiCallInfo& callInfo, args::DestroyDescriptorUpdateTemplateKHR& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkDestroyDescriptorUpdateTemplateKHR(callInfo, args);

    DestroyDescriptorUpdateTemplate(args.descriptorUpdateTemplate);
}

void VulkanSqliteConsumerExt::WriteDescriptorSet(
    format::HandleId device, const Decoded_VkWriteDescriptorSet& descriptorWrite
)
{
    auto descriptorSetDstIter = context.descriptorSetHandleToInfo.find(ToInt64(descriptorWrite.dstSet));
    if (descriptorSetDstIter == context.descriptorSetHandleToInfo.end())
    {
        GFXRECON_SQLITE_LOG_WARNING_AT(
            this->block_index_,
            "Failed to write descriptor set, failed to find destination descriptor set with handle "
            "%" PRIu64,
            descriptorWrite.dstSet
        );
        return;
    }

    WriteOrPushDescriptorSet(
        device,
        descriptorWrite,
        descriptorSetDstIter->second.descriptorSetId,
        std::nullopt,
        descriptorSetDstIter->second.layoutId,
        false
    );
}

void VulkanSqliteConsumerExt::WriteOrPushDescriptorSet(
    format::HandleId device,
    const Decoded_VkWriteDescriptorSet& descriptorWrite,
    int64_t descriptorSetDst, // descriptor set ID for writes, descriptor set index for pushes
    std::optional<int64_t> commandBufferRecordingId,
    int64_t layoutId,
    bool isPush,
    std::optional<VkShaderStageFlags> pushStageFlags,
    std::optional<int64_t> pushPipelineLayoutId
)
{
    const auto arrayElement = descriptorWrite.decoded_value->dstArrayElement;
    const auto descriptorType = descriptorWrite.decoded_value->descriptorType;
    const auto descriptorCount = descriptorWrite.decoded_value->descriptorCount;
    const auto dstBinding = descriptorWrite.decoded_value->dstBinding;

    auto descriptorSetLayoutInfoIter = context.descriptorSetLayoutToInfo.find(layoutId);
    if (descriptorSetLayoutInfoIter == context.descriptorSetLayoutToInfo.end())
    {
        GFXRECON_SQLITE_LOG_WARNING_AT(
            this->block_index_,
            "Failed to write descriptor set, failed to find descriptor set layout binding for layout id "
            "%" PRIu64,
            layoutId
        );
        return;
    }

    auto bindingInfoIter = descriptorSetLayoutInfoIter->second.bindings.find(dstBinding);
    if (bindingInfoIter == descriptorSetLayoutInfoIter->second.bindings.end())
    {
        GFXRECON_SQLITE_LOG_WARNING_AT(
            this->block_index_,
            "Failed to write descriptor set, failed to find descriptor set layout binding info for layout id "
            "%" PRIu64 " binding %u",
            layoutId,
            dstBinding
        );
        return;
    }
    const auto initialBindingInfoIter = bindingInfoIter;

    auto [imageInfosValid, imageInfos, imageInfoCount] = GetMetaStructArray(descriptorWrite.pImageInfo);
    auto [bufferInfosValid, bufferInfos, bufferInfoCount] = GetMetaStructArray(descriptorWrite.pBufferInfo);
    auto [texelValid, texels, texelCount] = GetHandleArray(&descriptorWrite.pTexelBufferView);

    const Decoded_VkWriteDescriptorSetAccelerationStructureKHR* accelerationStructureInfo = nullptr;
    const Decoded_VkWriteDescriptorSetAccelerationStructureNV* accelerationStructureNvInfo = nullptr;

    auto pnext = descriptorWrite.pNext;
    while (pnext != nullptr)
    {
        auto header = reinterpret_cast<const VulkanMetaStructHeader*>(pnext->GetMetaStructPointer());
        if (*header->sType == gfxrecon::util::GetSType<VkWriteDescriptorSetAccelerationStructureKHR>())
        {
            accelerationStructureInfo =
                reinterpret_cast<const Decoded_VkWriteDescriptorSetAccelerationStructureKHR*>(header);
        }
        else if (*header->sType == gfxrecon::util::GetSType<VkWriteDescriptorSetAccelerationStructureNV>())
        {
            accelerationStructureNvInfo =
                reinterpret_cast<const Decoded_VkWriteDescriptorSetAccelerationStructureNV*>(header);
        }
        else
        {
            LogUnsupportedPNext(*header->sType);
        }

        pnext = header->pNext;
    }

    auto [accelerationStructsValid, accelerationStructs, accelerationStructCount] =
        GetHandleArray(accelerationStructureInfo ? &accelerationStructureInfo->pAccelerationStructures : nullptr);
    auto [accelerationStructsNvValid, accelerationStructsNv, accelerationStructNvCount] =
        GetHandleArray(accelerationStructureNvInfo ? &accelerationStructureNvInfo->pAccelerationStructures : nullptr);

    auto binding = dstBinding;
    auto element = arrayElement;

    auto deviceId = context.GetDeviceId(device);
    bool nullDescriptorEnabled = false;
    if (deviceId.has_value())
    {
        nullDescriptorEnabled = context.IsDeviceFeatureEnabled(deviceId.value(), "nullDescriptor");
    }

    for (size_t i = 0; i < descriptorCount; ++i, ++element)
    {
        // check for rollover and layout binding info match
        // https://registry.khronos.org/vulkan/specs/latest/html/vkspec.html#descriptorsets-updates-consecutive
        while (element >= bindingInfoIter->second.descriptorCount ||
               bindingInfoIter->second.descriptorType != initialBindingInfoIter->second.descriptorType ||
               bindingInfoIter->second.stageFlags != initialBindingInfoIter->second.stageFlags)
        {
            bindingInfoIter++;
            binding++;
            element = 0;
            if (bindingInfoIter == descriptorSetLayoutInfoIter->second.bindings.end())
            {
                GFXRECON_SQLITE_LOG_WARNING_AT(
                    this->block_index_,
                    "Failed to fully write descriptor set, failed to find descriptor set layout binding info for "
                    "layout id %" PRIu64 " binding %u",
                    layoutId,
                    binding
                );
                return;
            }
        }

        int64_t writeId;
        if (!isPush)
        {
            writeId = statements.InsertDescriptorSetWrite(
                descriptorSetDst, binding, element, descriptorType, this->block_index_
            );
        }
        else
        {
            writeId = statements.InsertStateDescriptorSetPush(
                this->block_index_,
                *commandBufferRecordingId,
                static_cast<uint32_t>(descriptorSetDst),
                binding,
                element,
                descriptorType,
                *pushStageFlags,
                *pushPipelineLayoutId
            );
        }

        if (descriptorType == VK_DESCRIPTOR_TYPE_SAMPLER ||
            descriptorType == VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER ||
            descriptorType == VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE || descriptorType == VK_DESCRIPTOR_TYPE_STORAGE_IMAGE ||
            descriptorType == VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT)
        {
            if (imageInfosValid && i < imageInfoCount)
            {
                auto& imageInfo = imageInfos[i];
                std::optional<int64_t> samplerId = std::nullopt;
                if (descriptorType == VK_DESCRIPTOR_TYPE_SAMPLER ||
                    descriptorType == VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER)
                {
                    // value is only read if its a sampler type
                    // otherwise values can be invalid and out of range by default
                    // https://registry.khronos.org/vulkan/specs/latest/man/html/VkWriteDescriptorSet.html#VUID-VkWriteDescriptorSet-descriptorType-00325
                    if (imageInfo.sampler != format::kNullHandleId || !nullDescriptorEnabled)
                    {
                        samplerId = context.GetSamplerId(imageInfo.sampler, true);
                    }
                }

                std::optional<int64_t> imageViewId = std::nullopt;
                if (descriptorType == VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER ||
                    descriptorType == VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE ||
                    descriptorType == VK_DESCRIPTOR_TYPE_STORAGE_IMAGE ||
                    descriptorType == VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT)
                {
                    // https://registry.khronos.org/vulkan/specs/latest/man/html/VkWriteDescriptorSet.html#VUID-VkWriteDescriptorSet-descriptorType-02996
                    // https://registry.khronos.org/vulkan/specs/latest/man/html/VkWriteDescriptorSet.html#VUID-VkWriteDescriptorSet-descriptorType-07683
                    if (imageInfo.imageView != format::kNullHandleId || !nullDescriptorEnabled)
                    {
                        imageViewId = context.GetImageViewId(imageInfo.imageView, true);
                    }
                }

                statements.InsertDescriptorSetWriteImageInfo(
                    writeId, samplerId, imageViewId, imageInfo.decoded_value->imageLayout, isPush
                );
            }
        }

        if (descriptorType == VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER ||
            descriptorType == VK_DESCRIPTOR_TYPE_STORAGE_BUFFER ||
            descriptorType == VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC ||
            descriptorType == VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC)
        {
            if (bufferInfosValid && i < bufferInfoCount)
            {
                auto& bufferInfo = bufferInfos[i];
                std::optional<int64_t> bufferId = std::nullopt;
                if (bufferInfo.buffer != format::kNullHandleId || !nullDescriptorEnabled)
                {
                    bufferId = context.GetBufferId(bufferInfo.buffer, true);
                }

                statements.InsertDescriptorSetWriteBufferInfo(
                    writeId, bufferId, bufferInfo.decoded_value->offset, bufferInfo.decoded_value->range, isPush
                );
            }
        }

        if (descriptorType == VK_DESCRIPTOR_TYPE_UNIFORM_TEXEL_BUFFER ||
            descriptorType == VK_DESCRIPTOR_TYPE_STORAGE_TEXEL_BUFFER)
        {
            if (texelValid && i < texelCount)
            {
                auto texelBuffer = texels[i];
                std::optional<int64_t> bufferViewId = std::nullopt;
                if (texelBuffer != format::kNullHandleId || !nullDescriptorEnabled)
                {
                    bufferViewId = context.GetBufferViewId(texelBuffer, true);
                }

                statements.InsertDescriptorSetWriteTexelInfo(writeId, bufferViewId, isPush);
            }
        }

        if (descriptorType == VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR)
        {
            if (accelerationStructsValid && i < accelerationStructCount)
            {
                auto accelerationStructure = accelerationStructs[i];
                std::optional<int64_t> accelerationStructureId =
                    context.GetAccelerationStructureId(accelerationStructure, true);
                statements.InsertDescriptorSetWriteAccelerationInfo(writeId, accelerationStructureId, isPush);
            }
        }

        if (descriptorType == VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_NV)
        {
            if (accelerationStructsNvValid && i < accelerationStructNvCount)
            {
                auto accelerationStructureNv = accelerationStructsNv[i];
                std::optional<int64_t> accelerationStructureNvId =
                    context.GetAccelerationStructureNvId(accelerationStructureNv, true);
                statements.InsertDescriptorSetWriteAccelerationNvInfo(writeId, accelerationStructureNvId, isPush);
            }
        }
    }
}

void VulkanSqliteConsumerExt::CopyDescriptorSet(const Decoded_VkCopyDescriptorSet& descriptorCopy)
{
    auto descriptorSetSrcIter = context.descriptorSetHandleToInfo.find(ToInt64(descriptorCopy.srcSet));
    if (descriptorSetSrcIter == context.descriptorSetHandleToInfo.end())
    {
        GFXRECON_SQLITE_LOG_WARNING_AT(
            this->block_index_,
            "Failed to copy descriptor set, failed to find source descriptor set with handle %" PRIu64,
            descriptorCopy.srcSet
        );
        return;
    }
    auto descriptorSetDstIter = context.descriptorSetHandleToInfo.find(ToInt64(descriptorCopy.dstSet));
    if (descriptorSetDstIter == context.descriptorSetHandleToInfo.end())
    {
        GFXRECON_SQLITE_LOG_WARNING_AT(
            this->block_index_,
            "Failed to copy descriptor set, failed to find destination descriptor set with handle %" PRIu64,
            descriptorCopy.dstSet
        );
        return;
    }
    const auto srcBinding = descriptorCopy.decoded_value->srcBinding;
    const auto dstBinding = descriptorCopy.decoded_value->dstBinding;
    const auto arrayElementSrc = descriptorCopy.decoded_value->srcArrayElement;
    const auto arrayElementDst = descriptorCopy.decoded_value->dstArrayElement;
    const auto descriptorCount = descriptorCopy.decoded_value->descriptorCount;

    auto dstDescriptorSetLayoutInfoIter = context.descriptorSetLayoutToInfo.find(descriptorSetDstIter->second.layoutId);
    if (dstDescriptorSetLayoutInfoIter == context.descriptorSetLayoutToInfo.end())
    {
        GFXRECON_SQLITE_LOG_WARNING_AT(
            this->block_index_,
            "Failed to copy descriptor set, failed to find descriptor set layout binding for layout id "
            "%" PRIu64,
            descriptorSetDstIter->second.layoutId
        );
        return;
    }

    auto dstBindingInfoIter = dstDescriptorSetLayoutInfoIter->second.bindings.find(dstBinding);
    if (dstBindingInfoIter == dstDescriptorSetLayoutInfoIter->second.bindings.end())
    {
        GFXRECON_SQLITE_LOG_WARNING_AT(
            this->block_index_,
            "Failed to copy descriptor set, failed to find descriptor set layout binding info for layout id "
            "%" PRIu64 " binding %u",
            descriptorSetDstIter->second.layoutId,
            dstBinding
        );
        return;
    }
    auto srcDescriptorSetLayoutInfoIter = context.descriptorSetLayoutToInfo.find(descriptorSetSrcIter->second.layoutId);
    if (srcDescriptorSetLayoutInfoIter == context.descriptorSetLayoutToInfo.end())
    {
        GFXRECON_SQLITE_LOG_WARNING_AT(
            this->block_index_,
            "Failed to copy descriptor set, failed to find descriptor set layout binding for layout id "
            "%" PRIu64,
            descriptorSetSrcIter->second.layoutId
        );
        return;
    }

    auto srcBindingInfoIter = srcDescriptorSetLayoutInfoIter->second.bindings.find(srcBinding);
    if (srcBindingInfoIter == srcDescriptorSetLayoutInfoIter->second.bindings.end())
    {
        GFXRECON_SQLITE_LOG_WARNING_AT(
            this->block_index_,
            "Failed to copy descriptor set, failed to find descriptor set layout binding info for layout id "
            "%" PRIu64 " binding %u",
            descriptorSetSrcIter->second.layoutId,
            srcBinding
        );
        return;
    }

    const auto initialDstBindingInfoIter = dstBindingInfoIter;
    const auto initialSrcBindingInfoIter = srcBindingInfoIter;
    auto writeBinding = dstBinding;
    auto readBinding = srcBinding;
    auto dstElement = arrayElementDst;
    auto srcElement = arrayElementSrc;
    for (size_t i = 0; i < descriptorCount; ++i, ++dstElement, ++srcElement)
    {
        // check for rollover and layout binding info match
        // https://registry.khronos.org/vulkan/specs/latest/html/vkspec.html#descriptorsets-updates-consecutive
        while (dstElement >= dstBindingInfoIter->second.descriptorCount ||
               dstBindingInfoIter->second.descriptorType != initialDstBindingInfoIter->second.descriptorType ||
               dstBindingInfoIter->second.stageFlags != initialDstBindingInfoIter->second.stageFlags)
        {
            dstBindingInfoIter++;
            writeBinding++;
            dstElement = 0;
            if (dstBindingInfoIter == dstDescriptorSetLayoutInfoIter->second.bindings.end())
            {
                GFXRECON_SQLITE_LOG_WARNING_AT(
                    this->block_index_,
                    "Failed to fully copy descriptor set, failed to find descriptor set layout binding info for "
                    "layout id %" PRIu64 " binding %u",
                    descriptorSetDstIter->second.layoutId,
                    writeBinding
                );
                return;
            }
        }
        while (srcElement >= srcBindingInfoIter->second.descriptorCount ||
               srcBindingInfoIter->second.descriptorType != initialSrcBindingInfoIter->second.descriptorType ||
               srcBindingInfoIter->second.stageFlags != initialSrcBindingInfoIter->second.stageFlags)
        {
            srcBindingInfoIter++;
            readBinding++;
            srcElement = 0;
            if (srcBindingInfoIter == srcDescriptorSetLayoutInfoIter->second.bindings.end())
            {
                GFXRECON_SQLITE_LOG_WARNING_AT(
                    this->block_index_,
                    "Failed to fully copy descriptor set, failed to find descriptor set layout binding info for "
                    "layout id %" PRIu64 " binding %u",
                    descriptorSetSrcIter->second.layoutId,
                    readBinding
                );
                return;
            }
        }

        auto writeId = statements.InsertDescriptorSetWrite(
            descriptorSetDstIter->second.descriptorSetId,
            writeBinding,
            dstElement,
            initialSrcBindingInfoIter->second.descriptorType,
            this->block_index_
        );

        // we don't use the descriptor set copy src information in the
        // frontend UI so we don't need to store it

        if (initialDstBindingInfoIter->second.descriptorType == VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER ||
            initialDstBindingInfoIter->second.descriptorType == VK_DESCRIPTOR_TYPE_STORAGE_BUFFER ||
            initialDstBindingInfoIter->second.descriptorType == VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC ||
            initialDstBindingInfoIter->second.descriptorType == VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC)
        {
            statements.CopyDescriptorSetInfo(
                statements.descriptorSetCopyBufferInfoInsertStatement,
                descriptorSetSrcIter->second.descriptorSetId,
                readBinding,
                srcElement,
                writeId
            );
        }

        if (initialDstBindingInfoIter->second.descriptorType == VK_DESCRIPTOR_TYPE_SAMPLER ||
            initialDstBindingInfoIter->second.descriptorType == VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER ||
            initialDstBindingInfoIter->second.descriptorType == VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE ||
            initialDstBindingInfoIter->second.descriptorType == VK_DESCRIPTOR_TYPE_STORAGE_IMAGE ||
            initialDstBindingInfoIter->second.descriptorType == VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT)
        {
            statements.CopyDescriptorSetInfo(
                statements.descriptorSetCopyImageInfoInsertStatement,
                descriptorSetSrcIter->second.descriptorSetId,
                readBinding,
                srcElement,
                writeId
            );
        }

        if (initialDstBindingInfoIter->second.descriptorType == VK_DESCRIPTOR_TYPE_UNIFORM_TEXEL_BUFFER ||
            initialDstBindingInfoIter->second.descriptorType == VK_DESCRIPTOR_TYPE_STORAGE_TEXEL_BUFFER)
        {
            statements.CopyDescriptorSetInfo(
                statements.descriptorSetCopyTexelInfoInsertStatement,
                descriptorSetSrcIter->second.descriptorSetId,
                readBinding,
                srcElement,
                writeId
            );
        }

        if (initialDstBindingInfoIter->second.descriptorType == VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR)
        {
            statements.CopyDescriptorSetInfo(
                statements.descriptorSetCopyAccelerationInfoInsertStatement,
                descriptorSetSrcIter->second.descriptorSetId,
                readBinding,
                srcElement,
                writeId
            );
        }

        if (initialDstBindingInfoIter->second.descriptorType == VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_NV)
        {
            statements.CopyDescriptorSetInfo(
                statements.descriptorSetCopyAccelerationNvInfoInsertStatement,
                descriptorSetSrcIter->second.descriptorSetId,
                readBinding,
                srcElement,
                writeId
            );
        }
    }
}

void VulkanSqliteConsumerExt::Process_vkUpdateDescriptorSets(
    const ApiCallInfo& callInfo, args::UpdateDescriptorSets& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkUpdateDescriptorSets(callInfo, args);

    auto [descriptorWritesValid, descriptorWrites, descriptorWritesCount] = GetMetaStructArray(&args.pDescriptorWrites);
    if (descriptorWritesValid)
    {
        for (size_t i = 0; i < descriptorWritesCount; ++i)
        {
            WriteDescriptorSet(args.device, descriptorWrites[i]);
        }
    }

    auto [descriptorCopiesValid, descriptorCopies, descriptorCopiesCount] = GetMetaStructArray(&args.pDescriptorCopies);
    if (descriptorCopiesValid)
    {
        for (size_t i = 0; i < descriptorCopiesCount; ++i)
        {
            auto& descriptorCopy = descriptorCopies[i];
            CopyDescriptorSet(descriptorCopy);
        }
    }
}

void VulkanSqliteConsumerExt::WriteOrPushDescriptorSetWithTemplate(
    format::HandleId device,
    int64_t descriptorSetDst, // descriptor set ID for writes, descriptor set index for pushes
    std::optional<int64_t> commandBufferRecordingId,
    int64_t layoutId,
    format::HandleId descriptorUpdateTemplate,
    const DescriptorUpdateTemplateDecoder* pData,
    bool isPush,
    std::optional<int64_t> pushPipelineLayoutId
)
{
    auto descriptorUpdateTemplateIter =
        context.descriptorUpdateTemplateHandleToId.find(ToInt64(descriptorUpdateTemplate));
    if (descriptorUpdateTemplateIter == context.descriptorUpdateTemplateHandleToId.end())
    {
        GFXRECON_SQLITE_LOG_WARNING_AT(
            this->block_index_,
            "Failed to update descriptor set with template; no template found with handle %" PRIu64,
            descriptorUpdateTemplate
        );
        return;
    }
    int64_t descriptorUpdateTemplateId = descriptorUpdateTemplateIter->second;

    auto descriptorUpdateTemplateInfoIter = context.descriptorUpdateTemplateInfo.find(descriptorUpdateTemplateId);
    if (descriptorUpdateTemplateInfoIter == context.descriptorUpdateTemplateInfo.end())
    {
        GFXRECON_SQLITE_LOG_WARNING_AT(
            this->block_index_,
            "Failed to update descriptor set with template; no template found with id %" PRIi64,
            descriptorUpdateTemplateId
        );
        return;
    }

    const VkDescriptorUpdateTemplateCreateInfo* descriptorUpdateTemplateInfo =
        descriptorUpdateTemplateInfoIter->second.first;

    size_t imageInfoCount = 0;
    size_t bufferInfoCount = 0;
    size_t texelBufferViewCount = 0;
    size_t accelerationStructCount = 0;

    bool nullDescriptorEnabled = false;
    auto deviceId = context.GetDeviceId(device);
    if (deviceId.has_value())
    {
        nullDescriptorEnabled = context.IsDeviceFeatureEnabled(deviceId.value(), "nullDescriptor");
    }

    for (size_t entryIdx = 0; entryIdx < descriptorUpdateTemplateInfo->descriptorUpdateEntryCount; entryIdx++)
    {
        const auto& entry = descriptorUpdateTemplateInfo->pDescriptorUpdateEntries[entryIdx];

        auto descriptorSetLayoutInfoIter = context.descriptorSetLayoutToInfo.find(layoutId);
        if (descriptorSetLayoutInfoIter == context.descriptorSetLayoutToInfo.end())
        {
            GFXRECON_SQLITE_LOG_WARNING_AT(
                this->block_index_,
                "Failed to write descriptor set, failed to find descriptor set layout binding for layout id "
                "%" PRIu64,
                layoutId
            );
            return;
        }

        auto bindingInfoIter = descriptorSetLayoutInfoIter->second.bindings.find(entry.dstBinding);
        if (bindingInfoIter == descriptorSetLayoutInfoIter->second.bindings.end())
        {
            GFXRECON_SQLITE_LOG_WARNING_AT(
                this->block_index_,
                "Failed to write descriptor set, failed to find descriptor set layout binding info for layout id "
                "%" PRIu64 " binding %u",
                layoutId,
                entry.dstBinding
            );
            return;
        }
        const auto initialBindingInfoIter = bindingInfoIter;

        auto binding = entry.dstBinding;
        auto element = entry.dstArrayElement;
        for (size_t i = 0; i < entry.descriptorCount; ++i, ++element)
        {
            // check for rollover and layout binding info match
            // https://registry.khronos.org/vulkan/specs/latest/html/vkspec.html#descriptorsets-updates-consecutive
            while (element >= bindingInfoIter->second.descriptorCount ||
                   bindingInfoIter->second.descriptorType != initialBindingInfoIter->second.descriptorType ||
                   bindingInfoIter->second.stageFlags != initialBindingInfoIter->second.stageFlags)
            {
                bindingInfoIter++;
                binding++;
                element = 0;
                if (bindingInfoIter == descriptorSetLayoutInfoIter->second.bindings.end())
                {
                    GFXRECON_SQLITE_LOG_WARNING_AT(
                        this->block_index_,
                        "Failed to fully write descriptor set, failed to find descriptor set layout binding info for "
                        "layout id %" PRIu64 " binding %u",
                        layoutId,
                        binding
                    );
                    return;
                }
            }

            int64_t writeId;
            if (!isPush)
            {
                writeId = statements.InsertDescriptorSetWrite(
                    descriptorSetDst, binding, element, entry.descriptorType, this->block_index_
                );
            }
            else
            {
                writeId = statements.InsertStateDescriptorSetPush(
                    this->block_index_,
                    *commandBufferRecordingId,
                    static_cast<uint32_t>(descriptorSetDst),
                    binding,
                    element,
                    entry.descriptorType,
                    StageFlagsForBindPoint(descriptorUpdateTemplateInfo->pipelineBindPoint),
                    *pushPipelineLayoutId
                );
            }

            if (entry.descriptorType == VK_DESCRIPTOR_TYPE_SAMPLER ||
                entry.descriptorType == VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER ||
                entry.descriptorType == VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE ||
                entry.descriptorType == VK_DESCRIPTOR_TYPE_STORAGE_IMAGE ||
                entry.descriptorType == VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT)
            {
                if (imageInfoCount < pData->GetImageInfoCount())
                {
                    auto& imageInfo = pData->GetImageInfoMetaStructPointer()[imageInfoCount];
                    std::optional<int64_t> samplerId = std::nullopt;
                    if (entry.descriptorType == VK_DESCRIPTOR_TYPE_SAMPLER ||
                        entry.descriptorType == VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER)
                    {
                        // value is only read if its a sampler type
                        // otherwise values can be invalid and out of range by default
                        // https://registry.khronos.org/vulkan/specs/latest/man/html/VkWriteDescriptorSet.html#VUID-VkWriteDescriptorSet-descriptorType-00325
                        if (imageInfo.sampler != format::kNullHandleId || !nullDescriptorEnabled)
                        {
                            samplerId = context.GetSamplerId(imageInfo.sampler, true);
                        }
                    }

                    std::optional<int64_t> imageViewId = std::nullopt;
                    if (entry.descriptorType == VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER ||
                        entry.descriptorType == VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE ||
                        entry.descriptorType == VK_DESCRIPTOR_TYPE_STORAGE_IMAGE ||
                        entry.descriptorType == VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT)
                    {
                        // https://registry.khronos.org/vulkan/specs/latest/man/html/VkWriteDescriptorSet.html#VUID-VkWriteDescriptorSet-descriptorType-02996
                        // https://registry.khronos.org/vulkan/specs/latest/man/html/VkWriteDescriptorSet.html#VUID-VkWriteDescriptorSet-descriptorType-07683
                        if (imageInfo.imageView != format::kNullHandleId || !nullDescriptorEnabled)
                        {
                            imageViewId = context.GetImageViewId(imageInfo.imageView, true);
                        }
                    }

                    statements.InsertDescriptorSetWriteImageInfo(
                        writeId, samplerId, imageViewId, imageInfo.decoded_value->imageLayout, isPush
                    );
                }
                imageInfoCount++;
            }

            if (entry.descriptorType == VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER ||
                entry.descriptorType == VK_DESCRIPTOR_TYPE_STORAGE_BUFFER ||
                entry.descriptorType == VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC ||
                entry.descriptorType == VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC)
            {
                if (bufferInfoCount < pData->GetBufferInfoCount())
                {
                    auto& bufferInfo = pData->GetBufferInfoMetaStructPointer()[bufferInfoCount];
                    std::optional<int64_t> bufferId = std::nullopt;
                    if (bufferInfo.buffer != format::kNullHandleId || !nullDescriptorEnabled)
                    {
                        bufferId = context.GetBufferId(bufferInfo.buffer, true);
                    }

                    statements.InsertDescriptorSetWriteBufferInfo(
                        writeId, bufferId, bufferInfo.decoded_value->offset, bufferInfo.decoded_value->range, isPush
                    );
                }
                bufferInfoCount++;
            }

            if (entry.descriptorType == VK_DESCRIPTOR_TYPE_UNIFORM_TEXEL_BUFFER ||
                entry.descriptorType == VK_DESCRIPTOR_TYPE_STORAGE_TEXEL_BUFFER)
            {
                if (texelBufferViewCount < pData->GetTexelBufferViewCount())
                {
                    auto texelBuffer = pData->GetTexelBufferViewHandleIdsPointer()[texelBufferViewCount];
                    std::optional<int64_t> bufferViewId = std::nullopt;
                    if (texelBuffer != format::kNullHandleId || !nullDescriptorEnabled)
                    {
                        bufferViewId = context.GetBufferViewId(texelBuffer, true);
                    }

                    statements.InsertDescriptorSetWriteTexelInfo(writeId, bufferViewId, isPush);
                }
                texelBufferViewCount++;
            }

            if (entry.descriptorType == VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR)
            {
                if (accelerationStructCount < pData->GetAccelerationStructureKHRCount())
                {
                    auto accelerationStructure =
                        pData->GetAccelerationStructureKHRHandleIdsPointer()[accelerationStructCount];
                    std::optional<int64_t> accelerationStructureId =
                        context.GetAccelerationStructureId(accelerationStructure, true);
                    statements.InsertDescriptorSetWriteAccelerationInfo(writeId, accelerationStructureId, isPush);
                }
                accelerationStructCount++;
            }

            if (entry.descriptorType == VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_NV)
            {
                // TODO verify this and add reference link
                GFXRECON_SQLITE_LOG_WARNING_AT(
                    this->block_index_,
                    "VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_NV with descriptor update templates is not supported by "
                    "GFXR; ignoring"
                );
            }
        }
    }

    // We should have read everything from the template.
    if (imageInfoCount != pData->GetImageInfoCount())
    {
        GFXRECON_SQLITE_LOG_WARNING_AT(
            this->block_index_,
            "Descriptor update had %" PRIu64 " image infos while template had %" PRIu64,
            imageInfoCount,
            pData->GetImageInfoCount()
        );
    }
    if (bufferInfoCount != pData->GetBufferInfoCount())
    {
        GFXRECON_SQLITE_LOG_WARNING_AT(
            this->block_index_,
            "Descriptor update had %" PRIu64 " buffer infos while template had %" PRIu64,
            bufferInfoCount,
            pData->GetBufferInfoCount()
        );
    }
    if (texelBufferViewCount != pData->GetTexelBufferViewCount())
    {
        GFXRECON_SQLITE_LOG_WARNING_AT(
            this->block_index_,
            "Descriptor update had %" PRIu64 " texel buffer views while template had %" PRIu64,
            texelBufferViewCount,
            pData->GetTexelBufferViewCount()
        );
    }
    if (accelerationStructCount != pData->GetAccelerationStructureKHRCount())
    {
        GFXRECON_SQLITE_LOG_WARNING_AT(
            this->block_index_,
            "Descriptor update had %" PRIu64 " acceleration structures while template had %" PRIu64,
            accelerationStructCount,
            pData->GetAccelerationStructureKHRCount()
        );
    }
}

void VulkanSqliteConsumerExt::WriteDescriptorSetWithTemplate(
    format::HandleId device,
    format::HandleId descriptorSet,
    format::HandleId descriptorUpdateTemplate,
    const DescriptorUpdateTemplateDecoder* pData
)
{
    auto descriptorSetDstIter = context.descriptorSetHandleToInfo.find(ToInt64(descriptorSet));
    if (descriptorSetDstIter == context.descriptorSetHandleToInfo.end())
    {
        GFXRECON_SQLITE_LOG_WARNING_AT(
            this->block_index_,
            "Failed to update descriptor set with template; no descriptor set found with handle %" PRIu64,
            descriptorSet
        );
        return;
    }

    WriteOrPushDescriptorSetWithTemplate(
        device,
        descriptorSetDstIter->second.descriptorSetId,
        std::nullopt,
        descriptorSetDstIter->second.layoutId,
        descriptorUpdateTemplate,
        pData,
        false
    );
}

void VulkanSqliteConsumerExt::Process_vkUpdateDescriptorSetWithTemplate(
    const ApiCallInfo& callInfo, args::UpdateDescriptorSetWithTemplate& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkUpdateDescriptorSetWithTemplate(callInfo, args);

    WriteDescriptorSetWithTemplate(args.device, args.descriptorSet, args.descriptorUpdateTemplate, &args.pData);
}

void VulkanSqliteConsumerExt::Process_vkUpdateDescriptorSetWithTemplateKHR(
    const ApiCallInfo& callInfo, args::UpdateDescriptorSetWithTemplateKHR& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkUpdateDescriptorSetWithTemplateKHR(callInfo, args);

    WriteDescriptorSetWithTemplate(args.device, args.descriptorSet, args.descriptorUpdateTemplate, &args.pData);
}

void VulkanSqliteConsumerExt::PushDescriptorSet(
    format::HandleId commandBuffer,
    std::optional<VkPipelineBindPoint> bindPoint,
    std::optional<VkShaderStageFlags> stageFlags,
    format::HandleId pipelineLayout,
    uint32_t set,
    uint32_t descriptorWriteCount,
    StructPointerDecoder<Decoded_VkWriteDescriptorSet>* pDescriptorWrites
)
{
    auto commandBufferRecordingIter = context.commandBufferHandleToRecordingId.find(ToInt64(commandBuffer));
    if (commandBufferRecordingIter == context.commandBufferHandleToRecordingId.end())
    {
        GFXRECON_SQLITE_LOG_WARNING_AT(
            this->block_index_,
            "Failed to push descriptor sets, failed to find command buffer recording for command buffer with handle "
            "%" PRIi64,
            commandBuffer
        );
        return;
    }
    auto pipelineLayoutIter = context.pipelineLayoutHandleToId.find(ToInt64(pipelineLayout));
    if (pipelineLayoutIter == context.pipelineLayoutHandleToId.end())
    {
        GFXRECON_SQLITE_LOG_WARNING_AT(
            this->block_index_,
            "Failed to push descriptor sets, failed to find pipeline layout with handle %" PRIi64,
            pipelineLayout
        );
        return;
    }
    auto pipelineLayoutSetsIter = context.pipelineLayoutSetIndexToLayoutId.find(pipelineLayoutIter->second);
    if (pipelineLayoutSetsIter == context.pipelineLayoutSetIndexToLayoutId.end())
    {
        GFXRECON_SQLITE_LOG_WARNING_AT(
            this->block_index_,
            "Failed to push descriptor sets, failed to find pipeline layout with handle %" PRIi64 " / ID %" PRIi64,
            pipelineLayout,
            pipelineLayoutIter->second
        );
        return;
    }

    auto descriptorSetLayoutIter = pipelineLayoutSetsIter->second.find(set);
    if (descriptorSetLayoutIter == pipelineLayoutSetsIter->second.end())
    {
        GFXRECON_SQLITE_LOG_WARNING_AT(
            this->block_index_,
            "Failed to push descriptor sets, pipeline layout with handle %" PRIi64 " / ID %" PRIi64
            " does not have a set with index %u",
            pipelineLayout,
            pipelineLayoutIter->second,
            set
        );
        return;
    }

    auto descriptorSetLayoutInfoIter = context.descriptorSetLayoutToInfo.find(descriptorSetLayoutIter->second);
    if (descriptorSetLayoutInfoIter == context.descriptorSetLayoutToInfo.end())
    {
        GFXRECON_SQLITE_LOG_WARNING_AT(
            this->block_index_,
            "While pushing descriptor sets, pipeline layout with handle %" PRIi64 " / ID %" PRIi64 " set index %" PRIi64
            " references descriptor set layout ID %" PRIi64 " which does not exist",
            pipelineLayout,
            pipelineLayoutIter->second,
            set,
            descriptorSetLayoutIter->second
        );
        return;
    }
    if (!(descriptorSetLayoutInfoIter->second.flags & VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT))
    {
        GFXRECON_SQLITE_LOG_WARNING_AT(
            this->block_index_,
            "Descriptor push with pipeline layout with handle %" PRIi64 " / ID %" PRIi64
            " and set with index %u refers to pipeline layout %" PRIi64 " which does not have the push descriptor flag",
            pipelineLayout,
            pipelineLayoutIter->second,
            set,
            descriptorSetLayoutIter->second
        );
    }

    auto deviceHandle = context.GetDeviceFromCommandBuffer(commandBuffer);

    VkShaderStageFlags resolvedStageFlags = 0;
    if (stageFlags.has_value())
    {
        resolvedStageFlags = *stageFlags;
    }
    else if (bindPoint.has_value())
    {
        resolvedStageFlags = StageFlagsForBindPoint(*bindPoint);
    }
    else
    {
        GFXRECON_SQLITE_LOG_WARNING_AT(
            this->block_index_,
            "Failed to determine descriptor set push stage flags, neither a pipeline bind point nor stage flags "
            "were provided"
        );
    }

    auto [descriptorWritesValid, descriptorWrites, descriptorWritesCount] = GetMetaStructArray(pDescriptorWrites);
    if (descriptorWritesValid)
    {
        for (size_t i = 0; i < descriptorWritesCount; ++i)
        {
            WriteOrPushDescriptorSet(
                deviceHandle,
                descriptorWrites[i],
                set,
                commandBufferRecordingIter->second,
                descriptorSetLayoutIter->second,
                true,
                resolvedStageFlags,
                pipelineLayoutIter->second
            );
        }
    }
}

void VulkanSqliteConsumerExt::Process_vkCmdPushDescriptorSet(
    const ApiCallInfo& callInfo, args::CmdPushDescriptorSet& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdPushDescriptorSet(callInfo, args);

    PushDescriptorSet(
        args.commandBuffer,
        args.pipelineBindPoint,
        std::nullopt,
        args.layout,
        args.set,
        args.descriptorWriteCount,
        &args.pDescriptorWrites
    );
}

void VulkanSqliteConsumerExt::Process_vkCmdPushDescriptorSetKHR(
    const ApiCallInfo& callInfo, args::CmdPushDescriptorSetKHR& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdPushDescriptorSetKHR(callInfo, args);

    PushDescriptorSet(
        args.commandBuffer,
        args.pipelineBindPoint,
        std::nullopt,
        args.layout,
        args.set,
        args.descriptorWriteCount,
        &args.pDescriptorWrites
    );
}

void VulkanSqliteConsumerExt::Process_vkCmdPushDescriptorSet2(
    const ApiCallInfo& callInfo, args::CmdPushDescriptorSet2& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdPushDescriptorSet2(callInfo, args);

    auto [pushDescriptorSetInfoValid, pushDescriptorSetInfo] = GetMetaStructPointer(&args.pPushDescriptorSetInfo);
    if (!pushDescriptorSetInfoValid)
    {
        LOG_CMD_WARNING("Failed to push descriptor sets, invalid pPushDescriptorSetInfo struct");
        return;
    }

    // layout can be null with dynamicPipelineLayout, in which case VkPipelineLayoutCreateInfo is chained
    LogUnsupportedPNext(pushDescriptorSetInfo->pNext);

    PushDescriptorSet(
        args.commandBuffer,
        std::nullopt,
        pushDescriptorSetInfo->decoded_value->stageFlags,
        pushDescriptorSetInfo->layout,
        pushDescriptorSetInfo->decoded_value->set,
        pushDescriptorSetInfo->decoded_value->descriptorWriteCount,
        pushDescriptorSetInfo->pDescriptorWrites
    );
}

void VulkanSqliteConsumerExt::Process_vkCmdPushDescriptorSet2KHR(
    const ApiCallInfo& callInfo, args::CmdPushDescriptorSet2KHR& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdPushDescriptorSet2KHR(callInfo, args);

    auto [pushDescriptorSetInfoValid, pushDescriptorSetInfo] = GetMetaStructPointer(&args.pPushDescriptorSetInfo);
    if (!pushDescriptorSetInfoValid)
    {
        LOG_CMD_WARNING("Failed to push descriptor sets, invalid pPushDescriptorSetInfo struct");
        return;
    }

    // layout can be null with dynamicPipelineLayout, in which case VkPipelineLayoutCreateInfo is chained
    LogUnsupportedPNext(pushDescriptorSetInfo->pNext);

    PushDescriptorSet(
        args.commandBuffer,
        std::nullopt,
        pushDescriptorSetInfo->decoded_value->stageFlags,
        pushDescriptorSetInfo->layout,
        pushDescriptorSetInfo->decoded_value->set,
        pushDescriptorSetInfo->decoded_value->descriptorWriteCount,
        pushDescriptorSetInfo->pDescriptorWrites
    );
}

void VulkanSqliteConsumerExt::PushDescriptorSetWithTemplate(
    format::HandleId commandBuffer,
    format::HandleId descriptorUpdateTemplate,
    format::HandleId pipelineLayout,
    uint32_t set,
    const DescriptorUpdateTemplateDecoder* pData
)
{
    auto commandBufferRecordingIter = context.commandBufferHandleToRecordingId.find(ToInt64(commandBuffer));
    if (commandBufferRecordingIter == context.commandBufferHandleToRecordingId.end())
    {
        GFXRECON_SQLITE_LOG_WARNING_AT(
            this->block_index_,
            "Failed to push descriptor sets, failed to find command buffer recording for command buffer with handle "
            "%" PRIi64,
            commandBuffer
        );
        return;
    }
    auto pipelineLayoutIter = context.pipelineLayoutHandleToId.find(ToInt64(pipelineLayout));
    if (pipelineLayoutIter == context.pipelineLayoutHandleToId.end())
    {
        GFXRECON_SQLITE_LOG_WARNING_AT(
            this->block_index_,
            "Failed to push descriptor sets, failed to find pipeline layout with handle %" PRIi64,
            pipelineLayout
        );
        return;
    }
    auto pipelineLayoutSetsIter = context.pipelineLayoutSetIndexToLayoutId.find(pipelineLayoutIter->second);
    if (pipelineLayoutSetsIter == context.pipelineLayoutSetIndexToLayoutId.end())
    {
        GFXRECON_SQLITE_LOG_WARNING_AT(
            this->block_index_,
            "Failed to push descriptor sets, failed to find pipeline layout with handle %" PRIi64 " / ID %" PRIi64,
            pipelineLayout,
            pipelineLayoutIter->second
        );
        return;
    }

    auto descriptorSetLayoutIter = pipelineLayoutSetsIter->second.find(set);
    if (descriptorSetLayoutIter == pipelineLayoutSetsIter->second.end())
    {
        GFXRECON_SQLITE_LOG_WARNING_AT(
            this->block_index_,
            "Failed to push descriptor sets, pipeline layout with handle %" PRIi64 " / ID %" PRIi64
            " does not have a set with index %u",
            pipelineLayout,
            pipelineLayoutIter->second,
            set
        );
        return;
    }

    auto descriptorSetLayoutInfoIter = context.descriptorSetLayoutToInfo.find(descriptorSetLayoutIter->second);
    if (descriptorSetLayoutInfoIter == context.descriptorSetLayoutToInfo.end())
    {
        GFXRECON_SQLITE_LOG_WARNING_AT(
            this->block_index_,
            "While pushing descriptor sets, pipeline layout with handle %" PRIi64 " / ID %" PRIi64 " set index %" PRIi64
            " references descriptor set layout ID %" PRIi64 " which does not exist",
            pipelineLayout,
            pipelineLayoutIter->second,
            set,
            descriptorSetLayoutIter->second
        );
        return;
    }
    if (!(descriptorSetLayoutInfoIter->second.flags & VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT))
    {
        GFXRECON_SQLITE_LOG_WARNING_AT(
            this->block_index_,
            "Descriptor push with pipeline layout with handle %" PRIi64 " / ID %" PRIi64
            " and set with index %u refers to pipeline layout %" PRIi64 " which does not have the push descriptor flag",
            pipelineLayout,
            pipelineLayoutIter->second,
            set,
            descriptorSetLayoutIter->second
        );
    }

    auto deviceHandle = context.GetDeviceFromCommandBuffer(commandBuffer);

    WriteOrPushDescriptorSetWithTemplate(
        deviceHandle,
        set,
        commandBufferRecordingIter->second,
        descriptorSetLayoutIter->second,
        descriptorUpdateTemplate,
        pData,
        true,
        pipelineLayoutIter->second
    );
}

void VulkanSqliteConsumerExt::Process_vkCmdPushDescriptorSetWithTemplate(
    const ApiCallInfo& callInfo, args::CmdPushDescriptorSetWithTemplate& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdPushDescriptorSetWithTemplate(callInfo, args);

    PushDescriptorSetWithTemplate(
        args.commandBuffer, args.descriptorUpdateTemplate, args.layout, args.set, &args.pData
    );
}

void VulkanSqliteConsumerExt::Process_vkCmdPushDescriptorSetWithTemplateKHR(
    const ApiCallInfo& callInfo, args::CmdPushDescriptorSetWithTemplateKHR& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdPushDescriptorSetWithTemplateKHR(callInfo, args);

    PushDescriptorSetWithTemplate(
        args.commandBuffer, args.descriptorUpdateTemplate, args.layout, args.set, &args.pData
    );
}

void VulkanSqliteConsumerExt::PushDescriptorSetWithTemplate2(
    format::HandleId commandBuffer,
    StructPointerDecoder<Decoded_VkPushDescriptorSetWithTemplateInfo>* pPushDescriptorSetWithTemplateInfo
)
{
    auto [pushDescriptorSetWithTemplateInfoValid, pushDescriptorSetWithTemplateInfo] =
        GetMetaStructPointer(pPushDescriptorSetWithTemplateInfo);
    if (!pushDescriptorSetWithTemplateInfo)
    {
        GFXRECON_SQLITE_LOG_WARNING_AT(
            this->block_index_, "Failed to push descriptor sets, invalid pPushDescriptorSetWithTemplateInfo struct"
        );
        return;
    }

    // layout can be null with dynamicPipelineLayout, in which case VkPipelineLayoutCreateInfo is chained
    LogUnsupportedPNext(pushDescriptorSetWithTemplateInfo->pNext);

    PushDescriptorSetWithTemplate(
        commandBuffer,
        pushDescriptorSetWithTemplateInfo->descriptorUpdateTemplate,
        pushDescriptorSetWithTemplateInfo->layout,
        pushDescriptorSetWithTemplateInfo->decoded_value->set,
        &pushDescriptorSetWithTemplateInfo->pData
    );
}

void VulkanSqliteConsumerExt::Process_vkCmdPushDescriptorSetWithTemplate2(
    const ApiCallInfo& callInfo, args::CmdPushDescriptorSetWithTemplate2& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdPushDescriptorSetWithTemplate2(callInfo, args);

    PushDescriptorSetWithTemplate2(args.commandBuffer, &args.pPushDescriptorSetWithTemplateInfo);
}

void VulkanSqliteConsumerExt::Process_vkCmdPushDescriptorSetWithTemplate2KHR(
    const ApiCallInfo& callInfo, args::CmdPushDescriptorSetWithTemplate2KHR& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdPushDescriptorSetWithTemplate2KHR(callInfo, args);

    PushDescriptorSetWithTemplate2(args.commandBuffer, &args.pPushDescriptorSetWithTemplateInfo);
}

void VulkanSqliteConsumerExt::Process_vkCreateBuffer(const ApiCallInfo& callInfo, args::CreateBuffer& args)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCreateBuffer(callInfo, args);

    auto [bufferValid, buffer] = GetHandle(&args.pBuffer);
    if (!bufferValid)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to create buffer, invalid pBuffer handle");
        }
        return;
    }

    auto [createInfoValid, createInfo] = GetMetaStructPointer(&args.pCreateInfo);
    if (!createInfoValid)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to create buffer, invalid pCreateInfo struct");
        }
        return;
    }

    auto& ci = *createInfo->decoded_value;

    std::optional<int64_t> usage2 = std::nullopt;

    auto pnext = createInfo->pNext;
    while (pnext != nullptr)
    {
        auto header = reinterpret_cast<const VulkanMetaStructHeader*>(pnext->GetMetaStructPointer());
        if (*header->sType == gfxrecon::util::GetSType<VkBufferUsageFlags2CreateInfoKHR>())
        {
            const auto* pBufferUsageFlags2CreateInfo =
                reinterpret_cast<const Decoded_VkBufferUsageFlags2CreateInfoKHR*>(header);
            usage2 = pBufferUsageFlags2CreateInfo->decoded_value->usage;
        }
        else
        {
            auto [warningIter, inserted] = context.pNextWarnings.insert(*header->sType);
            if (inserted)
            {
                LOG_CMD_WARNING(
                    "Unsupported pNext structure VkStructureType %d (%s)",
                    *header->sType,
                    gfxrecon::util::ToString(*header->sType, gfxrecon::util::kToString_Unformatted, 0, 0).c_str()
                );
            }
        }

        pnext = header->pNext;
    }

    statements.InsertBuffer(
        buffer, args.device, ci.flags, ci.size, ci.usage, usage2, ci.sharingMode, this->block_index_
    );
}

void VulkanSqliteConsumerExt::Process_vkDestroyBuffer(const ApiCallInfo& callInfo, args::DestroyBuffer& args)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkDestroyBuffer(callInfo, args);

    if (auto id = context.ExtractId(args.buffer, context.bufferHandleToId, "buffer", this->block_index_))
    {
        statements.DestroyObject(statements.destroyBufferUpdateStatement, this->block_index_, *id);
    }
}

void VulkanSqliteConsumerExt::Process_vkCreateBufferView(const ApiCallInfo& callInfo, args::CreateBufferView& args)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCreateBufferView(callInfo, args);

    auto [viewValid, view] = GetHandle(&args.pView);
    if (!viewValid)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to create buffer view, invalid pView handle");
        }
        return;
    }

    auto [createInfoValid, createInfo] = GetMetaStructPointer(&args.pCreateInfo);
    if (!createInfoValid)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to create buffer view, invalid pCreateInfo");
        }
        return;
    }

    LogUnsupportedPNext(createInfo->pNext);

    auto buffer = createInfo->buffer;
    auto bufferId = context.GetBufferId(buffer);
    auto& ci = *createInfo->decoded_value;

    statements.InsertBufferView(
        view, args.device, bufferId, ci.format, ci.offset, static_cast<int64_t>(ci.range), this->block_index_
    );
}

void VulkanSqliteConsumerExt::Process_vkDestroyBufferView(const ApiCallInfo& callInfo, args::DestroyBufferView& args)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkDestroyBufferView(callInfo, args);

    if (auto id = context.ExtractId(args.bufferView, context.bufferViewHandleToId, "bufferView", this->block_index_))
    {
        statements.DestroyObject(statements.destroyBufferViewUpdateStatement, this->block_index_, *id);
    }
}

void VulkanSqliteConsumerExt::Process_vkCreateImage(const ApiCallInfo& callInfo, args::CreateImage& args)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCreateImage(callInfo, args);

    auto [imageValid, image] = GetHandle(&args.pImage);
    if (!imageValid)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to create image, invalid pImage handle");
        }
        return;
    }

    auto [createInfoValid, createInfo] = GetMetaStructPointer(&args.pCreateInfo);
    if (!createInfoValid)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to create image, invalid pCreateInfo");
        }
        return;
    }

    std::optional<int64_t> externalFormat = std::nullopt;
    std::optional<int64_t> externalMemoryHandleTypes = std::nullopt;

    bool viewFormatsValid = false;
    const VkFormat* viewFormats = nullptr;
    uint64_t viewFormatsCount = 0;

    auto pnext = createInfo->pNext;
    while (pnext != nullptr)
    {
        auto header = reinterpret_cast<const VulkanMetaStructHeader*>(pnext->GetMetaStructPointer());
        if (*header->sType == gfxrecon::util::GetSType<VkExternalFormatANDROID>())
        {
            const auto* pExternalFormat = reinterpret_cast<const Decoded_VkExternalFormatANDROID*>(header);
            if (pExternalFormat->decoded_value->externalFormat != 0)
            {
                externalFormat = static_cast<int64_t>(pExternalFormat->decoded_value->externalFormat);
            }
        }
        else if (*header->sType == gfxrecon::util::GetSType<VkImageFormatListCreateInfo>())
        {
            const auto* pImageFormatList = reinterpret_cast<const Decoded_VkImageFormatListCreateInfo*>(header);
            std::tie(viewFormatsValid, viewFormats, viewFormatsCount) =
                GetPointerArray(&pImageFormatList->pViewFormats);
        }
        else if (*header->sType == gfxrecon::util::GetSType<VkExternalMemoryImageCreateInfo>())
        {
            const auto* pExternalMemory = reinterpret_cast<const Decoded_VkExternalMemoryImageCreateInfo*>(header);
            externalMemoryHandleTypes = static_cast<int64_t>(pExternalMemory->decoded_value->handleTypes);
        }
        else
        {
            LogUnsupportedPNext(*header->sType);
        }

        pnext = header->pNext;
    }

    auto& ci = *createInfo->decoded_value;
    statements.InsertImage(
        image,
        args.device,
        ci.flags,
        ci.imageType,
        ci.format,
        ci.extent,
        ci.mipLevels,
        ci.arrayLayers,
        ci.samples,
        ci.tiling,
        ci.usage,
        ci.sharingMode,
        ci.initialLayout,
        externalFormat,
        externalMemoryHandleTypes,
        this->block_index_
    );

    if (viewFormatsValid)
    {
        if (auto imageId = context.GetImageId(image))
        {
            for (size_t i = 0; i < viewFormatsCount; ++i)
            {
                statements.InsertImageViewFormat(*imageId, static_cast<int64_t>(viewFormats[i]));
            }
        }
    }
}

void VulkanSqliteConsumerExt::Process_vkDestroyImage(const ApiCallInfo& callInfo, args::DestroyImage& args)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkDestroyImage(callInfo, args);

    if (auto id = context.ExtractId(args.image, context.imageHandleToId, "image", this->block_index_))
    {
        statements.DestroyObject(statements.destroyImageUpdateStatement, this->block_index_, *id);
    }
}

void VulkanSqliteConsumerExt::Process_vkCreateImageView(const ApiCallInfo& callInfo, args::CreateImageView& args)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCreateImageView(callInfo, args);

    auto [viewValid, view] = GetHandle(&args.pView);
    if (!viewValid)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to create image view, invalid pView handle");
        }
        return;
    }

    auto [createInfoValid, createInfo] = GetMetaStructPointer(&args.pCreateInfo);
    if (!createInfoValid)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to create image view, invalid pCreateInfo");
        }
        return;
    }

    // The image view's usage is normally inherited from the parent image, but a VkImageViewUsageCreateInfo in the
    // pNext chain can override it with a (typically narrower) subset. Leave the column NULL when absent so the UI
    // reflects "inherited from image" rather than a misleading explicit value.
    std::optional<int64_t> usage = std::nullopt;
    std::optional<int64_t> samplerYcbcrConversionId = std::nullopt;
    std::optional<int64_t> astcDecodeMode = std::nullopt;

    auto pnext = createInfo->pNext;
    while (pnext != nullptr)
    {
        auto header = reinterpret_cast<const VulkanMetaStructHeader*>(pnext->GetMetaStructPointer());
        if (*header->sType == gfxrecon::util::GetSType<VkImageViewUsageCreateInfo>())
        {
            const auto* pUsage = reinterpret_cast<const Decoded_VkImageViewUsageCreateInfo*>(header);
            usage = static_cast<int64_t>(pUsage->decoded_value->usage);
        }
        else if (*header->sType == gfxrecon::util::GetSType<VkSamplerYcbcrConversionInfo>())
        {
            const auto* pYcbcrInfo = reinterpret_cast<const Decoded_VkSamplerYcbcrConversionInfo*>(header);
            samplerYcbcrConversionId = context.GetSamplerYcbcrConversionId(pYcbcrInfo->conversion);
        }
        else if (*header->sType == gfxrecon::util::GetSType<VkImageViewASTCDecodeModeEXT>())
        {
            const auto* pAstcDecodeMode = reinterpret_cast<const Decoded_VkImageViewASTCDecodeModeEXT*>(header);
            astcDecodeMode = static_cast<int64_t>(pAstcDecodeMode->decoded_value->decodeMode);
        }
        else
        {
            LogUnsupportedPNext(*header->sType);
        }
        pnext = header->pNext;
    }

    auto& ci = *createInfo->decoded_value;
    auto imageId = context.GetImageId(createInfo->image);

    statements.InsertImageView(
        view,
        args.device,
        ci.flags,
        imageId,
        ci.viewType,
        ci.format,
        ci.components,
        ci.subresourceRange,
        usage,
        samplerYcbcrConversionId,
        astcDecodeMode,
        this->block_index_
    );
}

void VulkanSqliteConsumerExt::Process_vkDestroyImageView(const ApiCallInfo& callInfo, args::DestroyImageView& args)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkDestroyImageView(callInfo, args);

    if (auto id = context.ExtractId(args.imageView, context.imageViewHandleToId, "imageView", this->block_index_))
    {
        statements.DestroyObject(statements.destroyImageViewUpdateStatement, this->block_index_, *id);
    }
}

void VulkanSqliteConsumerExt::Process_vkCreateSampler(const ApiCallInfo& callInfo, args::CreateSampler& args)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCreateSampler(callInfo, args);

    auto [samplerValid, sampler] = GetHandle(&args.pSampler);
    if (!samplerValid)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to create sampler, invalid pSampler handle");
        }
        return;
    }

    auto [createInfoValid, createInfo] = GetMetaStructPointer(&args.pCreateInfo);
    if (!createInfoValid)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to create sampler, invalid pCreateInfo");
        }
        return;
    }

    std::optional<int64_t> samplerYcbcrConversionId = std::nullopt;

    auto pnext = createInfo->pNext;
    while (pnext != nullptr)
    {
        auto header = reinterpret_cast<const VulkanMetaStructHeader*>(pnext->GetMetaStructPointer());
        if (*header->sType == gfxrecon::util::GetSType<VkSamplerYcbcrConversionInfo>())
        {
            const auto* pYcbcrInfo = reinterpret_cast<const Decoded_VkSamplerYcbcrConversionInfo*>(header);
            samplerYcbcrConversionId = context.GetSamplerYcbcrConversionId(pYcbcrInfo->conversion);
        }
        else
        {
            LogUnsupportedPNext(*header->sType);
        }
        pnext = header->pNext;
    }

    auto& ci = *createInfo->decoded_value;

    // Allowed to be garbage when compareEnable is false:
    // https://registry.khronos.org/vulkan/specs/latest/man/html/VkSamplerCreateInfo.html#VUID-VkSamplerCreateInfo-compareEnable-01080
    auto compareOp = ci.compareEnable ? std::make_optional<int64_t>(ci.compareOp) : std::nullopt;
    // Allowed to be garbage if VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER not used:
    // https://registry.khronos.org/vulkan/specs/latest/man/html/VkSamplerCreateInfo.html#VUID-VkSamplerCreateInfo-addressModeU-01078
    auto borderColor = (ci.addressModeU == VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER ||
                        ci.addressModeV == VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER ||
                        ci.addressModeW == VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER)
        ? std::make_optional<int64_t>(ci.borderColor)
        : std::nullopt;

    statements.InsertSampler(
        sampler,
        args.device,
        ci.flags,
        ci.magFilter,
        ci.minFilter,
        ci.mipmapMode,
        ci.addressModeU,
        ci.addressModeV,
        ci.addressModeW,
        ci.mipLodBias,
        ci.anisotropyEnable,
        ci.maxAnisotropy,
        ci.compareEnable,
        compareOp,
        ci.minLod,
        ci.maxLod,
        borderColor,
        ci.unnormalizedCoordinates,
        samplerYcbcrConversionId,
        this->block_index_
    );
}

void VulkanSqliteConsumerExt::Process_vkDestroySampler(const ApiCallInfo& callInfo, args::DestroySampler& args)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkDestroySampler(callInfo, args);

    if (auto id = context.ExtractId(args.sampler, context.samplerHandleToId, "sampler", this->block_index_))
    {
        statements.DestroyObject(statements.destroySamplerUpdateStatement, this->block_index_, *id);
    }
}

void VulkanSqliteConsumerExt::GetDisplay(
    VkResult returnValue, format::HandleId physicalDevice, HandlePointerDecoder<VkDisplayKHR>* pDisplay
)
{
    if (returnValue != VK_SUCCESS)
    {
        return;
    }

    auto [displayValid, display] = GetHandle(pDisplay);
    if (!displayValid)
    {
        GFXRECON_SQLITE_LOG_WARNING_AT(this->block_index_, "Failed to create display, invalid pDisplay handle");
        return;
    }

    auto physicalDeviceIter = context.physicalDeviceHandleToId.find(ToInt64(physicalDevice));
    if (physicalDeviceIter == context.physicalDeviceHandleToId.end())
    {
        GFXRECON_SQLITE_LOG_WARNING_AT(
            this->block_index_,
            "Failed to create display, failed to find physical device with handle %" PRIu64,
            physicalDevice
        );
        return;
    }

    auto displayHandle = ToInt64(display);
    if (context.displayHandleToId.contains(displayHandle))
    {
        // The display was already acquired and not yet released (vkReleaseDisplayEXT erases the handle), and
        // repeated get calls for the same output return the same handle; we don't need to record it a second time.
        return;
    }

    statements.InsertDisplay(displayHandle, physicalDeviceIter->second, this->block_index_);
}

void VulkanSqliteConsumerExt::Process_vkGetRandROutputDisplayEXT(
    const ApiCallInfo& callInfo, args::GetRandROutputDisplayEXT& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkGetRandROutputDisplayEXT(callInfo, args);

    GetDisplay(args.result, args.physicalDevice, &args.pDisplay);
}

void VulkanSqliteConsumerExt::Process_vkGetDrmDisplayEXT(const ApiCallInfo& callInfo, args::GetDrmDisplayEXT& args)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkGetDrmDisplayEXT(callInfo, args);

    GetDisplay(args.result, args.physicalDevice, &args.display);
}

void VulkanSqliteConsumerExt::Process_vkGetWinrtDisplayNV(const ApiCallInfo& callInfo, args::GetWinrtDisplayNV& args)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkGetWinrtDisplayNV(callInfo, args);

    GetDisplay(args.result, args.physicalDevice, &args.pDisplay);
}

void VulkanSqliteConsumerExt::Process_vkCreateDisplayModeKHR(
    const ApiCallInfo& callInfo, args::CreateDisplayModeKHR& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCreateDisplayModeKHR(callInfo, args);

    // Creating a display mode that already exists fails, so a non-success result never adds a new mode
    if (args.result != VK_SUCCESS)
    {
        return;
    }

    auto [modeValid, mode] = GetHandle(&args.pMode);
    if (!modeValid)
    {
        LOG_CMD_WARNING("Failed to create display mode, invalid pMode handle");
        return;
    }

    if (context.displayModeHandleToId.contains(ToInt64(mode)))
    {
        // failsafe: the mode was already recorded, we don't need to record it a second time.
        return;
    }

    auto physicalDeviceIter = context.physicalDeviceHandleToId.find(ToInt64(args.physicalDevice));
    if (physicalDeviceIter == context.physicalDeviceHandleToId.end())
    {
        LOG_CMD_WARNING(
            "Failed to create display mode, failed to find physical device with handle %" PRIu64, args.physicalDevice
        );
        return;
    }

    auto displayIter = context.displayHandleToId.find(ToInt64(args.display));
    if (displayIter == context.displayHandleToId.end())
    {
        LOG_CMD_WARNING("Failed to create display mode,failed to find display with handle %" PRIu64, args.display);
        return;
    }

    auto [createInfoValid, createInfo] = GetMetaStructPointer(&args.pCreateInfo);
    if (!createInfoValid)
    {
        LOG_CMD_WARNING("Failed to create display mode, invalid pCreateInfo");
        return;
    }

    LogUnsupportedPNext(createInfo->pNext);

    auto& ci = *createInfo->decoded_value;

    statements.InsertDisplayMode(
        mode,
        physicalDeviceIter->second,
        displayIter->second,
        ci.parameters.visibleRegion.width,
        ci.parameters.visibleRegion.height,
        ci.parameters.refreshRate,
        this->block_index_
    );
}

void VulkanSqliteConsumerExt::Process_vkReleaseDisplayEXT(const ApiCallInfo& callInfo, args::ReleaseDisplayEXT& args)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkReleaseDisplayEXT(callInfo, args);

    if (args.result != VK_SUCCESS)
    {
        return;
    }

    // Deliberately does not cascade to displayModes: those remain valid Vulkan objects
    // after a release (they'd only be closed if the display's instance is destroyed -
    // see ReleasePhysicalDeviceDependents).
    // erases the handle so that a later get of the same display is recorded as a new acquisition
    if (auto id = context.ExtractId(args.display, context.displayHandleToId, "display", this->block_index_))
    {
        statements.DestroyObject(statements.releaseDisplayUpdateStatement, this->block_index_, *id);
    }
}

void VulkanSqliteConsumerExt::Process_vkCreateSwapchainKHR(const ApiCallInfo& callInfo, args::CreateSwapchainKHR& args)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCreateSwapchainKHR(callInfo, args);

    auto [swapchainValid, swapchain] = GetHandle(&args.pSwapchain);
    if (!swapchainValid)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to create swapchain, invalid pSwapchain handle");
        }
        return;
    }

    auto [createInfoValid, createInfo] = GetMetaStructPointer(&args.pCreateInfo);
    if (!createInfoValid)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to create swapchain, invalid pCreateInfo");
        }
        return;
    }

    LogUnsupportedPNext(createInfo->pNext);

    auto& ci = *createInfo->decoded_value;

    std::optional<int64_t> oldSwapchainId = std::nullopt;
    if (createInfo->oldSwapchain)
    {
        // This legitimately can be not found if the swapchain is recreated at runtime; see
        // https://github.com/android-graphics/sokatoa/issues/2316 and
        // https://github.com/LunarG/gfxreconstruct/issues/1900
        oldSwapchainId = context.GetSwapchainId(createInfo->oldSwapchain, true);
    }

    statements.InsertSwapchain(
        swapchain,
        args.device,
        context.GetSurfaceId(createInfo->surface, true),
        ci.flags,
        ci.minImageCount,
        ci.imageFormat,
        ci.imageColorSpace,
        ci.imageExtent,
        ci.imageArrayLayers,
        ci.imageUsage,
        ci.imageSharingMode,
        ci.preTransform,
        ci.compositeAlpha,
        ci.presentMode,
        ci.clipped,
        oldSwapchainId,
        this->block_index_
    );
}

void VulkanSqliteConsumerExt::Process_vkCreateSharedSwapchainsKHR(
    const ApiCallInfo& callInfo, args::CreateSharedSwapchainsKHR& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCreateSharedSwapchainsKHR(callInfo, args);

    auto [swapchainsValid, swapchains, chainsCount] = GetHandleArray(&args.pSwapchains);
    if (!swapchainsValid)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to create swapchain, invalid pSwapchains handle array");
        }
        return;
    }

    auto [createInfosValid, createInfos, createInfosCount] = GetMetaStructArray(&args.pCreateInfos);
    if (!createInfosValid)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to create swapchain, invalid pCreateInfos");
        }
        return;
    }

    for (size_t i = 0; i < createInfosCount; ++i)
    {
        if (chainsCount <= i)
        {
            if (args.result == VK_SUCCESS)
            {
                LOG_CMD_WARNING("Failed to create swapchain, invalid pSwapchains count");
            }
            return;
        }

        auto& createInfo = createInfos[i];

        LogUnsupportedPNext(createInfo.pNext);

        auto surfaceId = context.GetSurfaceId(createInfo.surface, true);
        auto flags = createInfo.decoded_value->flags;
        auto minImageCount = createInfo.decoded_value->minImageCount;
        auto imageFormat = createInfo.decoded_value->imageFormat;
        auto imageColorSpace = createInfo.decoded_value->imageColorSpace;
        auto& imageExtent = createInfo.decoded_value->imageExtent;
        auto imageLayers = createInfo.decoded_value->imageArrayLayers;
        auto imageUsage = createInfo.decoded_value->imageUsage;
        auto imageSharingMode = createInfo.decoded_value->imageSharingMode;
        auto preTransform = createInfo.decoded_value->preTransform;
        auto compositeAlpha = createInfo.decoded_value->compositeAlpha;
        auto presentMode = createInfo.decoded_value->presentMode;
        auto clipped = createInfo.decoded_value->clipped;
        std::optional<int64_t> oldSwapchainId = std::nullopt;
        if (createInfo.oldSwapchain)
        {
            // This legitimately can be not found if the swapchain is recreated at runtime; see
            // https://github.com/android-graphics/sokatoa/issues/2316 and
            // https://github.com/LunarG/gfxreconstruct/issues/1900
            oldSwapchainId = context.GetSwapchainId(createInfo.oldSwapchain, true);
        }

        auto swapchain = swapchains[i];

        statements.InsertSwapchain(
            swapchain,
            args.device,
            surfaceId,
            flags,
            minImageCount,
            imageFormat,
            imageColorSpace,
            imageExtent,
            imageLayers,
            imageUsage,
            imageSharingMode,
            preTransform,
            compositeAlpha,
            presentMode,
            clipped,
            oldSwapchainId,
            this->block_index_
        );
    }
}

void VulkanSqliteConsumerExt::Process_vkDestroySwapchainKHR(
    const ApiCallInfo& callInfo, args::DestroySwapchainKHR& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkDestroySwapchainKHR(callInfo, args);

    if (auto id = context.ExtractId(args.swapchain, context.swapchainHandleToId, "swapchain", this->block_index_))
    {
        statements.DestroyObject(statements.destroySwapchainUpdateStatement, this->block_index_, *id);
        // destroying the swapchain destroys all swapchain images
        statements.DestroyObject(statements.destroySwapchainImagesUpdateStatement, this->block_index_, *id);
    }
}

void VulkanSqliteConsumerExt::Process_vkGetSwapchainImagesKHR(
    const ApiCallInfo& callInfo, args::GetSwapchainImagesKHR& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkGetSwapchainImagesKHR(callInfo, args);

    // we don't know how many swapchain images will be generated until the vkGetSwapchainImagesKHR call
    // so we insert them into the image table here and use the associated swapchain's create api event as
    // the create api event for the image
    auto swapchainId = context.GetSwapchainId(args.swapchain);
    if (!swapchainId)
    {
        return;
    }

    // pSwapchainImages can be null for the initial query for how many images are supported by the swapchain
    // ignore any where this is the case
    auto [swapchainImagesValid, swapchainImages, swapchainImageCount] = GetHandleArray(&args.pSwapchainImages);
    if (swapchainImagesValid)
    {
        for (size_t i = 0; i < swapchainImageCount; ++i)
        {
            // check to see if we have already retrieved this image prior
            auto swapchainImage = swapchainImages[i];
            if (context.imageHandleToId.find(ToInt64(swapchainImage)) == context.imageHandleToId.end())
            {
                statements.InsertSwapchainImage(swapchainImage, args.device, *swapchainId);
            }
        }
    }
}

void VulkanSqliteConsumerExt::Process_vkAcquireNextImageKHR(
    const ApiCallInfo& callInfo, args::AcquireNextImageKHR& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkAcquireNextImageKHR(callInfo, args);

    auto swapchainId = context.GetSwapchainId(args.swapchain, true);

    std::optional<int64_t> fenceSyncScopeId = std::nullopt;
    if (args.fence != format::kNullHandleId)
    {
        auto fenceSyncScopeIter = context.fenceHandleToSyncScopeId.find(ToInt64(args.fence));
        if (fenceSyncScopeIter == context.fenceHandleToSyncScopeId.end())
        {
            if (args.result == VK_SUCCESS)
            {
                LOG_CMD_WARNING(
                    "Failed to find fence instance for handle %" PRIu64 " setting foreign key to NULL", args.fence
                );
            }
        }
        else
        {
            fenceSyncScopeId = fenceSyncScopeIter->second;
        }
    }

    auto semaphoreId = context.GetSemaphoreId(args.semaphore);

    statements.InsertAcquireNextImage(
        swapchainId, fenceSyncScopeId, semaphoreId, context.currentFrame, this->block_index_
    );
}

void VulkanSqliteConsumerExt::Process_vkAcquireNextImage2KHR(
    const ApiCallInfo& callInfo, args::AcquireNextImage2KHR& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkAcquireNextImage2KHR(callInfo, args);

    std::optional<int64_t> swapchainId = std::nullopt;
    std::optional<int64_t> fenceSyncScopeId = std::nullopt;
    auto [acquireInfoValid, acquireInfo] = GetMetaStructPointer(&args.pAcquireInfo);
    if (!acquireInfoValid)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Invalid pAcquireInfo for acquire next image, setting foreign keys to NULL");
        }
    }
    else
    {
        LogUnsupportedPNext(acquireInfo->pNext);

        swapchainId = context.GetSwapchainId(acquireInfo->swapchain, true);

        if (acquireInfo->fence != format::kNullHandleId)
        {
            auto fenceSyncScopeIter = context.fenceHandleToSyncScopeId.find(ToInt64(acquireInfo->fence));
            if (fenceSyncScopeIter == context.fenceHandleToSyncScopeId.end())
            {
                if (args.result == VK_SUCCESS)
                {
                    LOG_CMD_WARNING(
                        "Failed to find fence instance for handle %" PRIu64 " setting foreign key to NULL",
                        acquireInfo->fence
                    );
                }
            }
            else
            {
                fenceSyncScopeId = fenceSyncScopeIter->second;
            }
        }
    }

    statements.InsertAcquireNextImage(
        swapchainId, fenceSyncScopeId, std::nullopt, context.currentFrame, this->block_index_
    );
}

void VulkanSqliteConsumerExt::Process_vkCreateFramebuffer(const ApiCallInfo& callInfo, args::CreateFramebuffer& args)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCreateFramebuffer(callInfo, args);

    auto [framebufferValid, framebuffer] = GetHandle(&args.pFramebuffer);
    if (!framebufferValid)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to create framebuffer, invalid pFramebuffer handle");
        }
        return;
    }

    auto [createInfoValid, createInfo] = GetMetaStructPointer(&args.pCreateInfo);
    if (!createInfoValid)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to create framebuffer, invalid pCreateInfo");
        }
        return;
    }

    auto& ci = *createInfo->decoded_value;
    auto framebufferFlags = ci.flags;
    std::optional<int64_t> renderPassId = std::nullopt;
    if (createInfo->renderPass)
    {
        auto renderPassIter = context.renderPassHandleToId.find(ToInt64(createInfo->renderPass));
        if (renderPassIter == context.renderPassHandleToId.end())
        {
            LOG_CMD_WARNING(
                "Failed to find render pass for handle %" PRIu64 ", setting foreign key to NULL", createInfo->renderPass
            );
        }
        else
        {
            renderPassId = renderPassIter->second;
        }
    }

    auto framebufferId = statements.InsertFramebuffer(
        framebuffer, args.device, framebufferFlags, renderPassId, ci.width, ci.height, ci.layers, this->block_index_
    );

    if (ci.flags & VK_FRAMEBUFFER_CREATE_IMAGELESS_BIT)
    {
        // framebuffer is in imageless mode, pAttachments are not provided
        // and pNext should contain additional attachment info

        // framebuffer only has 1 pNext type it supports so use utility function to query directly
        const auto* pAttachmentsCreateInfo =
            GetPNextMetaStruct<Decoded_VkFramebufferAttachmentsCreateInfo>(createInfo->pNext);

        if (pAttachmentsCreateInfo)
        {
            auto [attachmentsImageInfoValid, attachmentsImageInfos, attachmentsImageInfoCount] =
                GetMetaStructArray(pAttachmentsCreateInfo->pAttachmentImageInfos);

            if (attachmentsImageInfoValid)
            {
                for (size_t i = 0; i < attachmentsImageInfoCount; ++i)
                {
                    auto& info = *attachmentsImageInfos[i].decoded_value;

                    auto attachmentInfoId = statements.InsertFramebufferAttachmentInfo(
                        info.flags, info.width, info.height, info.layerCount, info.usage
                    );
                    statements.InsertFramebufferAttachmentWithInfo(framebufferId, i, attachmentInfoId);
                }
            }
        }
    }
    else
    {
        auto [attachmentsValid, attachments, attachmentsCount] = GetHandleArray(&createInfo->pAttachments);
        if (attachmentsValid)
        {
            for (size_t i = 0; i < attachmentsCount; ++i)
            {
                auto attachment = attachments[i];
                std::optional<int64_t> imageViewId = std::nullopt;
                auto imageViewIter = context.imageViewHandleToId.find(ToInt64(attachment));
                if (imageViewIter == context.imageViewHandleToId.end())
                {
                    LOG_CMD_WARNING(
                        "Failed to find image view for handle %" PRIu64 ", setting foreign key to NULL", attachment
                    );
                }
                else
                {
                    imageViewId = imageViewIter->second;
                }

                statements.InsertFramebufferAttachmentWithImageView(framebufferId, i, imageViewId);
            }
        }
    }
}

void VulkanSqliteConsumerExt::Process_vkDestroyFramebuffer(const ApiCallInfo& callInfo, args::DestroyFramebuffer& args)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkDestroyFramebuffer(callInfo, args);

    if (auto id = context.ExtractId(args.framebuffer, context.framebufferHandleToId, "framebuffer", this->block_index_))
    {
        statements.DestroyObject(statements.destroyFramebufferUpdateStatement, this->block_index_, *id);
    }
}

void VulkanSqliteConsumerExt::Process_vkCmdSetVertexInputEXT(
    const ApiCallInfo& callInfo, args::CmdSetVertexInputEXT& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetVertexInputEXT(callInfo, args);

    CREATE_COMMAND_BUFFER_INSTANCE_ID();

    // we need to clear the existing state before insertion, the vulkan spec indicates that if this command does not
    // include the description for a binding, then it is set to undefined
    context.commandBufferRecordingVertexInputBindingDescriptions[commandBufferRecordingId].clear();
    auto [vertexBindingsValid, vertexBindings, vertexBindingsCount] =
        GetMetaStructArray(&args.pVertexBindingDescriptions);
    if (vertexBindingsValid)
    {
        for (size_t i = 0; i < vertexBindingsCount; ++i)
        {
            auto vertexBinding = vertexBindings[i].decoded_value;
            statements.InsertStateVertexInputBindingDescription(
                this->block_index_,
                commandBufferRecordingId,
                vertexBinding->binding,
                vertexBinding->stride,
                vertexBinding->inputRate
            );
        }
    }

    context.commandBufferRecordingVertexInputAttributeDescriptions[commandBufferRecordingId].clear();
    auto [vertexAttrsValid, vertexAttrs, vertexAttrsCount] = GetMetaStructArray(&args.pVertexAttributeDescriptions);
    if (vertexAttrsValid)
    {
        for (size_t i = 0; i < vertexAttrsCount; ++i)
        {
            auto vertexAttr = vertexAttrs[i].decoded_value;
            statements.InsertStateVertexInputAttributeDescription(
                this->block_index_,
                commandBufferRecordingId,
                vertexAttr->location,
                vertexAttr->binding,
                vertexAttr->format,
                vertexAttr->offset
            );
        }
    }

    // make sure we reset the state since we are modifying the state collection outside of the insert functions
    context.commandBufferRecordingWithDirtyState.insert(commandBufferRecordingId);
}

void VulkanSqliteConsumerExt::Process_vkCmdSetRenderingAttachmentLocations(
    const ApiCallInfo& callInfo, args::CmdSetRenderingAttachmentLocations& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetRenderingAttachmentLocations(callInfo, args);

    CREATE_COMMAND_BUFFER_INSTANCE_ID();

    auto [locationInfoValid, locationInfo] = GetMetaStructPointer(&args.pLocationInfo);
    if (!locationInfoValid)
    {
        LOG_CMD_WARNING("Failed to insert dynamic rendering attachment locations, invalid pLocationInfo");
        return;
    }

    LogUnsupportedPNext(locationInfo->pNext);

    auto colorAttachmentLocations = locationInfo->pColorAttachmentLocations.GetPointer();
    if (colorAttachmentLocations)
    {
        auto locationCount = locationInfo->pColorAttachmentLocations.GetLength();

        for (size_t i = 0; i < locationCount; ++i)
        {
            statements.InsertStateDynamicRenderingColorAttachmentLocation(
                this->block_index_, commandBufferRecordingId, static_cast<uint32_t>(i), colorAttachmentLocations[i]
            );
        }
    }
}

void VulkanSqliteConsumerExt::Process_vkCmdSetRenderingAttachmentLocationsKHR(
    const ApiCallInfo& callInfo, args::CmdSetRenderingAttachmentLocationsKHR& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetRenderingAttachmentLocationsKHR(callInfo, args);

    CREATE_COMMAND_BUFFER_INSTANCE_ID();

    auto [locationInfoValid, locationInfo] = GetMetaStructPointer(&args.pLocationInfo);
    if (!locationInfoValid)
    {
        LOG_CMD_WARNING("Failed to insert dynamic rendering attachment locations, invalid pLocationInfo");
        return;
    }

    LogUnsupportedPNext(locationInfo->pNext);

    auto colorAttachmentLocations = locationInfo->pColorAttachmentLocations.GetPointer();
    if (colorAttachmentLocations)
    {
        auto locationCount = locationInfo->pColorAttachmentLocations.GetLength();

        for (size_t i = 0; i < locationCount; ++i)
        {
            statements.InsertStateDynamicRenderingColorAttachmentLocation(
                this->block_index_, commandBufferRecordingId, static_cast<uint32_t>(i), colorAttachmentLocations[i]
            );
        }
    }
}

void VulkanSqliteConsumerExt::Process_vkCmdSetRenderingInputAttachmentIndices(
    const ApiCallInfo& callInfo, args::CmdSetRenderingInputAttachmentIndices& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetRenderingInputAttachmentIndices(callInfo, args);

    CREATE_COMMAND_BUFFER_INSTANCE_ID();

    auto [inputAttachmentIndexInfoValid, inputAttachmentIndexInfo] =
        GetMetaStructPointer(&args.pInputAttachmentIndexInfo);
    if (!inputAttachmentIndexInfoValid)
    {
        LOG_CMD_WARNING(
            "Failed to insert dynamic rendering input attachment indices, invalid pInputAttachmentIndexInfo"
        );
        return;
    }

    LogUnsupportedPNext(inputAttachmentIndexInfo->pNext);

    auto colorAttachmentIndices = inputAttachmentIndexInfo->pColorAttachmentInputIndices.GetPointer();
    if (colorAttachmentIndices)
    {
        auto indexCount = inputAttachmentIndexInfo->pColorAttachmentInputIndices.GetLength();

        for (size_t i = 0; i < indexCount; ++i)
        {
            statements.InsertStateDynamicRenderingInputColorAttachmentIndex(
                this->block_index_, commandBufferRecordingId, static_cast<uint32_t>(i), colorAttachmentIndices[i]
            );
        }
    }

    auto depthAttachmentIndex = inputAttachmentIndexInfo->pDepthInputAttachmentIndex.GetPointer();
    if (depthAttachmentIndex)
    {
        statements.InsertStateDynamicRenderingInputDepthAttachmentIndex(
            this->block_index_, commandBufferRecordingId, *depthAttachmentIndex
        );
    }

    auto stencilAttachmentIndex = inputAttachmentIndexInfo->pStencilInputAttachmentIndex.GetPointer();
    if (stencilAttachmentIndex)
    {
        statements.InsertStateDynamicRenderingInputStencilAttachmentIndex(
            this->block_index_, commandBufferRecordingId, *stencilAttachmentIndex
        );
    }
}

void VulkanSqliteConsumerExt::Process_vkCmdSetRenderingInputAttachmentIndicesKHR(
    const ApiCallInfo& callInfo, args::CmdSetRenderingInputAttachmentIndicesKHR& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetRenderingInputAttachmentIndicesKHR(callInfo, args);

    CREATE_COMMAND_BUFFER_INSTANCE_ID();

    auto [inputAttachmentIndexInfoValid, inputAttachmentIndexInfo] =
        GetMetaStructPointer(&args.pInputAttachmentIndexInfo);
    if (!inputAttachmentIndexInfoValid)
    {
        LOG_CMD_WARNING(
            "Failed to insert dynamic rendering input attachment indices, invalid pInputAttachmentIndexInfo"
        );
        return;
    }

    LogUnsupportedPNext(inputAttachmentIndexInfo->pNext);

    auto colorAttachmentIndices = inputAttachmentIndexInfo->pColorAttachmentInputIndices.GetPointer();
    if (colorAttachmentIndices)
    {
        auto indexCount = inputAttachmentIndexInfo->pColorAttachmentInputIndices.GetLength();

        for (size_t i = 0; i < indexCount; ++i)
        {
            statements.InsertStateDynamicRenderingInputColorAttachmentIndex(
                this->block_index_, commandBufferRecordingId, static_cast<uint32_t>(i), colorAttachmentIndices[i]
            );
        }
    }

    auto depthAttachmentIndex = inputAttachmentIndexInfo->pDepthInputAttachmentIndex.GetPointer();
    if (depthAttachmentIndex)
    {
        statements.InsertStateDynamicRenderingInputDepthAttachmentIndex(
            this->block_index_, commandBufferRecordingId, *depthAttachmentIndex
        );
    }

    auto stencilAttachmentIndex = inputAttachmentIndexInfo->pStencilInputAttachmentIndex.GetPointer();
    if (stencilAttachmentIndex)
    {
        statements.InsertStateDynamicRenderingInputStencilAttachmentIndex(
            this->block_index_, commandBufferRecordingId, *stencilAttachmentIndex
        );
    }
}

#define InsertDynamicViewport(firstViewport)                                           \
    auto [viewportsValid, viewports, viewportsCount] = GetMetaStructArray(pViewports); \
    if (!viewportsValid)                                                               \
    {                                                                                  \
        LOG_CMD_WARNING("Failed to insert dynamic viewport, invalid pViewports");      \
        return;                                                                        \
    }                                                                                  \
                                                                                       \
    for (uint32_t i = 0; i < viewportsCount; ++i)                                      \
    {                                                                                  \
        auto viewportIndex = i + firstViewport;                                        \
        auto viewport = viewports[i].decoded_value;                                    \
        statements.InsertStateDynamicViewport(                                         \
            this->block_index_,                                                        \
            commandBufferRecordingId,                                                  \
            viewportIndex,                                                             \
            viewport->x,                                                               \
            viewport->y,                                                               \
            viewport->width,                                                           \
            viewport->height,                                                          \
            viewport->minDepth,                                                        \
            viewport->maxDepth                                                         \
        );                                                                             \
    }

void VulkanSqliteConsumerExt::Process_vkCmdSetViewport(const ApiCallInfo& callInfo, args::CmdSetViewport& args)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetViewport(callInfo, args);

    CREATE_COMMAND_BUFFER_INSTANCE_ID();

    auto* pViewports = &args.pViewports;
    InsertDynamicViewport(args.firstViewport);
}

void VulkanSqliteConsumerExt::Process_vkCmdSetViewportWithCount(
    const ApiCallInfo& callInfo, args::CmdSetViewportWithCount& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetViewportWithCount(callInfo, args);

    CREATE_COMMAND_BUFFER_INSTANCE_ID();

    // clear previous settings as WithCount explicitly sets the whole viewport state
    context.commandBufferRecordingDynamicViewports.erase(commandBufferRecordingId);

    auto* pViewports = &args.pViewports;
    InsertDynamicViewport(0);
}

void VulkanSqliteConsumerExt::Process_vkCmdSetViewportWithCountEXT(
    const ApiCallInfo& callInfo, args::CmdSetViewportWithCountEXT& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetViewportWithCountEXT(callInfo, args);

    CREATE_COMMAND_BUFFER_INSTANCE_ID();

    // clear previous settings as WithCount explicitly sets the whole viewport state
    context.commandBufferRecordingDynamicViewports.erase(commandBufferRecordingId);

    auto* pViewports = &args.pViewports;
    InsertDynamicViewport(0);
}

#define InsertDynamicScissor(firstScissor)                                                               \
    auto [scissorsValid, scissors, scissorsCount] = GetMetaStructArray(pScissors);                       \
    if (!scissorsValid)                                                                                  \
    {                                                                                                    \
        LOG_CMD_WARNING("Failed to insert dynamic scissors, invalid pScissors");                         \
        return;                                                                                          \
    }                                                                                                    \
                                                                                                         \
    for (uint32_t i = 0; i < scissorsCount; ++i)                                                         \
    {                                                                                                    \
        auto scissorIndex = i + firstScissor;                                                            \
        auto scissor = scissors[i].decoded_value;                                                        \
        statements.InsertStateDynamicScissor(                                                            \
            this->block_index_, commandBufferRecordingId, scissorIndex, scissor->offset, scissor->extent \
        );                                                                                               \
    }

void VulkanSqliteConsumerExt::Process_vkCmdSetScissor(const ApiCallInfo& callInfo, args::CmdSetScissor& args)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetScissor(callInfo, args);

    CREATE_COMMAND_BUFFER_INSTANCE_ID();

    auto* pScissors = &args.pScissors;
    InsertDynamicScissor(args.firstScissor);
}

void VulkanSqliteConsumerExt::Process_vkCmdSetScissorWithCount(
    const ApiCallInfo& callInfo, args::CmdSetScissorWithCount& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetScissorWithCount(callInfo, args);

    CREATE_COMMAND_BUFFER_INSTANCE_ID();

    // clear previous settings as WithCount explicitly sets the whole scissor state
    context.commandBufferRecordingDynamicScissors.erase(commandBufferRecordingId);

    auto* pScissors = &args.pScissors;
    InsertDynamicScissor(0);
}

void VulkanSqliteConsumerExt::Process_vkCmdSetScissorWithCountEXT(
    const ApiCallInfo& callInfo, args::CmdSetScissorWithCountEXT& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetScissorWithCountEXT(callInfo, args);

    CREATE_COMMAND_BUFFER_INSTANCE_ID();

    // clear previous settings as WithCount explicitly sets the whole scissor state
    context.commandBufferRecordingDynamicScissors.erase(commandBufferRecordingId);

    auto* pScissors = &args.pScissors;
    InsertDynamicScissor(0);
}

void VulkanSqliteConsumerExt::Process_vkCmdSetLineWidth(const ApiCallInfo& callInfo, args::CmdSetLineWidth& args)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetLineWidth(callInfo, args);

    CREATE_COMMAND_BUFFER_INSTANCE_ID();

    statements.InsertStateDynamicLineWidth(this->block_index_, commandBufferRecordingId, args.lineWidth);
}

void VulkanSqliteConsumerExt::Process_vkCmdSetDepthBias(const ApiCallInfo& callInfo, args::CmdSetDepthBias& args)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetDepthBias(callInfo, args);

    CREATE_COMMAND_BUFFER_INSTANCE_ID();

    // https://registry.khronos.org/vulkan/specs/1.3-extensions/man/html/vkCmdSetDepthBias.html#_description
    // https://registry.khronos.org/vulkan/specs/1.3-extensions/man/html/VkDepthBiasInfoEXT.html#_description
    const VkDepthBiasRepresentationEXT depthBiasRepresentation =
        VK_DEPTH_BIAS_REPRESENTATION_LEAST_REPRESENTABLE_VALUE_FORMAT_EXT;
    const VkBool32 depthBiasExact = VK_FALSE;

    statements.InsertStateDynamicDepthBias(
        this->block_index_,
        commandBufferRecordingId,
        args.depthBiasConstantFactor,
        args.depthBiasClamp,
        args.depthBiasSlopeFactor,
        depthBiasRepresentation,
        depthBiasExact
    );
}

void VulkanSqliteConsumerExt::Process_vkCmdSetDepthBias2EXT(
    const ApiCallInfo& callInfo, args::CmdSetDepthBias2EXT& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetDepthBias2EXT(callInfo, args);

    CREATE_COMMAND_BUFFER_INSTANCE_ID();

    // https://registry.khronos.org/vulkan/specs/1.3-extensions/man/html/VkDepthBiasInfoEXT.html#_description
    VkDepthBiasRepresentationEXT depthBiasRepresentation =
        VK_DEPTH_BIAS_REPRESENTATION_LEAST_REPRESENTABLE_VALUE_FORMAT_EXT;
    VkBool32 depthBiasExact = VK_FALSE;

    auto [depthBiasInfoValid, depthBiasInfo] = GetMetaStructPointer(&args.pDepthBiasInfo);
    if (depthBiasInfoValid && depthBiasInfo->pNext)
    {
        auto pnext = depthBiasInfo->pNext;
        while (pnext != nullptr)
        {
            auto header = reinterpret_cast<const VulkanMetaStructHeader*>(pnext->GetMetaStructPointer());
            if (*header->sType == gfxrecon::util::GetSType<VkDepthBiasRepresentationInfoEXT>())
            {
                const auto* pRepresentationInfo =
                    reinterpret_cast<const Decoded_VkDepthBiasRepresentationInfoEXT*>(header);
                depthBiasRepresentation = pRepresentationInfo->decoded_value->depthBiasRepresentation;
                depthBiasExact = pRepresentationInfo->decoded_value->depthBiasExact;
            }
            else
            {
                LogUnsupportedPNext(*header->sType);
            }

            pnext = header->pNext;
        }

        statements.InsertStateDynamicDepthBias(
            this->block_index_,
            commandBufferRecordingId,
            args.pDepthBiasInfo.GetPointer()->depthBiasConstantFactor,
            args.pDepthBiasInfo.GetPointer()->depthBiasClamp,
            args.pDepthBiasInfo.GetPointer()->depthBiasSlopeFactor,
            depthBiasRepresentation,
            depthBiasExact
        );
    }
}

void VulkanSqliteConsumerExt::Process_vkCmdSetBlendConstants(
    const ApiCallInfo& callInfo, args::CmdSetBlendConstants& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetBlendConstants(callInfo, args);

    CREATE_COMMAND_BUFFER_INSTANCE_ID();

    GFXRECON_ASSERT(args.blendConstants.GetLength() == 4);
    statements.InsertStateDynamicBlendConstants(
        this->block_index_, commandBufferRecordingId, std::span<const float, 4>(args.blendConstants.GetPointer(), 4)
    );
}

void VulkanSqliteConsumerExt::Process_vkCmdSetDepthBounds(const ApiCallInfo& callInfo, args::CmdSetDepthBounds& args)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetDepthBounds(callInfo, args);

    CREATE_COMMAND_BUFFER_INSTANCE_ID();

    statements.InsertStateDynamicDepthBounds(
        this->block_index_, commandBufferRecordingId, args.minDepthBounds, args.maxDepthBounds
    );
}

void VulkanSqliteConsumerExt::Process_vkCmdSetStencilCompareMask(
    const ApiCallInfo& callInfo, args::CmdSetStencilCompareMask& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetStencilCompareMask(callInfo, args);

    CREATE_COMMAND_BUFFER_INSTANCE_ID();

    if (args.faceMask & VK_STENCIL_FACE_FRONT_BIT)
    {
        statements.InsertStateDynamicStencilCompareMaskFront(
            this->block_index_, commandBufferRecordingId, args.compareMask
        );
    }
    if (args.faceMask & VK_STENCIL_FACE_BACK_BIT)
    {
        statements.InsertStateDynamicStencilCompareMaskBack(
            this->block_index_, commandBufferRecordingId, args.compareMask
        );
    }
}

void VulkanSqliteConsumerExt::Process_vkCmdSetStencilWriteMask(
    const ApiCallInfo& callInfo, args::CmdSetStencilWriteMask& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetStencilWriteMask(callInfo, args);

    CREATE_COMMAND_BUFFER_INSTANCE_ID();

    if (args.faceMask & VK_STENCIL_FACE_FRONT_BIT)
    {
        statements.InsertStateDynamicStencilWriteMaskFront(
            this->block_index_, commandBufferRecordingId, args.writeMask
        );
    }
    if (args.faceMask & VK_STENCIL_FACE_BACK_BIT)
    {
        statements.InsertStateDynamicStencilWriteMaskBack(this->block_index_, commandBufferRecordingId, args.writeMask);
    }
}

void VulkanSqliteConsumerExt::Process_vkCmdSetStencilReference(
    const ApiCallInfo& callInfo, args::CmdSetStencilReference& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetStencilReference(callInfo, args);

    CREATE_COMMAND_BUFFER_INSTANCE_ID();

    if (args.faceMask & VK_STENCIL_FACE_FRONT_BIT)
    {
        statements.InsertStateDynamicStencilReferenceFront(
            this->block_index_, commandBufferRecordingId, args.reference
        );
    }
    if (args.faceMask & VK_STENCIL_FACE_BACK_BIT)
    {
        statements.InsertStateDynamicStencilReferenceBack(this->block_index_, commandBufferRecordingId, args.reference);
    }
}

void VulkanSqliteConsumerExt::Process_vkCmdSetCullMode(const ApiCallInfo& callInfo, args::CmdSetCullMode& args)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetCullMode(callInfo, args);

    CREATE_COMMAND_BUFFER_INSTANCE_ID();

    statements.InsertStateDynamicCullMode(this->block_index_, commandBufferRecordingId, args.cullMode);
}

void VulkanSqliteConsumerExt::Process_vkCmdSetCullModeEXT(const ApiCallInfo& callInfo, args::CmdSetCullModeEXT& args)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetCullModeEXT(callInfo, args);

    CREATE_COMMAND_BUFFER_INSTANCE_ID();

    statements.InsertStateDynamicCullMode(this->block_index_, commandBufferRecordingId, args.cullMode);
}

void VulkanSqliteConsumerExt::Process_vkCmdSetFrontFace(const ApiCallInfo& callInfo, args::CmdSetFrontFace& args)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetFrontFace(callInfo, args);

    CREATE_COMMAND_BUFFER_INSTANCE_ID();

    statements.InsertStateDynamicFrontFace(this->block_index_, commandBufferRecordingId, args.frontFace);
}

void VulkanSqliteConsumerExt::Process_vkCmdSetFrontFaceEXT(const ApiCallInfo& callInfo, args::CmdSetFrontFaceEXT& args)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetFrontFaceEXT(callInfo, args);

    CREATE_COMMAND_BUFFER_INSTANCE_ID();

    statements.InsertStateDynamicFrontFace(this->block_index_, commandBufferRecordingId, args.frontFace);
}

void VulkanSqliteConsumerExt::Process_vkCmdSetPrimitiveTopology(
    const ApiCallInfo& callInfo, args::CmdSetPrimitiveTopology& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetPrimitiveTopology(callInfo, args);

    CREATE_COMMAND_BUFFER_INSTANCE_ID();

    statements.InsertStateDynamicPrimitiveTopology(
        this->block_index_, commandBufferRecordingId, args.primitiveTopology
    );
}

void VulkanSqliteConsumerExt::Process_vkCmdSetPrimitiveTopologyEXT(
    const ApiCallInfo& callInfo, args::CmdSetPrimitiveTopologyEXT& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetPrimitiveTopologyEXT(callInfo, args);

    CREATE_COMMAND_BUFFER_INSTANCE_ID();

    statements.InsertStateDynamicPrimitiveTopology(
        this->block_index_, commandBufferRecordingId, args.primitiveTopology
    );
}

void VulkanSqliteConsumerExt::Process_vkCmdSetDepthTestEnable(
    const ApiCallInfo& callInfo, args::CmdSetDepthTestEnable& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetDepthTestEnable(callInfo, args);

    CREATE_COMMAND_BUFFER_INSTANCE_ID();

    statements.InsertStateDynamicDepthTestEnable(this->block_index_, commandBufferRecordingId, args.depthTestEnable);
}

void VulkanSqliteConsumerExt::Process_vkCmdSetDepthTestEnableEXT(
    const ApiCallInfo& callInfo, args::CmdSetDepthTestEnableEXT& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetDepthTestEnableEXT(callInfo, args);

    CREATE_COMMAND_BUFFER_INSTANCE_ID();

    statements.InsertStateDynamicDepthTestEnable(this->block_index_, commandBufferRecordingId, args.depthTestEnable);
}

void VulkanSqliteConsumerExt::Process_vkCmdSetDepthWriteEnable(
    const ApiCallInfo& callInfo, args::CmdSetDepthWriteEnable& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetDepthWriteEnable(callInfo, args);

    CREATE_COMMAND_BUFFER_INSTANCE_ID();

    statements.InsertStateDynamicDepthWriteEnable(this->block_index_, commandBufferRecordingId, args.depthWriteEnable);
}

void VulkanSqliteConsumerExt::Process_vkCmdSetDepthWriteEnableEXT(
    const ApiCallInfo& callInfo, args::CmdSetDepthWriteEnableEXT& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetDepthWriteEnableEXT(callInfo, args);

    CREATE_COMMAND_BUFFER_INSTANCE_ID();

    statements.InsertStateDynamicDepthWriteEnable(this->block_index_, commandBufferRecordingId, args.depthWriteEnable);
}

void VulkanSqliteConsumerExt::Process_vkCmdSetDepthCompareOp(
    const ApiCallInfo& callInfo, args::CmdSetDepthCompareOp& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetDepthCompareOp(callInfo, args);

    CREATE_COMMAND_BUFFER_INSTANCE_ID();

    statements.InsertStateDynamicDepthCompareOp(this->block_index_, commandBufferRecordingId, args.depthCompareOp);
}

void VulkanSqliteConsumerExt::Process_vkCmdSetDepthCompareOpEXT(
    const ApiCallInfo& callInfo, args::CmdSetDepthCompareOpEXT& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetDepthCompareOpEXT(callInfo, args);

    CREATE_COMMAND_BUFFER_INSTANCE_ID();

    statements.InsertStateDynamicDepthCompareOp(this->block_index_, commandBufferRecordingId, args.depthCompareOp);
}

void VulkanSqliteConsumerExt::Process_vkCmdSetDepthBoundsTestEnable(
    const ApiCallInfo& callInfo, args::CmdSetDepthBoundsTestEnable& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetDepthBoundsTestEnable(callInfo, args);

    CREATE_COMMAND_BUFFER_INSTANCE_ID();

    statements.InsertStateDynamicDepthBoundsTestEnable(
        this->block_index_, commandBufferRecordingId, args.depthBoundsTestEnable
    );
}

void VulkanSqliteConsumerExt::Process_vkCmdSetDepthBoundsTestEnableEXT(
    const ApiCallInfo& callInfo, args::CmdSetDepthBoundsTestEnableEXT& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetDepthBoundsTestEnableEXT(callInfo, args);

    CREATE_COMMAND_BUFFER_INSTANCE_ID();

    statements.InsertStateDynamicDepthBoundsTestEnable(
        this->block_index_, commandBufferRecordingId, args.depthBoundsTestEnable
    );
}

void VulkanSqliteConsumerExt::Process_vkCmdSetStencilTestEnable(
    const ApiCallInfo& callInfo, args::CmdSetStencilTestEnable& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetStencilTestEnable(callInfo, args);

    CREATE_COMMAND_BUFFER_INSTANCE_ID();

    statements.InsertStateDynamicStencilTestEnable(
        this->block_index_, commandBufferRecordingId, args.stencilTestEnable
    );
}

void VulkanSqliteConsumerExt::Process_vkCmdSetStencilTestEnableEXT(
    const ApiCallInfo& callInfo, args::CmdSetStencilTestEnableEXT& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetStencilTestEnableEXT(callInfo, args);

    CREATE_COMMAND_BUFFER_INSTANCE_ID();

    statements.InsertStateDynamicStencilTestEnable(
        this->block_index_, commandBufferRecordingId, args.stencilTestEnable
    );
}

void VulkanSqliteConsumerExt::Process_vkCmdSetStencilOp(const ApiCallInfo& callInfo, args::CmdSetStencilOp& args)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetStencilOp(callInfo, args);

    CREATE_COMMAND_BUFFER_INSTANCE_ID();

    if (args.faceMask & VK_STENCIL_FACE_FRONT_BIT)
    {
        statements.InsertStateDynamicStencilOpsFront(
            this->block_index_, commandBufferRecordingId, args.failOp, args.passOp, args.depthFailOp, args.compareOp
        );
    }
    if (args.faceMask & VK_STENCIL_FACE_BACK_BIT)
    {
        statements.InsertStateDynamicStencilOpsBack(
            this->block_index_, commandBufferRecordingId, args.failOp, args.passOp, args.depthFailOp, args.compareOp
        );
    }
}

void VulkanSqliteConsumerExt::Process_vkCmdSetStencilOpEXT(const ApiCallInfo& callInfo, args::CmdSetStencilOpEXT& args)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetStencilOpEXT(callInfo, args);

    CREATE_COMMAND_BUFFER_INSTANCE_ID();

    if (args.faceMask & VK_STENCIL_FACE_FRONT_BIT)
    {
        statements.InsertStateDynamicStencilOpsFront(
            this->block_index_, commandBufferRecordingId, args.failOp, args.passOp, args.depthFailOp, args.compareOp
        );
    }
    if (args.faceMask & VK_STENCIL_FACE_BACK_BIT)
    {
        statements.InsertStateDynamicStencilOpsBack(
            this->block_index_, commandBufferRecordingId, args.failOp, args.passOp, args.depthFailOp, args.compareOp
        );
    }
}

void VulkanSqliteConsumerExt::Process_vkCmdSetRasterizerDiscardEnable(
    const ApiCallInfo& callInfo, args::CmdSetRasterizerDiscardEnable& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetRasterizerDiscardEnable(callInfo, args);

    CREATE_COMMAND_BUFFER_INSTANCE_ID();

    statements.InsertStateDynamicRasterizerDiscardEnable(
        this->block_index_, commandBufferRecordingId, args.rasterizerDiscardEnable
    );
}

void VulkanSqliteConsumerExt::Process_vkCmdSetRasterizerDiscardEnableEXT(
    const ApiCallInfo& callInfo, args::CmdSetRasterizerDiscardEnableEXT& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetRasterizerDiscardEnableEXT(callInfo, args);

    CREATE_COMMAND_BUFFER_INSTANCE_ID();

    statements.InsertStateDynamicRasterizerDiscardEnable(
        this->block_index_, commandBufferRecordingId, args.rasterizerDiscardEnable
    );
}

void VulkanSqliteConsumerExt::Process_vkCmdSetDepthBiasEnable(
    const ApiCallInfo& callInfo, args::CmdSetDepthBiasEnable& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetDepthBiasEnable(callInfo, args);

    CREATE_COMMAND_BUFFER_INSTANCE_ID();

    statements.InsertStateDynamicDepthBiasEnable(this->block_index_, commandBufferRecordingId, args.depthBiasEnable);
}

void VulkanSqliteConsumerExt::Process_vkCmdSetDepthBiasEnableEXT(
    const ApiCallInfo& callInfo, args::CmdSetDepthBiasEnableEXT& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetDepthBiasEnableEXT(callInfo, args);

    CREATE_COMMAND_BUFFER_INSTANCE_ID();

    statements.InsertStateDynamicDepthBiasEnable(this->block_index_, commandBufferRecordingId, args.depthBiasEnable);
}

void VulkanSqliteConsumerExt::Process_vkCmdSetPrimitiveRestartEnable(
    const ApiCallInfo& callInfo, args::CmdSetPrimitiveRestartEnable& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetPrimitiveRestartEnable(callInfo, args);

    CREATE_COMMAND_BUFFER_INSTANCE_ID();

    statements.InsertStateDynamicPrimitiveRestartEnable(
        this->block_index_, commandBufferRecordingId, args.primitiveRestartEnable
    );
}

void VulkanSqliteConsumerExt::Process_vkCmdSetPrimitiveRestartEnableEXT(
    const ApiCallInfo& callInfo, args::CmdSetPrimitiveRestartEnableEXT& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetPrimitiveRestartEnableEXT(callInfo, args);

    CREATE_COMMAND_BUFFER_INSTANCE_ID();

    statements.InsertStateDynamicPrimitiveRestartEnable(
        this->block_index_, commandBufferRecordingId, args.primitiveRestartEnable
    );
}

void VulkanSqliteConsumerExt::Process_vkCmdSetPatchControlPointsEXT(
    const ApiCallInfo& callInfo, args::CmdSetPatchControlPointsEXT& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetPatchControlPointsEXT(callInfo, args);

    CREATE_COMMAND_BUFFER_INSTANCE_ID();

    statements.InsertStateDynamicPatchControlPoints(
        this->block_index_, commandBufferRecordingId, args.patchControlPoints
    );
}

void VulkanSqliteConsumerExt::Process_vkCmdSetLogicOpEXT(const ApiCallInfo& callInfo, args::CmdSetLogicOpEXT& args)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetLogicOpEXT(callInfo, args);

    CREATE_COMMAND_BUFFER_INSTANCE_ID();

    statements.InsertStateDynamicLogicOp(this->block_index_, commandBufferRecordingId, args.logicOp);
}

void VulkanSqliteConsumerExt::Process_vkCmdSetColorWriteEnableEXT(
    const ApiCallInfo& callInfo, args::CmdSetColorWriteEnableEXT& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetColorWriteEnableEXT(callInfo, args);

    CREATE_COMMAND_BUFFER_INSTANCE_ID();

    auto [enablesValid, enables, enablesCount] = GetPointerArray(&args.pColorWriteEnables);
    if (!enablesValid)
    {
        LOG_CMD_WARNING("Failed to insert dynamic color write enables, invalid pColorWriteEnables");
        return;
    }

    for (uint32_t i = 0; i < enablesCount; ++i)
    {
        const VkBool32 enable = enables[i];
        statements.InsertStateDynamicColorWriteEnable(this->block_index_, commandBufferRecordingId, i, enable);
    }
}

void VulkanSqliteConsumerExt::Process_vkCmdSetLineStipple(const ApiCallInfo& callInfo, args::CmdSetLineStipple& args)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetLineStipple(callInfo, args);

    LogUnsupportedDynamicState(VK_DYNAMIC_STATE_LINE_STIPPLE);
}

void VulkanSqliteConsumerExt::Process_vkCmdSetLineStippleKHR(
    const ApiCallInfo& callInfo, args::CmdSetLineStippleKHR& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetLineStippleKHR(callInfo, args);

    LogUnsupportedDynamicState(VK_DYNAMIC_STATE_LINE_STIPPLE);
}

void VulkanSqliteConsumerExt::Process_vkCmdSetLineStippleEXT(
    const ApiCallInfo& callInfo, args::CmdSetLineStippleEXT& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetLineStippleEXT(callInfo, args);

    LogUnsupportedDynamicState(VK_DYNAMIC_STATE_LINE_STIPPLE);
}

void VulkanSqliteConsumerExt::Process_vkCmdSetFragmentShadingRateKHR(
    const ApiCallInfo& callInfo, args::CmdSetFragmentShadingRateKHR& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetFragmentShadingRateKHR(callInfo, args);

    LogUnsupportedDynamicState(VK_DYNAMIC_STATE_FRAGMENT_SHADING_RATE_KHR);
}

void VulkanSqliteConsumerExt::Process_vkCmdSetFragmentShadingRateEnumNV(
    const ApiCallInfo& callInfo, args::CmdSetFragmentShadingRateEnumNV& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetFragmentShadingRateEnumNV(callInfo, args);

    LogUnsupportedDynamicState(VK_DYNAMIC_STATE_FRAGMENT_SHADING_RATE_KHR);
}

void VulkanSqliteConsumerExt::Process_vkCmdSetViewportWScalingNV(
    const ApiCallInfo& callInfo, args::CmdSetViewportWScalingNV& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetViewportWScalingNV(callInfo, args);

    LogUnsupportedDynamicState(VK_DYNAMIC_STATE_VIEWPORT_W_SCALING_NV);
}

void VulkanSqliteConsumerExt::Process_vkCmdSetDiscardRectangleEXT(
    const ApiCallInfo& callInfo, args::CmdSetDiscardRectangleEXT& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetDiscardRectangleEXT(callInfo, args);

    LogUnsupportedDynamicState(VK_DYNAMIC_STATE_DISCARD_RECTANGLE_EXT);
}

void VulkanSqliteConsumerExt::Process_vkCmdSetDiscardRectangleEnableEXT(
    const ApiCallInfo& callInfo, args::CmdSetDiscardRectangleEnableEXT& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetDiscardRectangleEnableEXT(callInfo, args);

    LogUnsupportedDynamicState(VK_DYNAMIC_STATE_DISCARD_RECTANGLE_ENABLE_EXT);
}

void VulkanSqliteConsumerExt::Process_vkCmdSetDiscardRectangleModeEXT(
    const ApiCallInfo& callInfo, args::CmdSetDiscardRectangleModeEXT& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetDiscardRectangleModeEXT(callInfo, args);

    LogUnsupportedDynamicState(VK_DYNAMIC_STATE_DISCARD_RECTANGLE_MODE_EXT);
}

void VulkanSqliteConsumerExt::Process_vkCmdSetSampleLocationsEXT(
    const ApiCallInfo& callInfo, args::CmdSetSampleLocationsEXT& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetSampleLocationsEXT(callInfo, args);

    LogUnsupportedDynamicState(VK_DYNAMIC_STATE_SAMPLE_LOCATIONS_EXT);
}

void VulkanSqliteConsumerExt::Process_vkCmdSetViewportShadingRatePaletteNV(
    const ApiCallInfo& callInfo, args::CmdSetViewportShadingRatePaletteNV& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetViewportShadingRatePaletteNV(callInfo, args);

    LogUnsupportedDynamicState(VK_DYNAMIC_STATE_VIEWPORT_SHADING_RATE_PALETTE_NV);
}

void VulkanSqliteConsumerExt::Process_vkCmdSetCoarseSampleOrderNV(
    const ApiCallInfo& callInfo, args::CmdSetCoarseSampleOrderNV& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetCoarseSampleOrderNV(callInfo, args);

    LogUnsupportedDynamicState(VK_DYNAMIC_STATE_VIEWPORT_COARSE_SAMPLE_ORDER_NV);
}

void VulkanSqliteConsumerExt::Process_vkCmdSetExclusiveScissorEnableNV(
    const ApiCallInfo& callInfo, args::CmdSetExclusiveScissorEnableNV& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetExclusiveScissorEnableNV(callInfo, args);

    LogUnsupportedDynamicState(VK_DYNAMIC_STATE_EXCLUSIVE_SCISSOR_ENABLE_NV);
}

void VulkanSqliteConsumerExt::Process_vkCmdSetExclusiveScissorNV(
    const ApiCallInfo& callInfo, args::CmdSetExclusiveScissorNV& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetExclusiveScissorNV(callInfo, args);

    LogUnsupportedDynamicState(VK_DYNAMIC_STATE_EXCLUSIVE_SCISSOR_NV);
}

void VulkanSqliteConsumerExt::Process_vkCmdSetDepthClampEnableEXT(
    const ApiCallInfo& callInfo, args::CmdSetDepthClampEnableEXT& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetDepthClampEnableEXT(callInfo, args);

    LogUnsupportedDynamicState(VK_DYNAMIC_STATE_DEPTH_CLAMP_ENABLE_EXT);
}

void VulkanSqliteConsumerExt::Process_vkCmdSetPolygonModeEXT(
    const ApiCallInfo& callInfo, args::CmdSetPolygonModeEXT& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetPolygonModeEXT(callInfo, args);

    LogUnsupportedDynamicState(VK_DYNAMIC_STATE_POLYGON_MODE_EXT);
}

void VulkanSqliteConsumerExt::Process_vkCmdSetRasterizationSamplesEXT(
    const ApiCallInfo& callInfo, args::CmdSetRasterizationSamplesEXT& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetRasterizationSamplesEXT(callInfo, args);

    LogUnsupportedDynamicState(VK_DYNAMIC_STATE_RASTERIZATION_SAMPLES_EXT);
}

void VulkanSqliteConsumerExt::Process_vkCmdSetSampleMaskEXT(
    const ApiCallInfo& callInfo, args::CmdSetSampleMaskEXT& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetSampleMaskEXT(callInfo, args);

    LogUnsupportedDynamicState(VK_DYNAMIC_STATE_SAMPLE_MASK_EXT);
}

void VulkanSqliteConsumerExt::Process_vkCmdSetAlphaToCoverageEnableEXT(
    const ApiCallInfo& callInfo, args::CmdSetAlphaToCoverageEnableEXT& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetAlphaToCoverageEnableEXT(callInfo, args);

    LogUnsupportedDynamicState(VK_DYNAMIC_STATE_ALPHA_TO_COVERAGE_ENABLE_EXT);
}

void VulkanSqliteConsumerExt::Process_vkCmdSetAlphaToOneEnableEXT(
    const ApiCallInfo& callInfo, args::CmdSetAlphaToOneEnableEXT& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetAlphaToOneEnableEXT(callInfo, args);

    LogUnsupportedDynamicState(VK_DYNAMIC_STATE_ALPHA_TO_ONE_ENABLE_EXT);
}

void VulkanSqliteConsumerExt::Process_vkCmdSetLogicOpEnableEXT(
    const ApiCallInfo& callInfo, args::CmdSetLogicOpEnableEXT& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetLogicOpEnableEXT(callInfo, args);

    LogUnsupportedDynamicState(VK_DYNAMIC_STATE_LOGIC_OP_ENABLE_EXT);
}

void VulkanSqliteConsumerExt::Process_vkCmdSetColorBlendEnableEXT(
    const ApiCallInfo& callInfo, args::CmdSetColorBlendEnableEXT& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetColorBlendEnableEXT(callInfo, args);

    LogUnsupportedDynamicState(VK_DYNAMIC_STATE_COLOR_BLEND_ENABLE_EXT);
}

void VulkanSqliteConsumerExt::Process_vkCmdSetColorBlendEquationEXT(
    const ApiCallInfo& callInfo, args::CmdSetColorBlendEquationEXT& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetColorBlendEquationEXT(callInfo, args);

    LogUnsupportedDynamicState(VK_DYNAMIC_STATE_COLOR_BLEND_EQUATION_EXT);
}

void VulkanSqliteConsumerExt::Process_vkCmdSetColorWriteMaskEXT(
    const ApiCallInfo& callInfo, args::CmdSetColorWriteMaskEXT& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetColorWriteMaskEXT(callInfo, args);

    LogUnsupportedDynamicState(VK_DYNAMIC_STATE_COLOR_WRITE_MASK_EXT);
}

void VulkanSqliteConsumerExt::Process_vkCmdSetTessellationDomainOriginEXT(
    const ApiCallInfo& callInfo, args::CmdSetTessellationDomainOriginEXT& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetTessellationDomainOriginEXT(callInfo, args);

    LogUnsupportedDynamicState(VK_DYNAMIC_STATE_TESSELLATION_DOMAIN_ORIGIN_EXT);
}

void VulkanSqliteConsumerExt::Process_vkCmdSetRasterizationStreamEXT(
    const ApiCallInfo& callInfo, args::CmdSetRasterizationStreamEXT& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetRasterizationStreamEXT(callInfo, args);

    LogUnsupportedDynamicState(VK_DYNAMIC_STATE_RASTERIZATION_STREAM_EXT);
}

void VulkanSqliteConsumerExt::Process_vkCmdSetConservativeRasterizationModeEXT(
    const ApiCallInfo& callInfo, args::CmdSetConservativeRasterizationModeEXT& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetConservativeRasterizationModeEXT(callInfo, args);

    LogUnsupportedDynamicState(VK_DYNAMIC_STATE_CONSERVATIVE_RASTERIZATION_MODE_EXT);
}

void VulkanSqliteConsumerExt::Process_vkCmdSetExtraPrimitiveOverestimationSizeEXT(
    const ApiCallInfo& callInfo, args::CmdSetExtraPrimitiveOverestimationSizeEXT& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetExtraPrimitiveOverestimationSizeEXT(callInfo, args);

    LogUnsupportedDynamicState(VK_DYNAMIC_STATE_EXTRA_PRIMITIVE_OVERESTIMATION_SIZE_EXT);
}

void VulkanSqliteConsumerExt::Process_vkCmdSetDepthClipEnableEXT(
    const ApiCallInfo& callInfo, args::CmdSetDepthClipEnableEXT& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetDepthClipEnableEXT(callInfo, args);

    LogUnsupportedDynamicState(VK_DYNAMIC_STATE_DEPTH_CLIP_ENABLE_EXT);
}

void VulkanSqliteConsumerExt::Process_vkCmdSetSampleLocationsEnableEXT(
    const ApiCallInfo& callInfo, args::CmdSetSampleLocationsEnableEXT& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetSampleLocationsEnableEXT(callInfo, args);

    LogUnsupportedDynamicState(VK_DYNAMIC_STATE_SAMPLE_LOCATIONS_ENABLE_EXT);
}

void VulkanSqliteConsumerExt::Process_vkCmdSetColorBlendAdvancedEXT(
    const ApiCallInfo& callInfo, args::CmdSetColorBlendAdvancedEXT& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetColorBlendAdvancedEXT(callInfo, args);

    LogUnsupportedDynamicState(VK_DYNAMIC_STATE_COLOR_BLEND_ADVANCED_EXT);
}

void VulkanSqliteConsumerExt::Process_vkCmdSetProvokingVertexModeEXT(
    const ApiCallInfo& callInfo, args::CmdSetProvokingVertexModeEXT& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetProvokingVertexModeEXT(callInfo, args);

    LogUnsupportedDynamicState(VK_DYNAMIC_STATE_PROVOKING_VERTEX_MODE_EXT);
}

void VulkanSqliteConsumerExt::Process_vkCmdSetLineRasterizationModeEXT(
    const ApiCallInfo& callInfo, args::CmdSetLineRasterizationModeEXT& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetLineRasterizationModeEXT(callInfo, args);

    LogUnsupportedDynamicState(VK_DYNAMIC_STATE_LINE_RASTERIZATION_MODE_EXT);
}

void VulkanSqliteConsumerExt::Process_vkCmdSetLineStippleEnableEXT(
    const ApiCallInfo& callInfo, args::CmdSetLineStippleEnableEXT& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetLineStippleEnableEXT(callInfo, args);

    LogUnsupportedDynamicState(VK_DYNAMIC_STATE_LINE_STIPPLE_ENABLE_EXT);
}

void VulkanSqliteConsumerExt::Process_vkCmdSetDepthClipNegativeOneToOneEXT(
    const ApiCallInfo& callInfo, args::CmdSetDepthClipNegativeOneToOneEXT& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetDepthClipNegativeOneToOneEXT(callInfo, args);

    LogUnsupportedDynamicState(VK_DYNAMIC_STATE_DEPTH_CLIP_NEGATIVE_ONE_TO_ONE_EXT);
}

void VulkanSqliteConsumerExt::Process_vkCmdSetViewportWScalingEnableNV(
    const ApiCallInfo& callInfo, args::CmdSetViewportWScalingEnableNV& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetViewportWScalingEnableNV(callInfo, args);

    LogUnsupportedDynamicState(VK_DYNAMIC_STATE_VIEWPORT_W_SCALING_ENABLE_NV);
}

void VulkanSqliteConsumerExt::Process_vkCmdSetViewportSwizzleNV(
    const ApiCallInfo& callInfo, args::CmdSetViewportSwizzleNV& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetViewportSwizzleNV(callInfo, args);

    LogUnsupportedDynamicState(VK_DYNAMIC_STATE_VIEWPORT_SWIZZLE_NV);
}

void VulkanSqliteConsumerExt::Process_vkCmdSetCoverageToColorEnableNV(
    const ApiCallInfo& callInfo, args::CmdSetCoverageToColorEnableNV& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetCoverageToColorEnableNV(callInfo, args);

    LogUnsupportedDynamicState(VK_DYNAMIC_STATE_COVERAGE_TO_COLOR_ENABLE_NV);
}

void VulkanSqliteConsumerExt::Process_vkCmdSetCoverageToColorLocationNV(
    const ApiCallInfo& callInfo, args::CmdSetCoverageToColorLocationNV& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetCoverageToColorLocationNV(callInfo, args);

    LogUnsupportedDynamicState(VK_DYNAMIC_STATE_COVERAGE_TO_COLOR_LOCATION_NV);
}

void VulkanSqliteConsumerExt::Process_vkCmdSetCoverageModulationModeNV(
    const ApiCallInfo& callInfo, args::CmdSetCoverageModulationModeNV& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetCoverageModulationModeNV(callInfo, args);

    LogUnsupportedDynamicState(VK_DYNAMIC_STATE_COVERAGE_MODULATION_MODE_NV);
}

void VulkanSqliteConsumerExt::Process_vkCmdSetCoverageModulationTableEnableNV(
    const ApiCallInfo& callInfo, args::CmdSetCoverageModulationTableEnableNV& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetCoverageModulationTableEnableNV(callInfo, args);

    LogUnsupportedDynamicState(VK_DYNAMIC_STATE_COVERAGE_MODULATION_TABLE_ENABLE_NV);
}

void VulkanSqliteConsumerExt::Process_vkCmdSetCoverageModulationTableNV(
    const ApiCallInfo& callInfo, args::CmdSetCoverageModulationTableNV& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetCoverageModulationTableNV(callInfo, args);

    LogUnsupportedDynamicState(VK_DYNAMIC_STATE_COVERAGE_MODULATION_TABLE_NV);
}

void VulkanSqliteConsumerExt::Process_vkCmdSetShadingRateImageEnableNV(
    const ApiCallInfo& callInfo, args::CmdSetShadingRateImageEnableNV& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetShadingRateImageEnableNV(callInfo, args);

    LogUnsupportedDynamicState(VK_DYNAMIC_STATE_SHADING_RATE_IMAGE_ENABLE_NV);
}

void VulkanSqliteConsumerExt::Process_vkCmdSetRepresentativeFragmentTestEnableNV(
    const ApiCallInfo& callInfo, args::CmdSetRepresentativeFragmentTestEnableNV& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetRepresentativeFragmentTestEnableNV(callInfo, args);

    LogUnsupportedDynamicState(VK_DYNAMIC_STATE_REPRESENTATIVE_FRAGMENT_TEST_ENABLE_NV);
}

void VulkanSqliteConsumerExt::Process_vkCmdSetCoverageReductionModeNV(
    const ApiCallInfo& callInfo, args::CmdSetCoverageReductionModeNV& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetCoverageReductionModeNV(callInfo, args);

    LogUnsupportedDynamicState(VK_DYNAMIC_STATE_COVERAGE_REDUCTION_MODE_NV);
}

void VulkanSqliteConsumerExt::Process_vkCmdSetDepthClampRangeEXT(
    const ApiCallInfo& callInfo, args::CmdSetDepthClampRangeEXT& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetDepthClampRangeEXT(callInfo, args);

    LogUnsupportedDynamicState(VK_DYNAMIC_STATE_DEPTH_CLAMP_RANGE_EXT);
}

void VulkanSqliteConsumerExt::Process_vkCmdSetAttachmentFeedbackLoopEnableEXT(
    const ApiCallInfo& callInfo, args::CmdSetAttachmentFeedbackLoopEnableEXT& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetAttachmentFeedbackLoopEnableEXT(callInfo, args);

    LogUnsupportedDynamicState(VK_DYNAMIC_STATE_ATTACHMENT_FEEDBACK_LOOP_ENABLE_EXT);
}

void VulkanSqliteConsumerExt::Process_vkCmdSetRayTracingPipelineStackSizeKHR(
    const ApiCallInfo& callInfo, args::CmdSetRayTracingPipelineStackSizeKHR& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetRayTracingPipelineStackSizeKHR(callInfo, args);

    LogUnsupportedDynamicState(VK_DYNAMIC_STATE_RAY_TRACING_PIPELINE_STACK_SIZE_KHR);
}

void VulkanSqliteConsumerExt::Process_vkCmdSetComputeOccupancyPriorityNV(
    const ApiCallInfo& callInfo, args::CmdSetComputeOccupancyPriorityNV& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetComputeOccupancyPriorityNV(callInfo, args);

    LogUnsupportedDynamicState("vkCmdSetComputeOccupancyPriorityNV");
}

void VulkanSqliteConsumerExt::Process_vkCmdSetPrimitiveRestartIndexEXT(
    const ApiCallInfo& callInfo, args::CmdSetPrimitiveRestartIndexEXT& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetPrimitiveRestartIndexEXT(callInfo, args);

    LogUnsupportedDynamicState("vkCmdSetPrimitiveRestartIndexEXT");
}

void VulkanSqliteConsumerExt::Process_vkCmdSetDispatchParametersARM(
    const ApiCallInfo& callInfo, args::CmdSetDispatchParametersARM& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdSetDispatchParametersARM(callInfo, args);

    LogUnsupportedDynamicState("vkCmdSetDispatchParametersARM");
}

void VulkanSqliteConsumerExt::Process_vkCreateAccelerationStructureKHR(
    const ApiCallInfo& callInfo, args::CreateAccelerationStructureKHR& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCreateAccelerationStructureKHR(callInfo, args);

    auto [accelStrucValid, accelStruct] = GetHandle(&args.pAccelerationStructure);
    if (!accelStrucValid)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to create acceleration structure, invalid pAccelerationStructure handle");
        }
        return;
    }

    auto [createInfoValid, createInfo] = GetMetaStructPointer(&args.pCreateInfo);
    if (!createInfoValid)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to create acceleration structure, invalid pCreateInfo");
        }
        return;
    }

    LogUnsupportedPNext(createInfo->pNext);

    auto& ci = *createInfo->decoded_value;

    statements.InsertAccelerationStructure(
        accelStruct,
        args.device,
        ci.createFlags,
        ci.type,
        createInfo->buffer,
        ci.offset,
        ci.size,
        ci.deviceAddress,
        this->block_index_
    );
}

void VulkanSqliteConsumerExt::Process_vkCreateAccelerationStructureNV(
    const ApiCallInfo& callInfo, args::CreateAccelerationStructureNV& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCreateAccelerationStructureNV(callInfo, args);

    auto [accelStrucValid, accelStruct] = GetHandle(&args.pAccelerationStructure);
    if (!accelStrucValid)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to create acceleration structure, invalid pAccelerationStructure handle");
        }
        return;
    }

    auto [createInfoValid, createInfo] = GetMetaStructPointer(&args.pCreateInfo);
    if (!createInfoValid)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to create acceleration structure, invalid pCreateInfo");
        }
        return;
    }

    LogUnsupportedPNext(createInfo->pNext);

    auto& ci = *createInfo->decoded_value;

    statements.InsertAccelerationStructureNv(
        accelStruct,
        args.device,
        ci.info.flags,
        ci.info.type,
        ci.compactedSize,
        ci.info.instanceCount,
        this->block_index_
    );

    // TODO parse geometries
}

void VulkanSqliteConsumerExt::Process_vkDestroyAccelerationStructureKHR(
    const ApiCallInfo& callInfo, args::DestroyAccelerationStructureKHR& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkDestroyAccelerationStructureKHR(callInfo, args);

    if (auto id = context.ExtractId(
            args.accelerationStructure,
            context.accelerationStructureHandleToId,
            "accelerationStructure",
            this->block_index_
        ))
    {
        statements.DestroyObject(statements.destroyAccelerationStructureUpdateStatement, this->block_index_, *id);
    }
}

void VulkanSqliteConsumerExt::Process_vkDestroyAccelerationStructureNV(
    const ApiCallInfo& callInfo, args::DestroyAccelerationStructureNV& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkDestroyAccelerationStructureNV(callInfo, args);

    if (auto id = context.ExtractId(
            args.accelerationStructure,
            context.accelerationStructureNvHandleToId,
            "accelerationStructure",
            this->block_index_
        ))
    {
        statements.DestroyObject(statements.destroyAccelerationStructureNvUpdateStatement, this->block_index_, *id);
    }
}

void VulkanSqliteConsumerExt::ProcessVkAccelerationStructureBuildGeometryInfo(
    const int64_t buildId,
    StructPointerDecoder<Decoded_VkAccelerationStructureBuildGeometryInfoKHR>* pInfos,
    StructPointerDecoder<Decoded_VkAccelerationStructureBuildRangeInfoKHR*>* ppBuildRangeInfos
)
{
    auto [infosValid, infos, infosCount] = GetMetaStructArray(pInfos);
    if (infosValid)
    {
        for (size_t i = 0; i < infosCount; ++i)
        {
            auto& info = infos[i];
            auto type = info.decoded_value->type;
            auto flags = info.decoded_value->flags;
            auto mode = info.decoded_value->mode;
            auto srcAccelStruct = info.srcAccelerationStructure;
            auto dstAccelStruct = info.dstAccelerationStructure;
            auto scratchData = info.decoded_value->scratchData;
            auto infoId = statements.InsertAccelerationStructureBuildGeometryInfo(
                buildId, i, type, flags, mode, srcAccelStruct, dstAccelStruct, scratchData
            );

            auto [geometriesValid, geometries, geometriesCount] = GetMetaStructArray(info.pGeometries);
            if (geometriesValid)
            {
                for (size_t j = 0; j < geometriesCount; ++j)
                {
                    ProcessVkAccelerationStructureGeometry(infoId, j, geometries[j]);
                }
            }

            if (HasData(info.ppGeometries))
            {
                if (geometriesValid)
                {
                    // The spec allows only one of the two, and storing both would write each idx twice.
                    GFXRECON_SQLITE_LOG_WARNING_AT(
                        this->block_index_,
                        "Acceleration structure build info %zu has both pGeometries and ppGeometries; ignoring "
                        "ppGeometries",
                        i
                    );
                }
                else
                {
                    ProcessVkAccelerationStructureGeometryPointers(infoId, i, info.ppGeometries);
                }
            }
            ProcessVkAccelerationStructureBuildRangeInfo(infoId, ppBuildRangeInfos, i);
        }
    }
}

void VulkanSqliteConsumerExt::ProcessVkAccelerationStructureGeometryPointers(
    const int64_t infoId,
    size_t infoIndex,
    StructPointerDecoder<Decoded_VkAccelerationStructureGeometryKHR*>* ppGeometries
)
{
    // ppGeometries is an array of pointers to one geometry each, and the build info is already selected, so
    // the outer dimension counts geometries rather than build infos.
    auto [geometriesValid, geometries, geometriesCount] = GetMetaStructArray2DOuter(ppGeometries);
    if (!geometriesValid)
    {
        return;
    }

    for (size_t j = 0; j < geometriesCount; ++j)
    {
        // A geometry that was not recorded leaves a gap in idx rather than shifting the later ones down, so
        // each stored geometry keeps its position in ppGeometries.
        const size_t innerCount = (geometries[j] != nullptr) ? ppGeometries->GetInnerLength(j) : 0;
        if (innerCount == 0)
        {
            GFXRECON_SQLITE_LOG_WARNING_AT(
                this->block_index_,
                "Acceleration structure build info %zu: ppGeometries[%zu] was not recorded; no geometry stored at "
                "that index",
                infoIndex,
                j
            );
            continue;
        }
        if (innerCount > 1)
        {
            // Each ppGeometries element points at exactly one geometry.
            GFXRECON_SQLITE_LOG_WARNING_AT(
                this->block_index_,
                "Acceleration structure build info %zu: ppGeometries[%zu] has %zu geometries; storing only the first",
                infoIndex,
                j,
                innerCount
            );
        }
        ProcessVkAccelerationStructureGeometry(infoId, j, geometries[j][0]);
    }
}

void VulkanSqliteConsumerExt::ProcessVkAccelerationStructureGeometry(
    const int64_t infoId, size_t geometryIndex, const Decoded_VkAccelerationStructureGeometryKHR& geometry
)
{
    std::optional<int64_t> triangleDataId = std::nullopt;
    std::optional<int64_t> aabbDataId = std::nullopt;
    std::optional<int64_t> instanceDataId = std::nullopt;

    auto geometryType = geometry.decoded_value->geometryType;
    switch (geometryType)
    {
        case VK_GEOMETRY_TYPE_TRIANGLES_KHR:
        {
            triangleDataId =
                statements.InsertAccelerationStructureBuildTriangleData(geometry.decoded_value->geometry.triangles);
            break;
        }
        case VK_GEOMETRY_TYPE_AABBS_KHR:
        {
            aabbDataId =
                statements.InsertAccelerationStructureBuildAABBData(geometry.decoded_value->geometry.aabbs);
            break;
        }
        case VK_GEOMETRY_TYPE_INSTANCES_KHR:
        {
            instanceDataId =
                statements.InsertAccelerationStructureBuildInstanceData(geometry.decoded_value->geometry.instances);
            break;
        }
        default:
            // do nothing
            break;
    }

    auto geometryFlags = geometry.decoded_value->flags;
    statements.InsertAccelerationStructureBuildGeometry(
        infoId, geometryIndex, geometryType, geometryFlags, triangleDataId, aabbDataId, instanceDataId
    );
}

void VulkanSqliteConsumerExt::ProcessVkAccelerationStructureBuildRangeInfo(
    const int64_t infoId,
    StructPointerDecoder<Decoded_VkAccelerationStructureBuildRangeInfoKHR*>* ppRangeInfos,
    size_t infoIndex
)
{
    auto [infoEntriesValid, infoEntries, infoEntriesCount] = GetMetaStructArray2D(ppRangeInfos, infoIndex);
    if (infoEntriesValid)
    {
        for (size_t i = 0; i < infoEntriesCount; ++i)
        {
            auto& infoEntry = infoEntries[i];
            auto primCount = infoEntry.decoded_value->primitiveCount;
            auto primOffset = infoEntry.decoded_value->primitiveOffset;
            auto firstVert = infoEntry.decoded_value->firstVertex;
            auto transOffset = infoEntry.decoded_value->transformOffset;
            statements.InsertAccelerationStructureBuildRangeInfo(
                infoId, i, primCount, primOffset, firstVert, transOffset
            );
        }
    }
}

void VulkanSqliteConsumerExt::Process_vkBuildAccelerationStructuresKHR(
    const ApiCallInfo& callInfo, args::BuildAccelerationStructuresKHR& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkBuildAccelerationStructuresKHR(callInfo, args);

    auto buildId = statements.InsertAccelerationStructureBuild(
        args.device, args.deferredOperation, std::nullopt, this->block_index_
    );

    ProcessVkAccelerationStructureBuildGeometryInfo(buildId, &args.pInfos, &args.ppBuildRangeInfos);
}

void VulkanSqliteConsumerExt::Process_vkCmdBuildAccelerationStructuresKHR(
    const ApiCallInfo& callInfo, args::CmdBuildAccelerationStructuresKHR& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdBuildAccelerationStructuresKHR(callInfo, args);

    auto buildId =
        statements.InsertAccelerationStructureBuild(std::nullopt, std::nullopt, args.commandBuffer, this->block_index_);

    ProcessVkAccelerationStructureBuildGeometryInfo(buildId, &args.pInfos, &args.ppBuildRangeInfos);
}

void VulkanSqliteConsumerExt::ProcessVulkanBuildAccelerationStructuresCommand(
    format::HandleId device,
    uint32_t infoCount,
    StructPointerDecoder<Decoded_VkAccelerationStructureBuildGeometryInfoKHR>* pInfos,
    StructPointerDecoder<Decoded_VkAccelerationStructureBuildRangeInfoKHR*>* ppRangeInfos
)
{
    // The base class has no implementation for this meta command — insert the apiEventId ourselves
    const auto functionId = statements.InsertFunctionName("BuildAccelerationStructures");
    statements.InsertMetaApiEvent(this->block_index_, functionId, context.currentFrame);

    auto buildId = statements.InsertAccelerationStructureBuild(device, std::nullopt, std::nullopt, this->block_index_);

    ProcessVkAccelerationStructureBuildGeometryInfo(buildId, pInfos, ppRangeInfos);
}

void VulkanSqliteConsumerExt::Process_vkCopyAccelerationStructureKHR(
    const ApiCallInfo& callInfo, args::CopyAccelerationStructureKHR& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCopyAccelerationStructureKHR(callInfo, args);

    auto [infoValid, info] = GetMetaStructPointer(&args.pInfo);
    if (infoValid)
    {
        statements.InsertAccelerationStructureCopy(
            args.device,
            args.deferredOperation,
            std::nullopt,
            info->src,
            info->dst,
            std::nullopt,
            std::nullopt,
            info->decoded_value->mode,
            this->block_index_
        );
    }
}

void VulkanSqliteConsumerExt::Process_vkCopyAccelerationStructureToMemoryKHR(
    const ApiCallInfo& callInfo, args::CopyAccelerationStructureToMemoryKHR& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCopyAccelerationStructureToMemoryKHR(callInfo, args);

    auto [infoValid, info] = GetMetaStructPointer(&args.pInfo);
    if (infoValid)
    {
        statements.InsertAccelerationStructureCopy(
            args.device,
            args.deferredOperation,
            std::nullopt,
            info->src,
            std::nullopt,
            std::nullopt,
            info->decoded_value->dst,
            info->decoded_value->mode,
            this->block_index_
        );
    }
}

void VulkanSqliteConsumerExt::Process_vkCopyMemoryToAccelerationStructureKHR(
    const ApiCallInfo& callInfo, args::CopyMemoryToAccelerationStructureKHR& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCopyMemoryToAccelerationStructureKHR(callInfo, args);

    auto [infoValid, info] = GetMetaStructPointer(&args.pInfo);
    if (infoValid)
    {
        statements.InsertAccelerationStructureCopy(
            args.device,
            args.deferredOperation,
            std::nullopt,
            std::nullopt,
            info->dst,
            info->decoded_value->src,
            std::nullopt,
            info->decoded_value->mode,
            this->block_index_
        );
    }
}

void VulkanSqliteConsumerExt::Process_vkCmdCopyAccelerationStructureKHR(
    const ApiCallInfo& callInfo, args::CmdCopyAccelerationStructureKHR& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdCopyAccelerationStructureKHR(callInfo, args);

    auto [infoValid, info] = GetMetaStructPointer(&args.pInfo);
    if (infoValid)
    {
        statements.InsertAccelerationStructureCopy(
            std::nullopt,
            std::nullopt,
            args.commandBuffer,
            info->src,
            info->dst,
            std::nullopt,
            std::nullopt,
            info->decoded_value->mode,
            this->block_index_
        );
    }
}

void VulkanSqliteConsumerExt::Process_vkCmdCopyAccelerationStructureToMemoryKHR(
    const ApiCallInfo& callInfo, args::CmdCopyAccelerationStructureToMemoryKHR& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdCopyAccelerationStructureToMemoryKHR(callInfo, args);

    auto [infoValid, info] = GetMetaStructPointer(&args.pInfo);
    if (infoValid)
    {
        statements.InsertAccelerationStructureCopy(
            std::nullopt,
            std::nullopt,
            args.commandBuffer,
            info->src,
            std::nullopt,
            std::nullopt,
            info->decoded_value->dst,
            info->decoded_value->mode,
            this->block_index_
        );
    }
}

void VulkanSqliteConsumerExt::Process_vkCmdCopyMemoryToAccelerationStructureKHR(
    const ApiCallInfo& callInfo, args::CmdCopyMemoryToAccelerationStructureKHR& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdCopyMemoryToAccelerationStructureKHR(callInfo, args);

    auto [infoValid, info] = GetMetaStructPointer(&args.pInfo);
    if (infoValid)
    {
        statements.InsertAccelerationStructureCopy(
            std::nullopt,
            std::nullopt,
            args.commandBuffer,
            std::nullopt,
            info->dst,
            info->decoded_value->src,
            std::nullopt,
            info->decoded_value->mode,
            this->block_index_
        );
    }
}

void VulkanSqliteConsumerExt::ProcessVulkanCopyAccelerationStructuresCommand(
    format::HandleId device, StructPointerDecoder<Decoded_VkCopyAccelerationStructureInfoKHR>* copyInfos
)
{
    // The base class has no implementation for this meta command — insert the apiEventId ourselves
    const auto functionId = statements.InsertFunctionName("CopyAccelerationStructures");
    statements.InsertMetaApiEvent(this->block_index_, functionId, context.currentFrame);

    auto [infosValid, infos, infosCount] = GetMetaStructArray(copyInfos);
    if (infosValid)
    {
        for (size_t i = 0; i < infosCount; ++i)
        {
            auto& info = infos[i];
            statements.InsertAccelerationStructureCopy(
                device,
                std::nullopt,
                std::nullopt,
                info.src,
                info.dst,
                std::nullopt,
                std::nullopt,
                info.decoded_value->mode,
                this->block_index_
            );
        }
    }
}

void VulkanSqliteConsumerExt::Process_vkCreateDeferredOperationKHR(
    const ApiCallInfo& callInfo, args::CreateDeferredOperationKHR& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCreateDeferredOperationKHR(callInfo, args);

    auto [operationValid, operation] = GetHandle(&args.pDeferredOperation);
    if (!operationValid)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to create deferred operation, invalid pDeferredOperation handle");
        }
        return;
    }

    statements.InsertDeferredOperation(operation, args.device, this->block_index_);
}

void VulkanSqliteConsumerExt::Process_vkDestroyDeferredOperationKHR(
    const ApiCallInfo& callInfo, args::DestroyDeferredOperationKHR& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkDestroyDeferredOperationKHR(callInfo, args);

    if (auto id =
            context.ExtractId(args.operation, context.deferredOperationHandleToId, "operation", this->block_index_))
    {
        statements.DestroyObject(statements.destroyDeferredOperationUpdateStatement, this->block_index_, *id);
    }
}

void VulkanSqliteConsumerExt::Process_vkCreatePipelineBinariesKHR(
    const ApiCallInfo& callInfo, args::CreatePipelineBinariesKHR& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCreatePipelineBinariesKHR(callInfo, args);

    auto [binariesValid, binaries] = GetMetaStructPointer(&args.pBinaries);
    if (!binariesValid)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to create pipeline binaries, invalid pBinaries structure");
        }
        return;
    }

    LogUnsupportedPNext(binaries->pNext);

    auto [createInfoValid, createInfo] = GetMetaStructPointer(&args.pCreateInfo);
    if (!createInfoValid)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to create pipeline binaries, invalid pCreateInfo");
        }
        return;
    }

    LogUnsupportedPNext(createInfo->pNext);

    // keys and data structure can be NULL
    uint64_t keysCount = 0;
    uint64_t datasCount = 0;
    const gfxrecon::decode::Decoded_VkPipelineBinaryKeyKHR* keysArray = nullptr;
    const gfxrecon::decode::Decoded_VkPipelineBinaryDataKHR* datasArray = nullptr;
    auto [keysAndDataValid, keysAndData] = GetMetaStructPointer(createInfo->pKeysAndDataInfo);
    if (keysAndDataValid)
    {
        auto [keysValid, keys, keyCount] = GetMetaStructArray(keysAndData->pPipelineBinaryKeys);
        if (keysValid)
        {
            keysArray = keys;
            keysCount = keyCount;
        }
        auto [datasValid, datas, dataCount] = GetMetaStructArray(keysAndData->pPipelineBinaryData);
        if (datasValid)
        {
            datasArray = datas;
            datasCount = dataCount;
        }
    }

    // sourcePipelineId is set from pCreateInfo->pipeline only when that member is non-NULL (the "pipeline is a
    // handle" path). Per the spec (VUID VkPipelineBinaryCreateInfoKHR-pKeysAndDataInfo-09619) exactly one of
    // pipeline / pKeysAndDataInfo / pPipelineCreateInfo is non-NULL, so on the pKeysAndDataInfo and
    // pPipelineCreateInfo paths pipeline is VK_NULL_HANDLE and there is no source pipeline handle to record.
    auto [pipelineBinariesValid, pipelineBinaries, pipelineBinaryCount] = GetHandleArray(&binaries->pPipelineBinaries);

    // A failed create (e.g. VK_ERROR_OUT_OF_HOST_MEMORY) may still record a non-empty pPipelineBinaries whose
    // handles are null/garbage; return early so nothing reaches pipelineBinaryHandleToId and a failed call does
    // not log a spurious "Failed to find pipeline" warning for a handle that produced no binaries.
    if ((args.result != VK_SUCCESS && args.result != VK_INCOMPLETE) || !pipelineBinariesValid)
    {
        return;
    }

    std::optional<int64_t> sourcePipelineId = std::nullopt;
    if (createInfo->pipeline != format::kNullHandleId)
    {
        auto pipelineIter = context.pipelineHandleToId.find(ToInt64(createInfo->pipeline));
        if (pipelineIter == context.pipelineHandleToId.end())
        {
            LOG_CMD_WARNING("Failed to find pipeline with handle %" PRIu64 ", setting foreign key to NULL",
                            createInfo->pipeline);
        }
        else
        {
            sourcePipelineId = pipelineIter->second;
        }
    }

    for (size_t i = 0; i < pipelineBinaryCount; ++i)
    {
        auto pipelineBinary = pipelineBinaries[i];
        // A null handle was never a real binary; skip it rather than recording it.
        if (pipelineBinary == format::kNullHandleId)
        {
            continue;
        }
        uint32_t keySize = 0;
        size_t dataSize = 0;
        if (keysAndDataValid)
        {
            if (i < keysCount)
            {
                keySize = keysArray[i].decoded_value->keySize;
                // TODO handle key (byte array)
            }
            if (i < datasCount)
            {
                dataSize = datasArray[i].decoded_value->dataSize;
                // TODO handle data (void* to binary data)
            }
        }

        statements.InsertPipelineBinary(
            pipelineBinary, args.device, keySize, dataSize, sourcePipelineId, this->block_index_
        );
    }
}

void VulkanSqliteConsumerExt::Process_vkDestroyPipelineBinaryKHR(
    const ApiCallInfo& callInfo, args::DestroyPipelineBinaryKHR& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkDestroyPipelineBinaryKHR(callInfo, args);

    if (auto id = context.ExtractId(
            args.pipelineBinary, context.pipelineBinaryHandleToId, "pipelineBinary", this->block_index_
        ))
    {
        statements.DestroyObject(statements.destroyPipelineBinaryUpdateStatement, this->block_index_, *id);
    }
}

void VulkanSqliteConsumerExt::Process_vkCreateVideoSessionKHR(
    const ApiCallInfo& callInfo, args::CreateVideoSessionKHR& args
)
{
    VulkanSqliteConsumer::Process_vkCreateVideoSessionKHR(callInfo, args);

    auto [videoSessionValid, videoSession] = GetHandle(&args.pVideoSession);
    if (!videoSessionValid)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to create video session, invalid pVideoSession handle");
        }
        return;
    }

    auto [createInfoValid, createInfo] = GetMetaStructPointer(&args.pCreateInfo);
    if (!createInfoValid)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to create video session, invalid pCreateInfo");
        }
        return;
    }

    LogUnsupportedPNext(createInfo->pNext);

    auto& ci = *createInfo->decoded_value;

    auto [profileValid, profile] = GetMetaStructPointer(createInfo->pVideoProfile);
    if (!profileValid)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to create video session, invalid pVideoProfile");
        }
        return;
    }

    auto [stdHeaderValid, stdHeader] = GetMetaStructPointer(createInfo->pStdHeaderVersion);
    if (!stdHeaderValid)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to create video session, invalid pStdHeaderVersion");
        }
        return;
    }

    auto& profileCi = *profile->decoded_value;
    auto& stdHeaderCi = *stdHeader->decoded_value;

    statements.InsertVideoSession(
        videoSession,
        args.device,
        ci.queueFamilyIndex,
        ci.flags,
        profileCi.videoCodecOperation,
        profileCi.chromaSubsampling,
        profileCi.lumaBitDepth,
        profileCi.chromaBitDepth,
        ci.pictureFormat,
        createInfo->maxCodedExtent->decoded_value->width,
        createInfo->maxCodedExtent->decoded_value->height,
        ci.referencePictureFormat,
        ci.maxDpbSlots,
        ci.maxActiveReferencePictures,
        stdHeaderCi.extensionName,
        stdHeaderCi.specVersion,
        this->block_index_
    );
}

void VulkanSqliteConsumerExt::Process_vkDestroyVideoSessionKHR(
    const ApiCallInfo& callInfo, args::DestroyVideoSessionKHR& args
)
{
    VulkanSqliteConsumer::Process_vkDestroyVideoSessionKHR(callInfo, args);

    if (auto id =
            context.ExtractId(args.videoSession, context.videoSessionHandleToId, "videoSession", this->block_index_))
    {
        statements.DestroyObject(statements.destroyVideoSessionUpdateStatement, this->block_index_, *id);
    }
}

void VulkanSqliteConsumerExt::Process_vkCreateVideoSessionParametersKHR(
    const ApiCallInfo& callInfo, args::CreateVideoSessionParametersKHR& args
)
{
    VulkanSqliteConsumer::Process_vkCreateVideoSessionParametersKHR(callInfo, args);

    auto [paramsValid, params] = GetHandle(&args.pVideoSessionParameters);
    if (!paramsValid)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to create video session parameters, invalid pVideoSessionParameters handle");
        }
        return;
    }

    auto [createInfoValid, createInfo] = GetMetaStructPointer(&args.pCreateInfo);
    if (!createInfoValid)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to create video session parameters, invalid pCreateInfo");
        }
        return;
    }

    LogUnsupportedPNext(createInfo->pNext);

    auto& ci = *createInfo->decoded_value;

    auto videoSessionId = context.GetVideoSessionId(createInfo->videoSession);
    if (!videoSessionId.has_value())
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING(
                "Failed to create video session parameters, failed to find video session with handle %" PRIu64,
                createInfo->videoSession
            );
        }
        return;
    }

    auto templateId = context.GetVideoSessionParametersId(createInfo->videoSessionParametersTemplate, true);

    statements.InsertVideoSessionParameters(
        params, args.device, ci.flags, templateId, *videoSessionId, this->block_index_
    );
}

void VulkanSqliteConsumerExt::Process_vkDestroyVideoSessionParametersKHR(
    const ApiCallInfo& callInfo, args::DestroyVideoSessionParametersKHR& args
)
{
    VulkanSqliteConsumer::Process_vkDestroyVideoSessionParametersKHR(callInfo, args);

    if (auto id = context.ExtractId(
            args.videoSessionParameters,
            context.videoSessionParametersHandleToId,
            "videoSessionParameters",
            this->block_index_
        ))
    {
        statements.DestroyObject(statements.destroyVideoSessionParametersUpdateStatement, this->block_index_, *id);
    }
}

void VulkanSqliteConsumerExt::Process_vkCreateIndirectCommandsLayoutEXT(
    const ApiCallInfo& callInfo, args::CreateIndirectCommandsLayoutEXT& args
)
{
    VulkanSqliteConsumer::Process_vkCreateIndirectCommandsLayoutEXT(callInfo, args);

    auto [layoutValid, layout] = GetHandle(&args.pIndirectCommandsLayout);
    if (!layoutValid)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to create indirect commands layout, invalid pIndirectCommandsLayout handle");
        }
        return;
    }

    auto [createInfoValid, createInfo] = GetMetaStructPointer(&args.pCreateInfo);
    if (!createInfoValid)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to create indirect commands layout, invalid pCreateInfo");
        }
        return;
    }

    LogUnsupportedPNext(createInfo->pNext);

    auto& ci = *createInfo->decoded_value;

    // TODO: Support pTokens members (union-typed binary data, see Process_vkCreatePipelineBinariesKHR for reference)

    auto pipelineLayoutId = context.GetPipelineLayoutId(createInfo->pipelineLayout, true);

    statements.InsertIndirectCommandsLayout(
        layout,
        args.device,
        ci.flags,
        ci.shaderStages,
        ci.indirectStride,
        pipelineLayoutId,
        ci.tokenCount,
        this->block_index_
    );
}

void VulkanSqliteConsumerExt::Process_vkDestroyIndirectCommandsLayoutEXT(
    const ApiCallInfo& callInfo, args::DestroyIndirectCommandsLayoutEXT& args
)
{
    VulkanSqliteConsumer::Process_vkDestroyIndirectCommandsLayoutEXT(callInfo, args);

    if (auto id = context.ExtractId(
            args.indirectCommandsLayout,
            context.indirectCommandsLayoutHandleToId,
            "indirectCommandsLayout",
            this->block_index_
        ))
    {
        statements.DestroyObject(statements.destroyIndirectCommandsLayoutUpdateStatement, this->block_index_, *id);
    }
}

void VulkanSqliteConsumerExt::Process_vkCreateMicromapEXT(const ApiCallInfo& callInfo, args::CreateMicromapEXT& args)
{
    VulkanSqliteConsumer::Process_vkCreateMicromapEXT(callInfo, args);

    auto [micromapValid, micromap] = GetHandle(&args.pMicromap);
    if (!micromapValid)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to create micromap, invalid pMicromap handle");
        }
        return;
    }

    auto [createInfoValid, createInfo] = GetMetaStructPointer(&args.pCreateInfo);
    if (!createInfoValid)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to create micromap, invalid pCreateInfo");
        }
        return;
    }

    LogUnsupportedPNext(createInfo->pNext);

    auto& ci = *createInfo->decoded_value;

    auto bufferId = context.GetBufferId(createInfo->buffer, true);

    statements.InsertMicromap(
        micromap,
        args.device,
        ci.createFlags,
        bufferId,
        ci.offset,
        ci.size,
        ci.type,
        ci.deviceAddress,
        this->block_index_
    );
}

void VulkanSqliteConsumerExt::Process_vkDestroyMicromapEXT(const ApiCallInfo& callInfo, args::DestroyMicromapEXT& args)
{
    VulkanSqliteConsumer::Process_vkDestroyMicromapEXT(callInfo, args);

    if (auto id = context.ExtractId(args.micromap, context.micromapHandleToId, "micromap", this->block_index_))
    {
        statements.DestroyObject(statements.destroyMicromapUpdateStatement, this->block_index_, *id);
    }
}

void VulkanSqliteConsumerExt::Process_vkCreateOpticalFlowSessionNV(
    const ApiCallInfo& callInfo, args::CreateOpticalFlowSessionNV& args
)
{
    VulkanSqliteConsumer::Process_vkCreateOpticalFlowSessionNV(callInfo, args);

    auto [sessionValid, session] = GetHandle(&args.pSession);
    if (!sessionValid)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to create optical flow session, invalid pSession handle");
        }
        return;
    }

    auto [createInfoValid, createInfo] = GetMetaStructPointer(&args.pCreateInfo);
    if (!createInfoValid)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to create optical flow session, invalid pCreateInfo");
        }
        return;
    }

    LogUnsupportedPNext(createInfo->pNext);

    auto& ci = *createInfo->decoded_value;

    statements.InsertOpticalFlowSession(
        session,
        args.device,
        ci.width,
        ci.height,
        ci.imageFormat,
        ci.flowVectorFormat,
        ci.costFormat,
        ci.outputGridSize,
        ci.hintGridSize,
        ci.performanceLevel,
        ci.flags,
        this->block_index_
    );
}

void VulkanSqliteConsumerExt::Process_vkDestroyOpticalFlowSessionNV(
    const ApiCallInfo& callInfo, args::DestroyOpticalFlowSessionNV& args
)
{
    VulkanSqliteConsumer::Process_vkDestroyOpticalFlowSessionNV(callInfo, args);

    if (auto id = context.ExtractId(
            args.session, context.opticalFlowSessionHandleToId, "opticalFlowSession", this->block_index_
        ))
    {
        statements.DestroyObject(statements.destroyOpticalFlowSessionUpdateStatement, this->block_index_, *id);
    }
}

void VulkanSqliteConsumerExt::Process_vkCreateDataGraphPipelinesARM(
    const ApiCallInfo& callInfo, args::CreateDataGraphPipelinesARM& args
)
{
    VulkanSqliteConsumer::Process_vkCreateDataGraphPipelinesARM(callInfo, args);

    auto [pipelinesValid, pipelines, pipelineCount] = GetHandleArray(&args.pPipelines);
    if (!pipelinesValid)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to create data graph pipeline, invalid pPipelines array");
        }
        return;
    }

    auto [createInfosValid, createInfos, createInfosCount] = GetMetaStructArray(&args.pCreateInfos);
    if (!createInfosValid)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to create data graph pipeline, invalid pCreateInfos struct array");
        }
        return;
    }

    auto deviceId = context.GetDeviceId(args.device);

    for (size_t i = 0; i < pipelineCount; ++i)
    {
        auto& createInfo = createInfos[i];

        auto pipelineFlags = createInfo.decoded_value->flags;

        const Decoded_VkPipelineCreationFeedbackCreateInfo* feedbackCreateInfo = nullptr;
        auto pnext = createInfo.pNext;
        while (pnext != nullptr)
        {
            auto header = reinterpret_cast<const VulkanMetaStructHeader*>(pnext->GetMetaStructPointer());
            if (*header->sType == gfxrecon::util::GetSType<VkPipelineCreationFeedbackCreateInfo>())
            {
                feedbackCreateInfo = reinterpret_cast<const Decoded_VkPipelineCreationFeedbackCreateInfo*>(header);
            }
            else
            {
                LogUnsupportedPNext(*header->sType);
            }

            pnext = header->pNext;
        }
        auto feedback = ReadPipelineCreationFeedback(feedbackCreateInfo);

        // DataGraph pipelines do not support pipeline derivatives
        const std::optional<int64_t> basePipeline = std::nullopt;

        auto pipelineLayout = context.GetPipelineLayoutId(createInfo.layout, /*allowNull=*/true);

        auto pipeline = pipelines[i];
        auto pipelineHandle = ToInt64(pipeline);
        auto pipelineId = statements.InsertPipelineDataGraph(
            pipelineHandle,
            deviceId,
            pipelineFlags,
            basePipeline,
            pipelineLayout,
            feedback.pipelineFlags,
            feedback.pipelineDuration,
            this->block_index_
        );

        auto infoId = statements.InsertDataGraphPipelineInfo(pipelineId);

        auto [resourceInfosValid, resourceInfos, resourceInfosCount] = GetMetaStructArray(createInfo.pResourceInfos);
        if (resourceInfosValid)
        {
            for (uint32_t j = 0; j < resourceInfosCount; ++j)
            {
                auto& ri = *resourceInfos[j].decoded_value;
                statements.InsertDataGraphPipelineResourceInfo(
                    infoId, j, ri.descriptorSet, ri.binding, ri.arrayElement
                );
            }
        }
    }
}

void VulkanSqliteConsumerExt::Process_vkCreateDataGraphPipelineSessionARM(
    const ApiCallInfo& callInfo, args::CreateDataGraphPipelineSessionARM& args
)
{
    VulkanSqliteConsumer::Process_vkCreateDataGraphPipelineSessionARM(callInfo, args);

    if (args.result != VK_SUCCESS)
    {
        return;
    }

    auto [sessionValid, session] = GetHandle(&args.pSession);
    if (!sessionValid)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to create data graph pipeline session, invalid session handle");
        }
        return;
    }

    auto [createInfoValid, createInfo] = GetMetaStructPointer(&args.pCreateInfo);
    if (!createInfoValid)
    {
        if (args.result == VK_SUCCESS)
        {
            LOG_CMD_WARNING("Failed to create data graph pipeline session, invalid pCreateInfo");
        }
        return;
    }

    LogUnsupportedPNext(createInfo->pNext);

    auto& ci = *createInfo->decoded_value;
    auto deviceId = context.GetDeviceId(args.device);

    auto pipelineIter = context.pipelineHandleToId.find(ToInt64(createInfo->dataGraphPipeline));
    if (pipelineIter == context.pipelineHandleToId.end())
    {
        LOG_CMD_WARNING(
            "Failed to find data graph pipeline for session with handle %" PRIu64, createInfo->dataGraphPipeline
        );
        return;
    }

    statements.InsertDataGraphPipelineSession(
        ToInt64(session), deviceId, ci.flags, pipelineIter->second, this->block_index_
    );
}

void VulkanSqliteConsumerExt::Process_vkDestroyDataGraphPipelineSessionARM(
    const ApiCallInfo& callInfo, args::DestroyDataGraphPipelineSessionARM& args
)
{
    VulkanSqliteConsumer::Process_vkDestroyDataGraphPipelineSessionARM(callInfo, args);

    if (auto id = context.ExtractId(
            args.session, context.dataGraphPipelineSessionHandleToId, "dataGraphPipelineSession", this->block_index_
        ))
    {
        statements.DestroyObject(statements.destroyDataGraphPipelineSessionUpdateStatement, this->block_index_, *id);
    }
}

void VulkanSqliteConsumerExt::Process_vkCmdDispatchDataGraphARM(
    const ApiCallInfo& callInfo, args::CmdDispatchDataGraphARM& args
)
{
    VulkanSqliteConsumer::Process_vkCmdDispatchDataGraphARM(callInfo, args);

    auto commandBufferRecordingIter = context.commandBufferHandleToRecordingId.find(ToInt64(args.commandBuffer));
    if (commandBufferRecordingIter == context.commandBufferHandleToRecordingId.end())
    {
        GFXRECON_SQLITE_LOG_WARNING_AT(
            this->block_index_,
            "Failed to insert data graph dispatch recording, failed to find command buffer recording for handle "
            "%" PRIi64,
            args.commandBuffer
        );
        return;
    }

    auto sessionId = context.GetDataGraphPipelineSessionId(args.session, /*allowNull=*/true);
    auto cmdDataGraphDispatchRecordingId = statements.InsertCmdDataGraphDispatchRecording(
        this->block_index_, sessionId, commandBufferRecordingIter->second
    );

    // TODO: Expose dispatch info flags in dispatch recording info
    auto [dispatchInfoValid, dispatchInfo] = GetMetaStructPointer(&args.pInfo);
    if (dispatchInfoValid && dispatchInfo)
    {
        statements.InsertCmdDataGraphDispatchRecordingInfo(
            cmdDataGraphDispatchRecordingId, dispatchInfo->decoded_value->flags
        );
    }

    context.InvalidateDynamicStates(commandBufferRecordingIter->second, VK_PIPELINE_BIND_POINT_DATA_GRAPH_ARM, {});
}

//////// TODO These were added as custom handled functions by the export JSON consumer
//////// Determine if we still need to perform custom implementation when handling
//////// these calls
void VulkanSqliteConsumerExt::Process_vkCmdBuildAccelerationStructuresIndirectKHR(
    const ApiCallInfo& callInfo, args::CmdBuildAccelerationStructuresIndirectKHR& args
)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdBuildAccelerationStructuresIndirectKHR(callInfo, args);

    /*
    // TODO need to figure out how to pack the custom structs into the db
    // needs acceleration structure table?
    WriteApiCallToFile(callInfo, "vkCmdBuildAccelerationStructuresIndirectKHR", [&](nlohmann::ordered_json
    &function)
                        {
        auto& args = function[NameArgs()];
        HandleToJson(args["commandBuffer"], args.commandBuffer, json_options_);
        FieldToJson(args["infoCount"], args.infoCount, json_options_);
        FieldToJson(args["pInfos"], &args.pInfos, json_options_);
        FieldToJson(args["pIndirectDeviceAddresses"], &args.pIndirectDeviceAddresses, json_options_);
        FieldToJson(args["pIndirectStrides"], &args.pIndirectStrides, json_options_);

        auto infos                     = args.pInfos ? args.pInfos->GetPointer() : nullptr;
        auto max_primitive_counts      = args.ppMaxPrimitiveCounts ? args.ppMaxPrimitiveCounts->GetPointer() : nullptr;
        auto max_primitive_counts_json = args["ppMaxPrimitiveCounts"];

        for (uint32_t i = 0; i < args.infoCount; ++i)
        {
            auto element = max_primitive_counts_json[i];
            FieldToJson(max_primitive_counts_json[i], max_primitive_counts[i], infos[i].geometryCount,
    json_options_); } });
    */
}

void VulkanSqliteConsumerExt::Process_vkCmdPushConstants(const ApiCallInfo& callInfo, args::CmdPushConstants& args)
{
    // generate the base apiEvents database entries
    VulkanSqliteConsumer::Process_vkCmdPushConstants(callInfo, args);

    // TODO need to figure out how to pack the custom structs into the db
    // May want to update existing push constants values or have table of
    // push constant changes
    /*
    WriteApiCallToFile(callInfo, "vkCmdPushConstants", [&](nlohmann::ordered_json &function)
                        {
        auto& args = function[NameArgs()];
        HandleToJson(args["commandBuffer"], commandBuffer, json_options_);
        HandleToJson(args["layout"], layout, json_options_);
        FieldToJson(VkShaderStageFlags_t(), args["stageFlags"], stageFlags, json_options_);
        FieldToJson(args["offset"], offset, json_options_);
        FieldToJson(args["size"], size, json_options_);
        FieldToJson(args["pValues"], pValues, json_options_);
        if (pValues->IsNull())
        {
            args["pValues"] = nullptr;
        }
        else if (json_options_.dump_binaries)
        {
            auto        decodedData = pValues->GetPointer();
            auto        dataSize    = pValues->GetLength();
            std::string filename     = GenerateFilename("pushconstants.bin");
            std::string basename     = gfxrecon::util::filepath::Join(json_options_.data_sub_dir, filename);
            std::string filepath     = gfxrecon::util::filepath::Join(json_options_.root_dir, basename);
            if (WriteBinaryFile(filepath, dataSize, decodedData))
            {
                FieldToJson(args["pValues"], basename, json_options_);
            }
            else
            {
                FieldToJson(args["pValues"], "Unable to write file", json_options_);
            }
        }
        else
        {
            FieldToJson(args["pValues"], "[Binary data]", json_options_);
        } });
    */
}

// Transfer command utility functions
void VulkanSqliteConsumerExt::ProcessTransferCommandBufferCopy(
    format::HandleId commandBuffer,
    format::HandleId srcBuffer,
    format::HandleId dstBuffer,
    uint32_t regionCount,
    StructPointerDecoder<Decoded_VkBufferCopy>* pRegions
)
{
    auto instanceId =
        statements.InsertTransferCommand(this->block_index_, context.GetCommandBufferRecordingId(commandBuffer));

    statements.UpdateTransferCommandBufferCopy(
        instanceId, context.GetBufferId(srcBuffer), context.GetBufferId(dstBuffer)
    );

    // Insert region data
    if (pRegions != nullptr && pRegions->GetPointer() != nullptr)
    {
        auto srcBufferId = context.GetBufferId(srcBuffer);
        auto dstBufferId = context.GetBufferId(dstBuffer);

        for (uint32_t i = 0; i < regionCount; ++i)
        {
            const auto& region = pRegions->GetPointer()[i];
            statements.InsertTransferCommandRegionBufferCopy(
                instanceId,
                i, // regionIndex
                srcBufferId.value(),
                dstBufferId.value(),
                region
            );
        }
    }
}

void VulkanSqliteConsumerExt::ProcessTransferCommandBufferCopy2(
    format::HandleId commandBuffer, StructPointerDecoder<Decoded_VkCopyBufferInfo2>* pCopyBufferInfo
)
{
    auto [infoValid, info] = GetMetaStructPointer(pCopyBufferInfo);
    if (infoValid)
    {
        auto instanceId =
            statements.InsertTransferCommand(this->block_index_, context.GetCommandBufferRecordingId(commandBuffer));

        statements.UpdateTransferCommandBufferCopy(
            instanceId, context.GetBufferId(info->srcBuffer), context.GetBufferId(info->dstBuffer)
        );

        // Insert region data from pRegions in VkCopyBufferInfo2
        if (info->pRegions != nullptr && info->pRegions->GetPointer() != nullptr && info->decoded_value != nullptr)
        {
            auto srcBufferId = context.GetBufferId(info->srcBuffer);
            auto dstBufferId = context.GetBufferId(info->dstBuffer);
            uint32_t regionCount = info->decoded_value->regionCount;

            for (uint32_t i = 0; i < regionCount; ++i)
            {
                const auto& region = info->pRegions->GetPointer()[i];
                statements.InsertTransferCommandRegionBufferCopy(
                    instanceId,
                    i, // regionIndex
                    srcBufferId.value(),
                    dstBufferId.value(),
                    VkBufferCopy{ region.srcOffset, region.dstOffset, region.size }
                );
            }
        }
    }
}

void VulkanSqliteConsumerExt::ProcessTransferCommandImageCopy(
    format::HandleId commandBuffer,
    format::HandleId srcImage,
    VkImageLayout srcImageLayout,
    format::HandleId dstImage,
    VkImageLayout dstImageLayout,
    uint32_t regionCount,
    StructPointerDecoder<Decoded_VkImageCopy>* pRegions
)
{
    auto instanceId =
        statements.InsertTransferCommand(this->block_index_, context.GetCommandBufferRecordingId(commandBuffer));

    statements.UpdateTransferCommandImageCopy(
        instanceId, context.GetImageId(srcImage), context.GetImageId(dstImage), srcImageLayout, dstImageLayout
    );

    // Insert region data
    if (pRegions != nullptr && pRegions->GetPointer() != nullptr)
    {
        auto srcImageId = context.GetImageId(srcImage);
        auto dstImageId = context.GetImageId(dstImage);

        for (uint32_t i = 0; i < regionCount; ++i)
        {
            const auto& region = pRegions->GetPointer()[i];
            statements.InsertTransferCommandRegionImageCopy(
                instanceId,
                i, // regionIndex
                srcImageId.value(),
                dstImageId.value(),
                region.srcSubresource.baseArrayLayer,
                region.srcSubresource.layerCount,
                region.srcSubresource.mipLevel,
                region.dstSubresource.baseArrayLayer,
                region.dstSubresource.layerCount,
                region.dstSubresource.mipLevel,
                region.srcOffset.x,   // srcOffsetX
                region.srcOffset.y,   // srcOffsetY
                region.srcOffset.z,   // srcOffsetZ
                region.dstOffset.x,   // dstOffsetX
                region.dstOffset.y,   // dstOffsetY
                region.dstOffset.z,   // dstOffsetZ
                region.extent.width,  // srcExtentWidth
                region.extent.height, // srcExtentHeight
                region.extent.depth,  // srcExtentDepth
                region.extent.width,  // dstExtentWidth
                region.extent.height, // dstExtentHeight
                region.extent.depth   // dstExtentDepth
            );
        }
    }
}

void VulkanSqliteConsumerExt::ProcessTransferCommandImageCopy2(
    format::HandleId commandBuffer, StructPointerDecoder<Decoded_VkCopyImageInfo2>* pCopyImageInfo
)
{
    auto [infoValid, info] = GetMetaStructPointer(pCopyImageInfo);
    if (infoValid)
    {
        auto instanceId =
            statements.InsertTransferCommand(this->block_index_, context.GetCommandBufferRecordingId(commandBuffer));

        statements.UpdateTransferCommandImageCopy(
            instanceId,
            context.GetImageId(info->srcImage),
            context.GetImageId(info->dstImage),
            info->decoded_value->srcImageLayout,
            info->decoded_value->dstImageLayout
        );

        // Insert region data from pRegions in VkCopyImageInfo2
        if (info->pRegions != nullptr && info->pRegions->GetPointer() != nullptr && info->decoded_value != nullptr)
        {
            auto srcImageId = context.GetImageId(info->srcImage);
            auto dstImageId = context.GetImageId(info->dstImage);
            uint32_t regionCount = info->decoded_value->regionCount;

            for (uint32_t i = 0; i < regionCount; ++i)
            {
                const auto& region = info->pRegions->GetPointer()[i];
                statements.InsertTransferCommandRegionImageCopy(
                    instanceId,
                    i, // regionIndex
                    srcImageId.value(),
                    dstImageId.value(),
                    region.srcSubresource.baseArrayLayer,
                    region.srcSubresource.layerCount,
                    region.srcSubresource.mipLevel,
                    region.dstSubresource.baseArrayLayer,
                    region.dstSubresource.layerCount,
                    region.dstSubresource.mipLevel,
                    region.srcOffset.x,   // srcOffsetX
                    region.srcOffset.y,   // srcOffsetY
                    region.srcOffset.z,   // srcOffsetZ
                    region.dstOffset.x,   // dstOffsetX
                    region.dstOffset.y,   // dstOffsetY
                    region.dstOffset.z,   // dstOffsetZ
                    region.extent.width,  // srcExtentWidth
                    region.extent.height, // srcExtentHeight
                    region.extent.depth,  // srcExtentDepth
                    region.extent.width,  // dstExtentWidth
                    region.extent.height, // dstExtentHeight
                    region.extent.depth   // dstExtentDepth
                );
            }
        }
    }
}

void VulkanSqliteConsumerExt::ProcessTransferCommandBufferToImage(
    format::HandleId commandBuffer,
    format::HandleId srcBuffer,
    format::HandleId dstImage,
    VkImageLayout dstImageLayout,
    uint32_t regionCount,
    StructPointerDecoder<Decoded_VkBufferImageCopy>* pRegions
)
{
    auto instanceId =
        statements.InsertTransferCommand(this->block_index_, context.GetCommandBufferRecordingId(commandBuffer));

    statements.UpdateTransferCommandBufferToImage(
        instanceId, context.GetBufferId(srcBuffer), context.GetImageId(dstImage), dstImageLayout
    );

    // Insert region data
    if (pRegions != nullptr && pRegions->GetPointer() != nullptr)
    {
        auto srcBufferId = context.GetBufferId(srcBuffer);
        auto dstImageId = context.GetImageId(dstImage);

        for (uint32_t i = 0; i < regionCount; ++i)
        {
            const auto& region = pRegions->GetPointer()[i];
            statements.InsertTransferCommandRegionBufferImageCopy(
                instanceId,
                i, // regionIndex
                srcBufferId.value(),
                dstImageId.value(),
                1, // isBufferSource (buffer→image)
                region.bufferOffset,
                region.imageSubresource.baseArrayLayer,
                region.imageSubresource.layerCount,
                region.imageSubresource.mipLevel,
                region.imageOffset.x,
                region.imageOffset.y,
                region.imageOffset.z,
                region.imageExtent.width,
                region.imageExtent.height,
                region.imageExtent.depth
            );
        }
    }
}

void VulkanSqliteConsumerExt::ProcessTransferCommandBufferToImage2(
    format::HandleId commandBuffer, StructPointerDecoder<Decoded_VkCopyBufferToImageInfo2>* pCopyBufferToImageInfo
)
{
    auto [infoValid, info] = GetMetaStructPointer(pCopyBufferToImageInfo);
    if (infoValid)
    {
        auto instanceId =
            statements.InsertTransferCommand(this->block_index_, context.GetCommandBufferRecordingId(commandBuffer));

        statements.UpdateTransferCommandBufferToImage(
            instanceId,
            context.GetBufferId(info->srcBuffer),
            context.GetImageId(info->dstImage),
            info->decoded_value->dstImageLayout
        );

        // Insert region data from pRegions in VkCopyBufferToImageInfo2
        if (info->pRegions != nullptr && info->pRegions->GetPointer() != nullptr && info->decoded_value != nullptr)
        {
            auto srcBufferId = context.GetBufferId(info->srcBuffer);
            auto dstImageId = context.GetImageId(info->dstImage);
            uint32_t regionCount = info->decoded_value->regionCount;

            for (uint32_t i = 0; i < regionCount; ++i)
            {
                const auto& region = info->pRegions->GetPointer()[i];
                statements.InsertTransferCommandRegionBufferImageCopy(
                    instanceId,
                    i, // regionIndex
                    srcBufferId.value(),
                    dstImageId.value(),
                    1, // isBufferSource (buffer→image)
                    region.bufferOffset,
                    region.imageSubresource.baseArrayLayer,
                    region.imageSubresource.layerCount,
                    region.imageSubresource.mipLevel,
                    region.imageOffset.x,
                    region.imageOffset.y,
                    region.imageOffset.z,
                    region.imageExtent.width,
                    region.imageExtent.height,
                    region.imageExtent.depth
                );
            }
        }
    }
}

void VulkanSqliteConsumerExt::ProcessTransferCommandImageToBuffer(
    format::HandleId commandBuffer,
    format::HandleId srcImage,
    VkImageLayout srcImageLayout,
    format::HandleId dstBuffer,
    uint32_t regionCount,
    StructPointerDecoder<Decoded_VkBufferImageCopy>* pRegions
)
{
    auto instanceId =
        statements.InsertTransferCommand(this->block_index_, context.GetCommandBufferRecordingId(commandBuffer));

    statements.UpdateTransferCommandImageToBuffer(
        instanceId, context.GetImageId(srcImage), context.GetBufferId(dstBuffer), srcImageLayout
    );

    // Insert region data
    if (pRegions != nullptr && pRegions->GetPointer() != nullptr)
    {
        auto srcImageId = context.GetImageId(srcImage);
        auto dstBufferId = context.GetBufferId(dstBuffer);

        for (uint32_t i = 0; i < regionCount; ++i)
        {
            const auto& region = pRegions->GetPointer()[i];
            statements.InsertTransferCommandRegionBufferImageCopy(
                instanceId,
                i, // regionIndex
                dstBufferId.value(),
                srcImageId.value(),
                0, // isBufferSource (image→buffer)
                region.bufferOffset,
                region.imageSubresource.baseArrayLayer,
                region.imageSubresource.layerCount,
                region.imageSubresource.mipLevel,
                region.imageOffset.x,
                region.imageOffset.y,
                region.imageOffset.z,
                region.imageExtent.width,
                region.imageExtent.height,
                region.imageExtent.depth
            );
        }
    }
}

void VulkanSqliteConsumerExt::ProcessTransferCommandImageToBuffer2(
    format::HandleId commandBuffer, StructPointerDecoder<Decoded_VkCopyImageToBufferInfo2>* pCopyImageToBufferInfo
)
{
    auto [infoValid, info] = GetMetaStructPointer(pCopyImageToBufferInfo);
    if (infoValid)
    {
        auto instanceId =
            statements.InsertTransferCommand(this->block_index_, context.GetCommandBufferRecordingId(commandBuffer));

        statements.UpdateTransferCommandImageToBuffer(
            instanceId,
            context.GetImageId(info->srcImage),
            context.GetBufferId(info->dstBuffer),
            info->decoded_value->srcImageLayout
        );

        // Insert region data from pRegions in VkCopyImageToBufferInfo2
        if (info->pRegions != nullptr && info->pRegions->GetPointer() != nullptr && info->decoded_value != nullptr)
        {
            auto srcImageId = context.GetImageId(info->srcImage);
            auto dstBufferId = context.GetBufferId(info->dstBuffer);
            uint32_t regionCount = info->decoded_value->regionCount;

            for (uint32_t i = 0; i < regionCount; ++i)
            {
                const auto& region = info->pRegions->GetPointer()[i];
                statements.InsertTransferCommandRegionBufferImageCopy(
                    instanceId,
                    i, // regionIndex
                    dstBufferId.value(),
                    srcImageId.value(),
                    0, // isBufferSource (image→buffer)
                    region.bufferOffset,
                    region.imageSubresource.baseArrayLayer,
                    region.imageSubresource.layerCount,
                    region.imageSubresource.mipLevel,
                    region.imageOffset.x,
                    region.imageOffset.y,
                    region.imageOffset.z,
                    region.imageExtent.width,
                    region.imageExtent.height,
                    region.imageExtent.depth
                );
            }
        }
    }
}

void VulkanSqliteConsumerExt::ProcessTransferCommandBlit(
    format::HandleId commandBuffer,
    format::HandleId srcImage,
    VkImageLayout srcImageLayout,
    format::HandleId dstImage,
    VkImageLayout dstImageLayout,
    VkFilter filter,
    uint32_t regionCount,
    StructPointerDecoder<Decoded_VkImageBlit>* pRegions
)
{
    auto instanceId =
        statements.InsertTransferCommand(this->block_index_, context.GetCommandBufferRecordingId(commandBuffer));

    statements.UpdateTransferCommandBlit(
        instanceId, context.GetImageId(srcImage), context.GetImageId(dstImage), srcImageLayout, dstImageLayout, filter
    );

    // Insert region data
    if (pRegions != nullptr && pRegions->GetPointer() != nullptr)
    {
        auto srcImageId = context.GetImageId(srcImage);
        auto dstImageId = context.GetImageId(dstImage);

        for (uint32_t i = 0; i < regionCount; ++i)
        {
            const auto& region = pRegions->GetPointer()[i];

            // Calculate true min/max for source (handles flips)
            int32_t srcMinX = std::min(region.srcOffsets[0].x, region.srcOffsets[1].x);
            int32_t srcMinY = std::min(region.srcOffsets[0].y, region.srcOffsets[1].y);
            int32_t srcMinZ = std::min(region.srcOffsets[0].z, region.srcOffsets[1].z);
            int32_t srcMaxX = std::max(region.srcOffsets[0].x, region.srcOffsets[1].x);
            int32_t srcMaxY = std::max(region.srcOffsets[0].y, region.srcOffsets[1].y);
            int32_t srcMaxZ = std::max(region.srcOffsets[0].z, region.srcOffsets[1].z);

            // Calculate true min/max for destination (handles flips)
            int32_t dstMinX = std::min(region.dstOffsets[0].x, region.dstOffsets[1].x);
            int32_t dstMinY = std::min(region.dstOffsets[0].y, region.dstOffsets[1].y);
            int32_t dstMinZ = std::min(region.dstOffsets[0].z, region.dstOffsets[1].z);
            int32_t dstMaxX = std::max(region.dstOffsets[0].x, region.dstOffsets[1].x);
            int32_t dstMaxY = std::max(region.dstOffsets[0].y, region.dstOffsets[1].y);
            int32_t dstMaxZ = std::max(region.dstOffsets[0].z, region.dstOffsets[1].z);

            statements.InsertTransferCommandRegionImageCopy(
                instanceId,
                i, // regionIndex
                srcImageId.value(),
                dstImageId.value(),
                region.srcSubresource.baseArrayLayer,
                region.srcSubresource.layerCount,
                region.srcSubresource.mipLevel,
                region.dstSubresource.baseArrayLayer,
                region.dstSubresource.layerCount,
                region.dstSubresource.mipLevel,
                srcMinX,           // srcOffsetX
                srcMinY,           // srcOffsetY
                srcMinZ,           // srcOffsetZ
                dstMinX,           // dstOffsetX
                dstMinY,           // dstOffsetY
                dstMinZ,           // dstOffsetZ
                srcMaxX - srcMinX, // srcExtentWidth
                srcMaxY - srcMinY, // srcExtentHeight
                srcMaxZ - srcMinZ, // srcExtentDepth
                dstMaxX - dstMinX, // dstExtentWidth
                dstMaxY - dstMinY, // dstExtentHeight
                dstMaxZ - dstMinZ  // dstExtentDepth
            );
        }
    }
}

void VulkanSqliteConsumerExt::ProcessTransferCommandBlit2(
    format::HandleId commandBuffer, StructPointerDecoder<Decoded_VkBlitImageInfo2>* pBlitImageInfo
)
{
    auto [infoValid, info] = GetMetaStructPointer(pBlitImageInfo);
    if (infoValid)
    {
        auto instanceId =
            statements.InsertTransferCommand(this->block_index_, context.GetCommandBufferRecordingId(commandBuffer));

        statements.UpdateTransferCommandBlit(
            instanceId,
            context.GetImageId(info->srcImage),
            context.GetImageId(info->dstImage),
            info->decoded_value->srcImageLayout,
            info->decoded_value->dstImageLayout,
            info->decoded_value->filter
        );

        // Insert region data from pRegions in VkBlitImageInfo2
        if (info->pRegions != nullptr && info->pRegions->GetPointer() != nullptr && info->decoded_value != nullptr)
        {
            auto srcImageId = context.GetImageId(info->srcImage);
            auto dstImageId = context.GetImageId(info->dstImage);
            uint32_t regionCount = info->decoded_value->regionCount;

            for (uint32_t i = 0; i < regionCount; ++i)
            {
                const auto& region = info->pRegions->GetPointer()[i];

                // Calculate true min/max for source (handles flips)
                int32_t srcMinX = std::min(region.srcOffsets[0].x, region.srcOffsets[1].x);
                int32_t srcMinY = std::min(region.srcOffsets[0].y, region.srcOffsets[1].y);
                int32_t srcMinZ = std::min(region.srcOffsets[0].z, region.srcOffsets[1].z);
                int32_t srcMaxX = std::max(region.srcOffsets[0].x, region.srcOffsets[1].x);
                int32_t srcMaxY = std::max(region.srcOffsets[0].y, region.srcOffsets[1].y);
                int32_t srcMaxZ = std::max(region.srcOffsets[0].z, region.srcOffsets[1].z);

                // Calculate true min/max for destination (handles flips)
                int32_t dstMinX = std::min(region.dstOffsets[0].x, region.dstOffsets[1].x);
                int32_t dstMinY = std::min(region.dstOffsets[0].y, region.dstOffsets[1].y);
                int32_t dstMinZ = std::min(region.dstOffsets[0].z, region.dstOffsets[1].z);
                int32_t dstMaxX = std::max(region.dstOffsets[0].x, region.dstOffsets[1].x);
                int32_t dstMaxY = std::max(region.dstOffsets[0].y, region.dstOffsets[1].y);
                int32_t dstMaxZ = std::max(region.dstOffsets[0].z, region.dstOffsets[1].z);

                statements.InsertTransferCommandRegionImageCopy(
                    instanceId,
                    i, // regionIndex
                    srcImageId.value(),
                    dstImageId.value(),
                    region.srcSubresource.baseArrayLayer,
                    region.srcSubresource.layerCount,
                    region.srcSubresource.mipLevel,
                    region.dstSubresource.baseArrayLayer,
                    region.dstSubresource.layerCount,
                    region.dstSubresource.mipLevel,
                    srcMinX,           // srcOffsetX
                    srcMinY,           // srcOffsetY
                    srcMinZ,           // srcOffsetZ
                    dstMinX,           // dstOffsetX
                    dstMinY,           // dstOffsetY
                    dstMinZ,           // dstOffsetZ
                    srcMaxX - srcMinX, // srcExtentWidth
                    srcMaxY - srcMinY, // srcExtentHeight
                    srcMaxZ - srcMinZ, // srcExtentDepth
                    dstMaxX - dstMinX, // dstExtentWidth
                    dstMaxY - dstMinY, // dstExtentHeight
                    dstMaxZ - dstMinZ  // dstExtentDepth
                );
            }
        }
    }
}

void VulkanSqliteConsumerExt::ProcessTransferCommandResolve2(
    format::HandleId commandBuffer, StructPointerDecoder<Decoded_VkResolveImageInfo2>* pResolveImageInfo
)
{
    auto [infoValid, info] = GetMetaStructPointer(pResolveImageInfo);
    if (infoValid)
    {
        auto instanceId =
            statements.InsertTransferCommand(this->block_index_, context.GetCommandBufferRecordingId(commandBuffer));

        statements.UpdateTransferCommandImageCopy(
            instanceId,
            context.GetImageId(info->srcImage),
            context.GetImageId(info->dstImage),
            info->decoded_value->srcImageLayout,
            info->decoded_value->dstImageLayout
        );

        // Insert region data from pRegions in VkResolveImageInfo2
        if (info->pRegions != nullptr && info->pRegions->GetPointer() != nullptr && info->decoded_value != nullptr)
        {
            auto srcImageId = context.GetImageId(info->srcImage);
            auto dstImageId = context.GetImageId(info->dstImage);
            uint32_t regionCount = info->decoded_value->regionCount;

            for (uint32_t i = 0; i < regionCount; ++i)
            {
                const auto& region = info->pRegions->GetPointer()[i];
                statements.InsertTransferCommandRegionImageCopy(
                    instanceId,
                    i, // regionIndex
                    srcImageId.value(),
                    dstImageId.value(),
                    region.srcSubresource.baseArrayLayer,
                    region.srcSubresource.layerCount,
                    region.srcSubresource.mipLevel,
                    region.dstSubresource.baseArrayLayer,
                    region.dstSubresource.layerCount,
                    region.dstSubresource.mipLevel,
                    region.srcOffset.x,   // srcOffsetX
                    region.srcOffset.y,   // srcOffsetY
                    region.srcOffset.z,   // srcOffsetZ
                    region.dstOffset.x,   // dstOffsetX
                    region.dstOffset.y,   // dstOffsetY
                    region.dstOffset.z,   // dstOffsetZ
                    region.extent.width,  // srcExtentWidth
                    region.extent.height, // srcExtentHeight
                    region.extent.depth,  // srcExtentDepth
                    region.extent.width,  // dstExtentWidth
                    region.extent.height, // dstExtentHeight
                    region.extent.depth   // dstExtentDepth
                );
            }
        }
    }
}

// Transfer command implementations
void VulkanSqliteConsumerExt::Process_vkCmdCopyBuffer(const ApiCallInfo& callInfo, args::CmdCopyBuffer& args)
{
    VulkanSqliteConsumer::Process_vkCmdCopyBuffer(callInfo, args);
    ProcessTransferCommandBufferCopy(
        args.commandBuffer, args.srcBuffer, args.dstBuffer, args.regionCount, &args.pRegions
    );
}

void VulkanSqliteConsumerExt::Process_vkCmdCopyBuffer2(const ApiCallInfo& callInfo, args::CmdCopyBuffer2& args)
{
    VulkanSqliteConsumer::Process_vkCmdCopyBuffer2(callInfo, args);
    ProcessTransferCommandBufferCopy2(args.commandBuffer, &args.pCopyBufferInfo);
}

void VulkanSqliteConsumerExt::Process_vkCmdCopyBuffer2KHR(const ApiCallInfo& callInfo, args::CmdCopyBuffer2KHR& args)
{
    VulkanSqliteConsumer::Process_vkCmdCopyBuffer2KHR(callInfo, args);
    ProcessTransferCommandBufferCopy2(args.commandBuffer, &args.pCopyBufferInfo);
}

void VulkanSqliteConsumerExt::Process_vkCmdCopyImage(const ApiCallInfo& callInfo, args::CmdCopyImage& args)
{
    VulkanSqliteConsumer::Process_vkCmdCopyImage(callInfo, args);
    ProcessTransferCommandImageCopy(
        args.commandBuffer,
        args.srcImage,
        args.srcImageLayout,
        args.dstImage,
        args.dstImageLayout,
        args.regionCount,
        &args.pRegions
    );
}

void VulkanSqliteConsumerExt::Process_vkCmdCopyImage2(const ApiCallInfo& callInfo, args::CmdCopyImage2& args)
{
    VulkanSqliteConsumer::Process_vkCmdCopyImage2(callInfo, args);
    ProcessTransferCommandImageCopy2(args.commandBuffer, &args.pCopyImageInfo);
}

void VulkanSqliteConsumerExt::Process_vkCmdCopyImage2KHR(const ApiCallInfo& callInfo, args::CmdCopyImage2KHR& args)
{
    VulkanSqliteConsumer::Process_vkCmdCopyImage2KHR(callInfo, args);
    ProcessTransferCommandImageCopy2(args.commandBuffer, &args.pCopyImageInfo);
}

void VulkanSqliteConsumerExt::Process_vkCmdCopyBufferToImage(
    const ApiCallInfo& callInfo, args::CmdCopyBufferToImage& args
)
{
    VulkanSqliteConsumer::Process_vkCmdCopyBufferToImage(callInfo, args);
    ProcessTransferCommandBufferToImage(
        args.commandBuffer, args.srcBuffer, args.dstImage, args.dstImageLayout, args.regionCount, &args.pRegions
    );
}

void VulkanSqliteConsumerExt::Process_vkCmdCopyBufferToImage2(
    const ApiCallInfo& callInfo, args::CmdCopyBufferToImage2& args
)
{
    VulkanSqliteConsumer::Process_vkCmdCopyBufferToImage2(callInfo, args);
    ProcessTransferCommandBufferToImage2(args.commandBuffer, &args.pCopyBufferToImageInfo);
}

void VulkanSqliteConsumerExt::Process_vkCmdCopyBufferToImage2KHR(
    const ApiCallInfo& callInfo, args::CmdCopyBufferToImage2KHR& args
)
{
    VulkanSqliteConsumer::Process_vkCmdCopyBufferToImage2KHR(callInfo, args);
    ProcessTransferCommandBufferToImage2(args.commandBuffer, &args.pCopyBufferToImageInfo);
}

void VulkanSqliteConsumerExt::Process_vkCmdCopyImageToBuffer(
    const ApiCallInfo& callInfo, args::CmdCopyImageToBuffer& args
)
{
    VulkanSqliteConsumer::Process_vkCmdCopyImageToBuffer(callInfo, args);
    ProcessTransferCommandImageToBuffer(
        args.commandBuffer, args.srcImage, args.srcImageLayout, args.dstBuffer, args.regionCount, &args.pRegions
    );
}

void VulkanSqliteConsumerExt::Process_vkCmdCopyImageToBuffer2(
    const ApiCallInfo& callInfo, args::CmdCopyImageToBuffer2& args
)
{
    VulkanSqliteConsumer::Process_vkCmdCopyImageToBuffer2(callInfo, args);
    ProcessTransferCommandImageToBuffer2(args.commandBuffer, &args.pCopyImageToBufferInfo);
}

void VulkanSqliteConsumerExt::Process_vkCmdCopyImageToBuffer2KHR(
    const ApiCallInfo& callInfo, args::CmdCopyImageToBuffer2KHR& args
)
{
    VulkanSqliteConsumer::Process_vkCmdCopyImageToBuffer2KHR(callInfo, args);
    ProcessTransferCommandImageToBuffer2(args.commandBuffer, &args.pCopyImageToBufferInfo);
}

void VulkanSqliteConsumerExt::Process_vkCmdBlitImage(const ApiCallInfo& callInfo, args::CmdBlitImage& args)
{
    VulkanSqliteConsumer::Process_vkCmdBlitImage(callInfo, args);
    ProcessTransferCommandBlit(
        args.commandBuffer,
        args.srcImage,
        args.srcImageLayout,
        args.dstImage,
        args.dstImageLayout,
        args.filter,
        args.regionCount,
        &args.pRegions
    );
}

void VulkanSqliteConsumerExt::Process_vkCmdBlitImage2(const ApiCallInfo& callInfo, args::CmdBlitImage2& args)
{
    VulkanSqliteConsumer::Process_vkCmdBlitImage2(callInfo, args);
    ProcessTransferCommandBlit2(args.commandBuffer, &args.pBlitImageInfo);
}

void VulkanSqliteConsumerExt::Process_vkCmdBlitImage2KHR(const ApiCallInfo& callInfo, args::CmdBlitImage2KHR& args)
{
    VulkanSqliteConsumer::Process_vkCmdBlitImage2KHR(callInfo, args);
    ProcessTransferCommandBlit2(args.commandBuffer, &args.pBlitImageInfo);
}

void VulkanSqliteConsumerExt::Process_vkCmdResolveImage(const ApiCallInfo& callInfo, args::CmdResolveImage& args)
{
    VulkanSqliteConsumer::Process_vkCmdResolveImage(callInfo, args);

    // Process as transfer command with regions
    auto instanceId =
        statements.InsertTransferCommand(this->block_index_, context.GetCommandBufferRecordingId(args.commandBuffer));

    statements.UpdateTransferCommandImageCopy(
        instanceId,
        context.GetImageId(args.srcImage),
        context.GetImageId(args.dstImage),
        args.srcImageLayout,
        args.dstImageLayout
    );

    // Insert region data
    if (args.pRegions.GetPointer() != nullptr)
    {
        auto srcImageId = context.GetImageId(args.srcImage);
        auto dstImageId = context.GetImageId(args.dstImage);

        for (uint32_t i = 0; i < args.regionCount; ++i)
        {
            const auto& region = args.pRegions.GetPointer()[i];
            statements.InsertTransferCommandRegionImageCopy(
                instanceId,
                i, // regionIndex
                srcImageId.value(),
                dstImageId.value(),
                region.srcSubresource.baseArrayLayer,
                region.srcSubresource.layerCount,
                region.srcSubresource.mipLevel,
                region.dstSubresource.baseArrayLayer,
                region.dstSubresource.layerCount,
                region.dstSubresource.mipLevel,
                region.srcOffset.x,   // srcOffsetX
                region.srcOffset.y,   // srcOffsetY
                region.srcOffset.z,   // srcOffsetZ
                region.dstOffset.x,   // dstOffsetX
                region.dstOffset.y,   // dstOffsetY
                region.dstOffset.z,   // dstOffsetZ
                region.extent.width,  // srcExtentWidth
                region.extent.height, // srcExtentHeight
                region.extent.depth,  // srcExtentDepth
                region.extent.width,  // dstExtentWidth
                region.extent.height, // dstExtentHeight
                region.extent.depth   // dstExtentDepth
            );
        }
    }
}

void VulkanSqliteConsumerExt::Process_vkCmdResolveImage2(const ApiCallInfo& callInfo, args::CmdResolveImage2& args)
{
    VulkanSqliteConsumer::Process_vkCmdResolveImage2(callInfo, args);
    ProcessTransferCommandResolve2(args.commandBuffer, &args.pResolveImageInfo);
}

void VulkanSqliteConsumerExt::Process_vkCmdResolveImage2KHR(
    const ApiCallInfo& callInfo, args::CmdResolveImage2KHR& args
)
{
    VulkanSqliteConsumer::Process_vkCmdResolveImage2KHR(callInfo, args);
    ProcessTransferCommandResolve2(args.commandBuffer, &args.pResolveImageInfo);
}

GFXRECON_END_NAMESPACE(decode)
GFXRECON_END_NAMESPACE(gfxrecon)