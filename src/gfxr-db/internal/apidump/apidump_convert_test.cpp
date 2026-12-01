/********************************************************************************
    Copyright 2026 The Sokatoa Project Authors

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

/** Converts the checked in .apidump fixture through the real CreateDBHelper path.
 *
 * The other tests each pin down one layer. This one runs the whole thing the way the CLI and the
 * node addon do, and asserts on the database that comes out, so a regression anywhere between the
 * json reader and the sqlite consumer shows up here.
 *
 * The fixture is a slice of a real orphanedObjects capture: the setup frame, the frame where the
 * scene destroys and recreates its objects, and three steady state frames.
 */

#include <cstdio>
#include <iterator>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "sqlite3.h"

#include "create_db_helper.h"
#include "test_resources_path.h"

namespace
{

int g_failures = 0;

void Expect(const char* what, bool condition)
{
    if (condition)
    {
        std::printf("  ok    %s\n", what);
    }
    else
    {
        ++g_failures;
        std::printf("  FAIL  %s\n", what);
    }
}

/** Runs one scalar query, returning -1 when the query fails. */
int64_t QueryScalar(sqlite3* db, const char* sql)
{
    sqlite3_stmt* statement = nullptr;
    if (sqlite3_prepare_v2(db, sql, -1, &statement, nullptr) != SQLITE_OK)
    {
        std::printf("  FAIL  query failed to prepare: %s (%s)\n", sql, sqlite3_errmsg(db));
        ++g_failures;
        return -1;
    }

    int64_t result = -1;
    if (sqlite3_step(statement) == SQLITE_ROW)
    {
        result = sqlite3_column_int64(statement, 0);
    }

    sqlite3_finalize(statement);
    return result;
}

/** One api dump value node, the way the layer writes a scalar. */
std::string Value(const char* type, const char* name, const char* value)
{
    return std::string("{\"type\":\"") + type + "\",\"name\":\"" + name + "\",\"value\":\"" + value + "\"}";
}

/** A pointer the layer wrote an address for and did not expand. */
std::string Address(const char* type, const char* name, const char* address)
{
    return std::string("{\"type\":\"") + type + "\",\"name\":\"" + name + "\",\"address\":\"" + address + "\"}";
}

std::string Call(const char* name, const std::string& args, const char* returnValue = nullptr)
{
    std::string call = std::string("{\"name\":\"") + name + "\",\"thread\":\"Thread 1\",\"args\":[" + args + "]";
    if (returnValue != nullptr)
    {
        call += std::string(",\"returnValue\":\"") + returnValue + "\"";
    }
    return call + "}";
}

/** A dump holding the commands gfxreconstruct decodes by hand, plus a vkMapMemory.
 *
 * Those commands sit on gfxreconstruct's generator blacklists, so the api dump generator used to skip
 * them with the rest of the blacklist, and every call came out as "no decoder". The vkMapMemory is
 * here because its void** ppData must be encoded as a pointer: written as a bare address the decoder
 * read half of it as flag bits and went on to fill an array of whatever length followed.
 */
std::string HandWrittenCommandsDump()
{
    const std::string createInfo =
        "{\"type\":\"const VkRayTracingPipelineCreateInfoKHR\",\"name\":\"[0]\",\"address\":\"0x1000\",\"members\":["
        + Value("VkStructureType", "sType", "1000150015") + "," + Address("const void*", "pNext", "address") + ","
        + Value("VkPipelineCreateFlags", "flags", "0") + "," + Value("uint32_t", "stageCount", "0") + ","
        + Value("uint32_t", "groupCount", "0") + "," + Value("uint32_t", "maxPipelineRayRecursionDepth", "1") + ","
        + Value("VkPipelineLayout", "layout", "0x20") + "," + Value("VkPipeline", "basePipelineHandle", "0x0") + ","
        + Value("int32_t", "basePipelineIndex", "0") + "]}";

    const std::string createRayTracing = Call(
        "vkCreateRayTracingPipelinesKHR",
        Value("VkDevice", "device", "0x10") + "," + Value("VkDeferredOperationKHR", "deferredOperation", "0x0") + ","
            + Value("VkPipelineCache", "pipelineCache", "0x0") + "," + Value("uint32_t", "createInfoCount", "1")
            + ",{\"type\":\"const VkRayTracingPipelineCreateInfoKHR*\",\"name\":\"pCreateInfos\",\"address\":\"0x1000\","
              "\"elements\":["
            + createInfo + "]}," + Address("const VkAllocationCallbacks*", "pAllocator", "address")
            + ",{\"type\":\"VkPipeline*\",\"name\":\"pPipelines\",\"address\":\"0x2000\",\"elements\":["
              "{\"type\":\"VkPipeline\",\"name\":\"[0]\",\"address\":\"0x2000\",\"value\":\"0x30\"}]}",
        "0"
    );

    const std::string join = Call(
        "vkDeferredOperationJoinKHR",
        Value("VkDevice", "device", "0x10") + "," + Value("VkDeferredOperationKHR", "operation", "0x40"), "0"
    );

    const std::string updateTemplate =
        Value("VkDevice", "device", "0x10") + "," + Value("VkDescriptorSet", "descriptorSet", "0x50") + ","
        + Value("VkDescriptorUpdateTemplate", "descriptorUpdateTemplate", "0x60") + ","
        + Address("const void*", "pData", "0x3000");

    const std::string pushTemplate =
        Value("VkCommandBuffer", "commandBuffer", "0x70") + ","
        + Value("VkDescriptorUpdateTemplate", "descriptorUpdateTemplate", "0x60") + ","
        + Value("VkPipelineLayout", "layout", "0x20") + "," + Value("uint32_t", "set", "0") + ","
        + Address("const void*", "pData", "0x3000");

    // The info struct is expanded and carries pData as a member, which the decoder reads from the
    // stream straight after the struct instead.
    const std::string pushTemplate2 =
        Value("VkCommandBuffer", "commandBuffer", "0x70")
        + ",{\"type\":\"const VkPushDescriptorSetWithTemplateInfo*\",\"name\":\"pPushDescriptorSetWithTemplateInfo\","
          "\"address\":\"0x4000\",\"members\":["
        + Value("VkStructureType", "sType", "1000000000") + "," + Address("const void*", "pNext", "address") + ","
        + Value("VkDescriptorUpdateTemplate", "descriptorUpdateTemplate", "0x60") + ","
        + Value("VkPipelineLayout", "layout", "0x20") + "," + Value("uint32_t", "set", "0") + ","
        + Address("const void*", "pData", "0x3000") + "]}";

    const std::string mapMemory = Call(
        "vkMapMemory",
        Value("VkDevice", "device", "0x10") + "," + Value("VkDeviceMemory", "memory", "0x80") + ","
            + Value("VkDeviceSize", "offset", "0") + "," + Value("VkDeviceSize", "size", "96") + ","
            + Value("VkMemoryMapFlags", "flags", "0") + "," + Address("void**", "ppData", "0xb4000078754b7ea8"),
        "0"
    );

    return "[{\"frameNumber\":\"0\",\"apiCalls\":[" + createRayTracing + "," + join + ","
           + Call("vkUpdateDescriptorSetWithTemplate", updateTemplate) + ","
           + Call("vkUpdateDescriptorSetWithTemplateKHR", updateTemplate) + ","
           + Call("vkCmdPushDescriptorSetWithTemplateKHR", pushTemplate) + ","
           + Call("vkCmdPushDescriptorSetWithTemplate2KHR", pushTemplate2) + "," + mapMemory + "]}]";
}

int64_t CountCalls(sqlite3* db, const char* functionName)
{
    const std::string sql = std::string("select count(*) from apiEvents e join functionNames f on f.id = "
                                        "e.functionNameId where f.name = '") +
                            functionName + "'";
    return QueryScalar(db, sql.c_str());
}

/** Converts HandWrittenCommandsDump and checks each command became an api event. */
void CheckHandWrittenCommands()
{
    std::printf("converting a dump of the hand decoded commands\n");

    const auto dump     = std::filesystem::temp_directory_path() / "apidump_handwritten_test.apidump";
    const auto database = std::filesystem::temp_directory_path() / "apidump_handwritten_test.sqlite3";
    std::error_code ignored;
    std::filesystem::remove(database, ignored);

    {
        std::ofstream out(dump, std::ios::binary | std::ios::trunc);
        out << HandWrittenCommandsDump();
    }

    std::vector<std::string> errors;
    gfxrSqlite::CreateDBHelper helper{ dump.string(),
                                       database.string(),
                                       std::nullopt,
                                       /*enforceForeignKeys=*/false,
                                       [&errors](const std::string& error) { errors.push_back(error); } };
    helper.createDatabase();

    for (const auto& error : errors)
    {
        std::printf("  FAIL  conversion reported: %s\n", error.c_str());
        ++g_failures;
    }

    sqlite3* db = helper.getDB();
    Expect("hand decoded commands: database was created", db != nullptr);
    if (db == nullptr)
    {
        return;
    }

    Expect("every call became an api event",
           QueryScalar(db, "select count(*) from apiEvents where apiEventTypeId = 2") == 7);
    Expect("vkCreateRayTracingPipelinesKHR was decoded", CountCalls(db, "vkCreateRayTracingPipelinesKHR") == 1);
    Expect("vkDeferredOperationJoinKHR was decoded", CountCalls(db, "vkDeferredOperationJoinKHR") == 1);
    Expect("vkUpdateDescriptorSetWithTemplate was decoded", CountCalls(db, "vkUpdateDescriptorSetWithTemplate") == 1);
    Expect("vkUpdateDescriptorSetWithTemplateKHR was decoded",
           CountCalls(db, "vkUpdateDescriptorSetWithTemplateKHR") == 1);
    Expect("vkCmdPushDescriptorSetWithTemplateKHR was decoded",
           CountCalls(db, "vkCmdPushDescriptorSetWithTemplateKHR") == 1);
    Expect("vkCmdPushDescriptorSetWithTemplate2KHR was decoded",
           CountCalls(db, "vkCmdPushDescriptorSetWithTemplate2KHR") == 1);

    // The ray tracing create has a stream layout of its own, so it surviving end to end is the check
    // that the encoder matches the hand written decoder: the pipeline and its info row must exist,
    // and the VkResult after pPipelines must have been read from the right place.
    Expect("the ray tracing pipeline was recorded", QueryScalar(db, "select count(*) from raytracingPipelineInfos") == 1);
    Expect("its result was read from the right place",
           QueryScalar(db,
                       "select count(*) from apiEventReturns r join apiEvents e on e.id = r.apiEventId"
                       " join functionNames f on f.id = e.functionNameId"
                       " where f.name = 'vkCreateRayTracingPipelinesKHR' and r.value = 0") == 1);

    // vkMapMemory's result follows ppData, so reading it back as VK_SUCCESS shows ppData consumed
    // exactly the bytes the encoder wrote.
    Expect("vkMapMemory was decoded", CountCalls(db, "vkMapMemory") == 1);
    Expect("vkMapMemory's result follows ppData correctly",
           QueryScalar(db,
                       "select count(*) from apiEventReturns r join apiEvents e on e.id = r.apiEventId"
                       " join functionNames f on f.id = e.functionNameId"
                       " where f.name = 'vkMapMemory' and r.value = 0") == 1);
}

/** A vkCreateDevice whose only features come from feature structs chained on pNext.
 *
 * Trimmed from a real capture. The feature walker used to read each struct's VkBool32s out of the
 * decoder's 16 byte meta struct rather than the struct it points at, so the names it recorded were
 * whatever followed in memory. The values alternate so a lucky read cannot reproduce them.
 */
std::string DeviceFeaturePNextDump()
{
    const std::string fault =
        "{\"type\":\"VkPhysicalDeviceFaultFeaturesEXT*\",\"name\":\"pNext\",\"address\":\"0x5100\",\"members\":["
        + Value("VkStructureType", "sType", "VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FAULT_FEATURES_EXT") + ","
        + Address("void*", "pNext", "address") + "," + Value("VkBool32", "deviceFault", "1") + ","
        + Value("VkBool32", "deviceFaultVendorBinary", "0") + "]}";

    static constexpr const char* atomicFloatMembers[] = {
        "shaderBufferFloat32Atomics", "shaderBufferFloat32AtomicAdd", "shaderBufferFloat64Atomics",
        "shaderBufferFloat64AtomicAdd", "shaderSharedFloat32Atomics", "shaderSharedFloat32AtomicAdd",
        "shaderSharedFloat64Atomics", "shaderSharedFloat64AtomicAdd", "shaderImageFloat32Atomics",
        "shaderImageFloat32AtomicAdd", "sparseImageFloat32Atomics", "sparseImageFloat32AtomicAdd",
    };
    std::string atomicFloat =
        "{\"type\":\"VkPhysicalDeviceShaderAtomicFloatFeaturesEXT*\",\"name\":\"pNext\",\"address\":\"0x5000\","
        "\"members\":["
        + Value("VkStructureType", "sType", "VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_ATOMIC_FLOAT_FEATURES_EXT") + ","
        + fault;
    for (size_t i = 0; i < std::size(atomicFloatMembers); ++i)
    {
        atomicFloat += "," + Value("VkBool32", atomicFloatMembers[i], (i % 2 == 0) ? "1" : "0");
    }
    atomicFloat += "]}";

    const std::string createInfo =
        "{\"type\":\"const VkDeviceCreateInfo*\",\"name\":\"pCreateInfo\",\"address\":\"0x4000\",\"members\":["
        + Value("VkStructureType", "sType", "VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO") + "," + atomicFloat + ","
        + Value("VkDeviceCreateFlags", "flags", "0") + "," + Value("uint32_t", "queueCreateInfoCount", "0") + ","
        + Address("const VkDeviceQueueCreateInfo*", "pQueueCreateInfos", "address") + ","
        + Value("uint32_t", "enabledLayerCount", "0") + ","
        + Address("const char* const*", "ppEnabledLayerNames", "address") + ","
        + Value("uint32_t", "enabledExtensionCount", "0") + ","
        + Address("const char* const*", "ppEnabledExtensionNames", "address") + ","
        + Address("const VkPhysicalDeviceFeatures*", "pEnabledFeatures", "address") + "]}";

    const std::string createDevice = Call(
        "vkCreateDevice",
        Value("VkPhysicalDevice", "physicalDevice", "0x10") + "," + createInfo + ","
            + Address("const VkAllocationCallbacks*", "pAllocator", "address")
            + ",{\"type\":\"VkDevice*\",\"name\":\"pDevice\",\"address\":\"0x6000\",\"value\":\"0x20\"}",
        "VK_SUCCESS"
    );

    return "[{\"frameNumber\":\"0\",\"apiCalls\":[" + createDevice + "]}]";
}

/** Runs one query returning a single text value, returning "<error>" when the query fails. */
std::string QueryText(sqlite3* db, const char* sql)
{
    sqlite3_stmt* statement = nullptr;
    if (sqlite3_prepare_v2(db, sql, -1, &statement, nullptr) != SQLITE_OK)
    {
        std::printf("  FAIL  query failed to prepare: %s (%s)\n", sql, sqlite3_errmsg(db));
        ++g_failures;
        return "<error>";
    }

    std::string result;
    if (sqlite3_step(statement) == SQLITE_ROW && sqlite3_column_text(statement, 0) != nullptr)
    {
        result = reinterpret_cast<const char*>(sqlite3_column_text(statement, 0));
    }

    sqlite3_finalize(statement);
    return result;
}

/** Converts DeviceFeaturePNextDump and checks exactly the enabled pNext features were recorded. */
void CheckDeviceFeaturePNext()
{
    std::printf("converting a vkCreateDevice with pNext feature structs\n");

    const auto dump     = std::filesystem::temp_directory_path() / "apidump_device_features_test.apidump";
    const auto database = std::filesystem::temp_directory_path() / "apidump_device_features_test.sqlite3";
    std::error_code ignored;
    std::filesystem::remove(database, ignored);

    {
        std::ofstream out(dump, std::ios::binary | std::ios::trunc);
        out << DeviceFeaturePNextDump();
    }

    std::vector<std::string> errors;
    gfxrSqlite::CreateDBHelper helper{ dump.string(),
                                       database.string(),
                                       std::nullopt,
                                       /*enforceForeignKeys=*/false,
                                       [&errors](const std::string& error) { errors.push_back(error); } };
    helper.createDatabase();

    for (const auto& error : errors)
    {
        std::printf("  FAIL  conversion reported: %s\n", error.c_str());
        ++g_failures;
    }

    sqlite3* db = helper.getDB();
    Expect("device features: database was created", db != nullptr);
    if (db == nullptr)
    {
        return;
    }

    Expect("the device was recorded", QueryScalar(db, "select count(*) from devices") == 1);

    const std::string expected = "deviceFault,shaderBufferFloat32Atomics,shaderBufferFloat64Atomics,"
                                 "shaderImageFloat32Atomics,shaderSharedFloat32Atomics,"
                                 "shaderSharedFloat64Atomics,sparseImageFloat32Atomics";
    const std::string actual =
        QueryText(db, "select group_concat(name, ',') from (select name from deviceEnabledFeatures order by name)");
    if (actual != expected)
    {
        std::printf("  info  recorded features: %s\n", actual.c_str());
    }
    Expect("exactly the enabled pNext features were recorded", actual == expected);
}

/** Checks how many acceleration structure build infos stored exactly the given geometries, in
 * geometry order. column is what to read from each geometry (joined to its triangle data as t), such
 * as the vertex data address printed in hex without a prefix, and expected is those values joined by
 * commas. Counting every matching info rather than picking one keeps the check independent of row
 * order, and shows when repeats of the same build stored different things. */
void ExpectGeometryInfos(
    sqlite3* db, const char* what, const char* column, const std::string& expected, int64_t expectedInfos
)
{
    const std::string sql =
        std::string("select count(*) from (select group_concat(") + column +
        ", ',' order by g.idx) as geometries from accelerationStructureBuildGeometries g"
        " join accelerationStructureBuildTriangleDatas t on t.id = g.triangleDataId"
        " group by g.accelerationStructureBuildGeometryInfoId) where geometries = '" + expected + "'";

    const int64_t actual = QueryScalar(db, sql.c_str());
    Expect(what, actual == expectedInfos);
    if (actual != expectedInfos)
    {
        std::printf("  info  %s: expected %lld build infos, got %lld\n",
                    expected.c_str(),
                    static_cast<long long>(expectedInfos),
                    static_cast<long long>(actual));
    }
}

/** ExpectGeometryInfos on the vertex data addresses. */
void ExpectVertexAddresses(sqlite3* db, const char* what, const std::string& expected, int64_t expectedInfos)
{
    ExpectGeometryInfos(db, what, "printf('%x', t.vertexDataAddress)", expected, expectedInfos);
}

/** Converts the raytracing scene capture and checks every acceleration structure build geometry was stored.
 *
 * The capture holds 147 vkCmdBuildAccelerationStructuresKHR calls with 172 build infos. 18 of those
 * infos pass their geometries through ppGeometries (2 or 3 each, the scene's test cases 22 to 25) and
 * the rest through pGeometries. ppGeometries used to be indexed by build info rather than by
 * geometry, so each ppGeometries info stored one geometry, and the wrong one.
 *
 * Range infos are deliberately not checked: the api dump records one range info per build info
 * rather than one per geometry (sokatoa-internal#6698), so the dump has too few to match.
 */
void CheckRaytracingBuildGeometries()
{
    std::printf("converting the raytracing scene capture\n");

    const auto database = std::filesystem::temp_directory_path() / "apidump_raytracing_test.sqlite3";
    std::error_code ignored;
    std::filesystem::remove(database, ignored);

    std::filesystem::path fixture;
    try
    {
        fixture = gfxrSqlite::getTestResourcesFolder() / "test_raytracing.apidump.gz";
    }
    catch (const std::exception& e)
    {
        std::printf("  FAIL  %s\n", e.what());
        ++g_failures;
        return;
    }

    std::vector<std::string> errors;
    gfxrSqlite::CreateDBHelper helper{ fixture.string(),
                                       database.string(),
                                       std::nullopt,
                                       /*enforceForeignKeys=*/false,
                                       [&errors](const std::string& error) { errors.push_back(error); } };
    helper.createDatabase();

    for (const auto& error : errors)
    {
        std::printf("  FAIL  conversion reported: %s\n", error.c_str());
        ++g_failures;
    }

    sqlite3* db = helper.getDB();
    Expect("raytracing: database was created", db != nullptr);
    if (db == nullptr)
    {
        return;
    }

    Expect("every build info was recorded",
           QueryScalar(db, "select count(*) from accelerationStructureBuildGeometryInfos") == 172);

    // Build infos by how many geometries they stored. The capture has 103 single geometry infos, 54
    // with two and 15 with three. Before the fix the 18 ppGeometries infos all landed in "1".
    const std::string geometriesPerInfo = QueryText(
        db,
        "select group_concat(geometries || 'x' || infos, ',') from ("
        " select geometries, count(*) as infos from ("
        "  select i.id, count(g.idx) as geometries from accelerationStructureBuildGeometryInfos i"
        "  left join accelerationStructureBuildGeometries g on g.accelerationStructureBuildGeometryInfoId = i.id"
        "  group by i.id)"
        " group by geometries order by geometries)"
    );
    Expect("every build info stored all of its geometries", geometriesPerInfo == "1x103,2x54,3x15");
    if (geometriesPerInfo != "1x103,2x54,3x15")
    {
        std::printf("  info  geometries x build infos: %s\n", geometriesPerInfo.c_str());
    }

    Expect("geometry indices run from 0 with no gaps",
           QueryScalar(db,
                       "select count(*) from (select accelerationStructureBuildGeometryInfoId from"
                       " accelerationStructureBuildGeometries group by accelerationStructureBuildGeometryInfoId"
                       " having min(idx) != 0 or max(idx) != count(*) - 1)") == 0);

    // The capture's geometries are 170 triangles and 86 instances (a TLAS build each), no AABBs.
    // geometryType is 0 for triangles and 2 for instances.
    const std::string geometryTypes = QueryText(
        db,
        "select group_concat(type || 'x' || geometries, ',') from ("
        " select type, count(*) as geometries from accelerationStructureBuildGeometries"
        " group by type order by type)"
    );
    Expect("geometry types were kept", geometryTypes == "0x170,2x86");
    if (geometryTypes != "0x170,2x86")
    {
        std::printf("  info  geometry types x geometries: %s\n", geometryTypes.c_str());
    }

    // The stored order shows which pointer ended up at which index. Each sequence below is the
    // vertex data addresses of one build info, and the count is how many build infos in the capture
    // stored exactly that sequence (the scene's 24 frame cycle repeats three times).
    //
    // ppGeometries (test cases 22 to 25) point at consecutive 36 byte triangles in one vertex buffer.
    // Before the fix this stored only one triangle per build info, and for the 3 geometry build info
    // it was the second triangle.
    ExpectVertexAddresses(db, "ppGeometries, 3 geometries", "306480000,306480024,306480048", 6);

    // The 2 geometry sequence is shared with pGeometries builds: 12 ppGeometries and 36 pGeometries.
    ExpectVertexAddresses(db, "ppGeometries and pGeometries, 2 geometries", "306200000,306200024", 48);

    // pGeometries, from the other frames: the order must survive the move into the shared helper,
    // including a build that points two geometries at the same vertex data and one that jumps
    // between buffers.
    ExpectVertexAddresses(db, "pGeometries, 2 geometries", "306280000,306280024", 6);
    ExpectVertexAddresses(db, "pGeometries, 3 geometries, repeated address", "306200000,306200000,306200024", 6);
    ExpectVertexAddresses(db, "pGeometries, 3 geometries, separate buffers", "306300000,304d80000,306300060", 3);
}

/** The members of one triangles geometry as the layer writes them. */
std::string TriangleGeometryMembers(const char* vertexAddress)
{
    auto addressUnion = [](const char* name, const std::string& deviceAddress, const char* hostAddress) {
        return std::string("{\"type\":\"VkDeviceOrHostAddressConstKHR (Union)\",\"name\":\"") + name + "\",\"members\":[" +
               Value("VkDeviceAddress", "deviceAddress", deviceAddress.c_str()) + "," +
               Address("const void*", "hostAddress", hostAddress) + "]}";
    };

    const std::string triangles =
        "{\"type\":\"VkAccelerationStructureGeometryTrianglesDataKHR\",\"name\":\"triangles\",\"members\":[" +
        Value("VkStructureType", "sType", "1000150005") + "," + Address("const void*", "pNext", "address") + "," +
        Value("VkFormat", "vertexFormat", "106") + "," + addressUnion("vertexData", vertexAddress, "address") + "," +
        Value("VkDeviceSize", "vertexStride", "12") + "," + Value("uint32_t", "maxVertex", "2") + "," +
        Value("VkIndexType", "indexType", "1000165000") + "," + addressUnion("indexData", "0x0", "address") + "," +
        addressUnion("transformData", "0x0", "address") + "]}";

    const std::string aabbs =
        "{\"type\":\"VkAccelerationStructureGeometryAabbsDataKHR\",\"name\":\"aabbs\",\"members\":[" +
        Value("VkStructureType", "sType", "1000150005") + "," + Address("const void*", "pNext", "address") + "," +
        addressUnion("data", "0x0", "address") + "," + Value("VkDeviceSize", "stride", "0") + "]}";

    const std::string instances =
        "{\"type\":\"VkAccelerationStructureGeometryInstancesDataKHR\",\"name\":\"instances\",\"members\":[" +
        Value("VkStructureType", "sType", "1000150005") + "," + Address("const void*", "pNext", "address") + "," +
        Value("VkBool32", "arrayOfPointers", "0") + "," + addressUnion("data", "0x0", "address") + "]}";

    return "\"members\":[" + Value("VkStructureType", "sType", "1000150006") + "," +
           Address("const void*", "pNext", "address") + "," + Value("VkGeometryTypeKHR", "geometryType", "0") +
           ",{\"type\":\"VkAccelerationStructureGeometryDataKHR (Union)\",\"name\":\"geometry\",\"members\":[" + triangles +
           "," + aabbs + "," + instances + "]}," + Value("VkGeometryFlagsKHR", "flags", "1") + "]";
}

/** One element of a geometry array: a triangles geometry the layer followed. */
std::string GeometryElement(const char* type, const char* name, const char* vertexAddress)
{
    return std::string("{\"type\":\"") + type + "\",\"name\":\"" + name + "\",\"address\":\"0x9000\"," +
           TriangleGeometryMembers(vertexAddress) + "}";
}

/** A ppGeometries element the layer did not follow, which is how a null pointer is written. */
std::string UnrecordedGeometryElement(const char* name)
{
    return Address("const VkAccelerationStructureGeometryKHR*", name, "address");
}

/** A VkAccelerationStructureBuildGeometryInfoKHR with the given pGeometries and ppGeometries nodes. */
std::string BuildInfoElement(
    const char* name, int geometryCount, const std::string& geometries, const std::string& pointerGeometries
)
{
    return std::string("{\"type\":\"const VkAccelerationStructureBuildGeometryInfoKHR\",\"name\":\"") + name +
           "\",\"address\":\"0x8000\",\"members\":[" + Value("VkStructureType", "sType", "1000150000") + "," +
           Address("const void*", "pNext", "address") + "," + Value("VkAccelerationStructureTypeKHR", "type", "1") + "," +
           Value("VkBuildAccelerationStructureFlagsKHR", "flags", "4") + "," +
           Value("VkBuildAccelerationStructureModeKHR", "mode", "0") + "," +
           Value("VkAccelerationStructureKHR", "srcAccelerationStructure", "0x0") + "," +
           Value("VkAccelerationStructureKHR", "dstAccelerationStructure", "0x70") + "," +
           Value("uint32_t", "geometryCount", std::to_string(geometryCount).c_str()) + "," + geometries + "," +
           pointerGeometries +
           ",{\"type\":\"VkDeviceOrHostAddressKHR (Union)\",\"name\":\"scratchData\",\"members\":[" +
           Value("VkDeviceAddress", "deviceAddress", "0x5000") + "," + Address("void*", "hostAddress", "address") + "]}]}";
}

/** A vkCmdBuildAccelerationStructuresKHR with two build infos holding the invalid geometry arrays
 * CheckPointerGeometryEdgeCases describes: the first sets both pGeometries (0x1000, 0x1024) and
 * ppGeometries (0x2000, 0x2024), and the second has a ppGeometries whose middle element was not
 * recorded (0x3000, none, 0x3048).
 */
std::string PointerGeometryEdgeCasesDump()
{
    const char* const geometryType        = "const VkAccelerationStructureGeometryKHR";
    const char* const geometryPointerType = "const VkAccelerationStructureGeometryKHR*";

    const std::string both = BuildInfoElement(
        "[0]",
        2,
        std::string("{\"type\":\"const VkAccelerationStructureGeometryKHR*\",\"name\":\"pGeometries\",\"address\":\"0x9000\","
                    "\"elements\":[") +
            GeometryElement(geometryType, "[0]", "0x1000") + "," + GeometryElement(geometryType, "[1]", "0x1024") + "]}",
        std::string("{\"type\":\"const VkAccelerationStructureGeometryKHR* const*\",\"name\":\"ppGeometries\","
                    "\"address\":\"0x9100\",\"elements\":[") +
            GeometryElement(geometryPointerType, "[0]", "0x2000") + "," +
            GeometryElement(geometryPointerType, "[1]", "0x2024") + "]}"
    );

    const std::string gap = BuildInfoElement(
        "[1]",
        3,
        Address("const VkAccelerationStructureGeometryKHR*", "pGeometries", "address"),
        std::string("{\"type\":\"const VkAccelerationStructureGeometryKHR* const*\",\"name\":\"ppGeometries\","
                    "\"address\":\"0x9200\",\"elements\":[") +
            GeometryElement(geometryPointerType, "[0]", "0x3000") + "," + UnrecordedGeometryElement("[1]") + "," +
            GeometryElement(geometryPointerType, "[2]", "0x3048") + "]}"
    );

    auto rangeInfo = [](const char* name) {
        return std::string("{\"type\":\"const VkAccelerationStructureBuildRangeInfoKHR*\",\"name\":\"") + name +
               "\",\"address\":\"0x9300\",\"members\":[" + Value("uint32_t", "primitiveCount", "1") + "," +
               Value("uint32_t", "primitiveOffset", "0") + "," + Value("uint32_t", "firstVertex", "0") + "," +
               Value("uint32_t", "transformOffset", "0") + "]}";
    };

    const std::string build = Call(
        "vkCmdBuildAccelerationStructuresKHR",
        Value("VkCommandBuffer", "commandBuffer", "0x10") + "," + Value("uint32_t", "infoCount", "2") +
            ",{\"type\":\"const VkAccelerationStructureBuildGeometryInfoKHR*\",\"name\":\"pInfos\",\"address\":\"0x8000\","
            "\"elements\":[" + both + "," + gap + "]}" +
            ",{\"type\":\"const VkAccelerationStructureBuildRangeInfoKHR* const*\",\"name\":\"ppBuildRangeInfos\","
            "\"address\":\"0x9400\",\"elements\":[" + rangeInfo("[0]") + "," + rangeInfo("[1]") + "]}"
    );

    // The build infos' destination, which the build info table requires.
    const std::string createInfo =
        "{\"type\":\"const VkAccelerationStructureCreateInfoKHR*\",\"name\":\"pCreateInfo\",\"address\":\"0x7000\","
        "\"members\":[" + Value("VkStructureType", "sType", "1000150017") + "," +
        Address("const void*", "pNext", "address") + "," +
        Value("VkAccelerationStructureCreateFlagsKHR", "createFlags", "0") + "," + Value("VkBuffer", "buffer", "0x20") +
        "," + Value("VkDeviceSize", "offset", "0") + "," + Value("VkDeviceSize", "size", "400") + "," +
        Value("VkAccelerationStructureTypeKHR", "type", "1") + "," + Value("VkDeviceAddress", "deviceAddress", "0x0") +
        "]}";
    const std::string create = Call(
        "vkCreateAccelerationStructureKHR",
        Value("VkDevice", "device", "0x10") + "," + createInfo + "," +
            Address("const VkAllocationCallbacks*", "pAllocator", "address") +
            ",{\"type\":\"VkAccelerationStructureKHR*\",\"name\":\"pAccelerationStructure\",\"address\":\"0x7100\","
            "\"value\":\"0x70\"}",
        "VK_SUCCESS"
    );

    return "[{\"frameNumber\":\"0\",\"apiCalls\":[" + create + "," + build + "]}]";
}

/** Converts PointerGeometryEdgeCasesDump and checks what the consumer stores for invalid geometry arrays.
 *
 * Neither case is valid Vulkan, but a capture of a broken app, or a synthetic one, can hold them, and
 * they must not corrupt the build info: storing both arrays wrote every idx twice, and a geometry that
 * was not recorded must leave a gap rather than shift the later geometries down.
 */
void CheckPointerGeometryEdgeCases()
{
    std::printf("converting a build with invalid pGeometries and ppGeometries\n");

    const auto dump     = std::filesystem::temp_directory_path() / "apidump_pointer_geometries_test.apidump";
    const auto database = std::filesystem::temp_directory_path() / "apidump_pointer_geometries_test.sqlite3";
    std::error_code ignored;
    std::filesystem::remove(database, ignored);

    {
        std::ofstream out(dump, std::ios::binary | std::ios::trunc);
        out << PointerGeometryEdgeCasesDump();
    }

    std::vector<std::string> errors;
    gfxrSqlite::CreateDBHelper helper{ dump.string(),
                                       database.string(),
                                       std::nullopt,
                                       /*enforceForeignKeys=*/false,
                                       [&errors](const std::string& error) { errors.push_back(error); } };
    helper.createDatabase();

    for (const auto& error : errors)
    {
        std::printf("  FAIL  conversion reported: %s\n", error.c_str());
        ++g_failures;
    }

    sqlite3* db = helper.getDB();
    Expect("pointer geometries: database was created", db != nullptr);
    if (db == nullptr)
    {
        return;
    }

    Expect("both build infos were recorded",
           QueryScalar(db, "select count(*) from accelerationStructureBuildGeometryInfos") == 2);

    // pGeometries wins when both are set, and ppGeometries is ignored rather than stored a second time.
    ExpectVertexAddresses(db, "both set: only pGeometries was stored", "1000,1024", 1);
    ExpectVertexAddresses(db, "both set: ppGeometries was ignored", "2000,2024", 0);

    // The geometry that was not recorded leaves idx 1 empty and the others where they were.
    ExpectGeometryInfos(db, "unrecorded geometry: the others kept their idx", "g.idx", "0,2", 1);
    ExpectVertexAddresses(db, "unrecorded geometry: the others kept their data", "3000,3048", 1);
}

/** One VkDescriptorSetAndBindingMappingEXT, with sourceData holding just the member source selects. */
std::string DescriptorMapping(const char* index, const char* source, const std::string& sourceDataMember)
{
    return std::string("{\"type\":\"const VkDescriptorSetAndBindingMappingEXT\",\"name\":\"") + index
           + "\",\"members\":["
           + Value("VkStructureType", "sType", "VK_STRUCTURE_TYPE_DESCRIPTOR_SET_AND_BINDING_MAPPING_EXT") + ","
           + Address("const void*", "pNext", "address") + "," + Value("uint32_t", "descriptorSet", "0") + ","
           + Value("uint32_t", "firstBinding", "0") + "," + Value("uint32_t", "bindingCount", "1") + ","
           + Value("VkSpirvResourceTypeFlagsEXT", "resourceMask", "0") + ","
           + Value("VkDescriptorMappingSourceEXT", "source", source)
           + ",{\"type\":\"VkDescriptorMappingSourceDataEXT\",\"name\":\"sourceData\",\"members\":["
           + sourceDataMember + "]}]}";
}

/** A vkCreateShadersEXT creating one compute shader object, with the given pNext and pName members. */
std::string CreateShader(const std::string& pNext, const std::string& pName)
{
    const std::string createInfo =
        "{\"type\":\"const VkShaderCreateInfoEXT\",\"name\":\"[0]\",\"address\":\"0x4000\",\"members\":["
        + Value("VkStructureType", "sType", "VK_STRUCTURE_TYPE_SHADER_CREATE_INFO_EXT") + "," + pNext + ","
        + Value("VkShaderCreateFlagsEXT", "flags", "0")
        + "," + Value("VkShaderStageFlagBits", "stage", "VK_SHADER_STAGE_COMPUTE_BIT") + ","
        + Value("VkShaderStageFlags", "nextStage", "0") + ","
        + Value("VkShaderCodeTypeEXT", "codeType", "VK_SHADER_CODE_TYPE_SPIRV_EXT") + ","
        + Value("size_t", "codeSize", "0") + "," + Address("const void*", "pCode", "NULL") + "," + pName + ","
        + Value("uint32_t", "setLayoutCount", "0") + ","
        + Address("const VkDescriptorSetLayout*", "pSetLayouts", "NULL") + ","
        + Value("uint32_t", "pushConstantRangeCount", "0") + ","
        + Address("const VkPushConstantRange*", "pPushConstantRanges", "NULL") + ","
        + Address("const VkSpecializationInfo*", "pSpecializationInfo", "NULL") + "]}";

    return Call(
        "vkCreateShadersEXT",
        Value("VkDevice", "device", "0x10") + "," + Value("uint32_t", "createInfoCount", "1")
            + ",{\"type\":\"const VkShaderCreateInfoEXT*\",\"name\":\"pCreateInfos\",\"address\":\"0x4000\","
              "\"elements\":["
            + createInfo + "]}," + Address("const VkAllocationCallbacks*", "pAllocator", "address")
            + ",{\"type\":\"VkShaderEXT*\",\"name\":\"pShaders\",\"address\":\"0x6000\",\"elements\":["
              "{\"type\":\"VkShaderEXT\",\"name\":\"[0]\",\"address\":\"0x6000\",\"value\":\"0x30\"}]}",
        "0"
    );
}

/** A vkCreateShadersEXT whose create info chains descriptor heap mappings: one picking a struct member of
 * the sourceData union, and two picking one of its plain uint32_t members, which gfxreconstruct decodes
 * without a wrapper. */
std::string DescriptorMappingDump()
{
    const std::string constantOffset =
        "{\"type\":\"VkDescriptorMappingSourceConstantOffsetEXT\",\"name\":\"constantOffset\",\"members\":["
        + Value("uint32_t", "heapOffset", "8") + "," + Value("uint32_t", "heapArrayStride", "4") + ","
        + Address("const VkSamplerCreateInfo*", "pEmbeddedSampler", "NULL") + ","
        + Value("uint32_t", "samplerHeapOffset", "0") + "," + Value("uint32_t", "samplerHeapArrayStride", "0") + "]}";

    const std::string mappingInfo =
        "{\"type\":\"const VkShaderDescriptorSetAndBindingMappingInfoEXT*\",\"name\":\"pNext\",\"address\":\"0x5000\","
        "\"members\":["
        + Value("VkStructureType", "sType", "VK_STRUCTURE_TYPE_SHADER_DESCRIPTOR_SET_AND_BINDING_MAPPING_INFO_EXT")
        + "," + Address("const void*", "pNext", "address") + "," + Value("uint32_t", "mappingCount", "3")
        + ",{\"type\":\"const VkDescriptorSetAndBindingMappingEXT*\",\"name\":\"pMappings\",\"address\":\"0x5100\","
          "\"elements\":["
        + DescriptorMapping("[0]", "VK_DESCRIPTOR_MAPPING_SOURCE_HEAP_WITH_CONSTANT_OFFSET_EXT", constantOffset) + ","
        + DescriptorMapping(
              "[1]", "VK_DESCRIPTOR_MAPPING_SOURCE_PUSH_DATA_EXT", Value("uint32_t", "pushDataOffset", "16")
          )
        + ","
        + DescriptorMapping(
              "[2]",
              "VK_DESCRIPTOR_MAPPING_SOURCE_SHADER_RECORD_ADDRESS_EXT",
              Value("uint32_t", "shaderRecordAddressOffset", "32")
          )
        + "]}]}";

    return "[{\"frameNumber\":\"0\",\"apiCalls\":["
           + CreateShader(mappingInfo, Value("const char*", "pName", "main")) + "]}]";
}

/** Converts DescriptorMappingDump and checks each sourceData recorded exactly the member its source selects. */
void CheckDescriptorMappingSourceData()
{
    std::printf("converting descriptor heap mappings with each kind of sourceData member\n");

    const auto dump     = std::filesystem::temp_directory_path() / "apidump_descriptor_mapping_test.apidump";
    const auto database = std::filesystem::temp_directory_path() / "apidump_descriptor_mapping_test.sqlite3";
    std::error_code ignored;
    std::filesystem::remove(database, ignored);

    {
        std::ofstream out(dump, std::ios::binary | std::ios::trunc);
        out << DescriptorMappingDump();
    }

    std::vector<std::string> errors;
    gfxrSqlite::CreateDBHelper helper{ dump.string(),
                                       database.string(),
                                       std::nullopt,
                                       /*enforceForeignKeys=*/false,
                                       [&errors](const std::string& error) { errors.push_back(error); } };
    helper.createDatabase();

    for (const auto& error : errors)
    {
        std::printf("  FAIL  conversion reported: %s\n", error.c_str());
        ++g_failures;
    }

    sqlite3* db = helper.getDB();
    Expect("descriptor mappings: database was created", db != nullptr);
    if (db == nullptr)
    {
        return;
    }

    // One entry per sourceData, in mapping order: the member's index and name, and its value if it is
    // a plain uint32_t
    const std::string expected = "1:constantOffset|6:pushDataOffset=16|11:shaderRecordAddressOffset=32";
    const std::string actual   = QueryText(
        db,
        "select group_concat(member, '|') from (select s.id, group_concat(m.idx || ':' || m.name ||"
        " iif(m.type = 'uint32_t', '=' || m.value, ''), ',') as member from structs s"
        " join structMembers m on m.structId = s.id where s.type = 'VkDescriptorMappingSourceDataEXT'"
        " group by s.id order by s.id)"
    );
    if (actual != expected)
    {
        std::printf("  info  recorded sourceData members: %s\n", actual.c_str());
    }
    Expect("each sourceData recorded the member its source selects", actual == expected);
}

/** A shader object and a compute pipeline stage without pName, which is invalid but must not crash the conversion. */
std::string NullEntryPointDump()
{
    const std::string stage =
        "{\"type\":\"VkPipelineShaderStageCreateInfo\",\"name\":\"stage\",\"members\":["
        + Value("VkStructureType", "sType", "VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO") + ","
        + Address("const void*", "pNext", "address") + "," + Value("VkPipelineShaderStageCreateFlags", "flags", "0")
        + "," + Value("VkShaderStageFlagBits", "stage", "VK_SHADER_STAGE_COMPUTE_BIT") + ","
        + Value("VkShaderModule", "module", "0x90") + "," + Address("const char*", "pName", "NULL") + ","
        + Address("const VkSpecializationInfo*", "pSpecializationInfo", "NULL") + "]}";

    const std::string createInfo =
        "{\"type\":\"const VkComputePipelineCreateInfo\",\"name\":\"[0]\",\"address\":\"0x7000\",\"members\":["
        + Value("VkStructureType", "sType", "VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO") + ","
        + Address("const void*", "pNext", "address") + "," + Value("VkPipelineCreateFlags", "flags", "0") + ","
        + stage + "," + Value("VkPipelineLayout", "layout", "0x20") + ","
        + Value("VkPipeline", "basePipelineHandle", "0x0") + "," + Value("int32_t", "basePipelineIndex", "0") + "]}";

    const std::string createPipeline = Call(
        "vkCreateComputePipelines",
        Value("VkDevice", "device", "0x10") + "," + Value("VkPipelineCache", "pipelineCache", "0x0") + ","
            + Value("uint32_t", "createInfoCount", "1")
            + ",{\"type\":\"const VkComputePipelineCreateInfo*\",\"name\":\"pCreateInfos\",\"address\":\"0x7000\","
              "\"elements\":["
            + createInfo + "]}," + Address("const VkAllocationCallbacks*", "pAllocator", "address")
            + ",{\"type\":\"VkPipeline*\",\"name\":\"pPipelines\",\"address\":\"0x8000\",\"elements\":["
              "{\"type\":\"VkPipeline\",\"name\":\"[0]\",\"address\":\"0x8000\",\"value\":\"0x40\"}]}",
        "0"
    );

    return "[{\"frameNumber\":\"0\",\"apiCalls\":["
           + CreateShader(Address("const void*", "pNext", "address"), Address("const char*", "pName", "NULL")) + ","
           + createPipeline + "]}]";
}

/** Converts NullEntryPointDump and checks both were recorded, without an entry point name. */
void CheckNullEntryPoint()
{
    std::printf("converting a shader object and a pipeline stage without pName\n");

    const auto dump     = std::filesystem::temp_directory_path() / "apidump_null_entry_point_test.apidump";
    const auto database = std::filesystem::temp_directory_path() / "apidump_null_entry_point_test.sqlite3";
    std::error_code ignored;
    std::filesystem::remove(database, ignored);

    {
        std::ofstream out(dump, std::ios::binary | std::ios::trunc);
        out << NullEntryPointDump();
    }

    std::vector<std::string> errors;
    gfxrSqlite::CreateDBHelper helper{ dump.string(),
                                       database.string(),
                                       std::nullopt,
                                       /*enforceForeignKeys=*/false,
                                       [&errors](const std::string& error) { errors.push_back(error); } };
    helper.createDatabase();

    for (const auto& error : errors)
    {
        std::printf("  FAIL  conversion reported: %s\n", error.c_str());
        ++g_failures;
    }

    sqlite3* db = helper.getDB();
    Expect("null entry point: database was created", db != nullptr);
    if (db == nullptr)
    {
        return;
    }

    Expect("the shader object was recorded with a NULL entry point",
           QueryScalar(db, "select count(*) from shaderObjects where entryPointName is null") == 1);
    Expect("the pipeline stage was recorded with an empty entry point",
           QueryScalar(db, "select count(*) from pipelineStages where entryPointName = ''") == 1);
}

} // namespace

int main()
{
    std::setvbuf(stdout, nullptr, _IONBF, 0);

    std::filesystem::path fixture;
    try
    {
        fixture = gfxrSqlite::getTestResourcesFolder() / "test1.apidump";
    }
    catch (const std::exception& e)
    {
        std::printf("  FAIL  %s\n", e.what());
        return 1;
    }

    if (!std::filesystem::exists(fixture))
    {
        std::printf("  FAIL  fixture missing: %s\n", fixture.string().c_str());
        return 1;
    }

    const auto database = std::filesystem::temp_directory_path() / "apidump_convert_test.sqlite3";
    std::error_code ignored;
    std::filesystem::remove(database, ignored);

    std::printf("converting %s\n", fixture.filename().string().c_str());

    std::vector<std::string> errors;
    gfxrSqlite::CreateDBHelper helper{ fixture.string(),
                                       database.string(),
                                       std::nullopt,
                                       /*enforceForeignKeys=*/false,
                                       [&errors](const std::string& error) { errors.push_back(error); } };
    helper.createDatabase();

    for (const auto& error : errors)
    {
        std::printf("  FAIL  conversion reported: %s\n", error.c_str());
        ++g_failures;
    }

    sqlite3* db = helper.getDB();
    Expect("database was created", db != nullptr);
    if (db == nullptr)
    {
        return 1;
    }

    // The fixture holds 288 calls, and every frame contributes one end marker, which occupies an
    // apiEvents row of its own exactly as a frame marker block does in a .gfxr.
    const int64_t calls  = QueryScalar(db, "select count(*) from apiEvents where apiEventTypeId = 2");
    const int64_t markers = QueryScalar(db, "select count(*) from apiEvents where apiEventTypeId = 1");
    std::printf("  info  %lld api calls, %lld meta events\n",
                static_cast<long long>(calls),
                static_cast<long long>(markers));
    Expect("every call in the fixture became an api event", calls == 288);
    Expect("frame markers were emitted", markers > 0);

    // Api dump frame 0 is tagged isSetupFrame, so it is bracketed with a StateBeginMarker /
    // StateEndMarker pair and folded into db frame 1 instead of getting its own frame end marker -
    // the same shape a trimmed .gfxr's initial state has. Frames 10 through 13 are real frames and
    // map to db frames 11 through 14, with no filler frames for the gap the setup region collapsed.
    Expect("frames start at 1", QueryScalar(db, "select min(id) from frames") == 1);
    Expect("the setup frame holds the setup calls",
           QueryScalar(db, "select count(*) from apiEvents where frameId = 1") > 100);
    Expect("a state begin marker brackets the setup frame",
           QueryScalar(
               db,
               "select count(*) from apiEvents e join functionNames f on f.id = e.functionNameId"
               " where f.name = 'StateBeginMarker'"
           ) == 1);
    Expect("a state end marker closes the setup frame",
           QueryScalar(
               db,
               "select count(*) from apiEvents e join functionNames f on f.id = e.functionNameId"
               " where f.name = 'StateEndMarker'"
           ) == 1);
    Expect("no filler frames were left for the range the setup region collapsed",
           QueryScalar(db, "select count(*) from frames where id > 1 and id < 11") == 0);

    // Object identity. The scene destroys objects and lets the driver hand the same addresses back,
    // which is the case the handle map exists for: a create must never resolve to a live id.
    const int64_t createCalls =
        QueryScalar(db,
                    "select count(*) from apiEvents e join functionNames f on f.id = e.functionNameId"
                    " where f.name = 'vkCreateBuffer'");
    const int64_t bufferRows     = QueryScalar(db, "select count(*) from buffers");
    const int64_t distinctBuffers = QueryScalar(db, "select count(distinct handle) from buffers");
    std::printf("  info  %lld vkCreateBuffer calls, %lld buffer rows\n",
                static_cast<long long>(createCalls),
                static_cast<long long>(bufferRows));
    Expect("every buffer create produced a row", (createCalls > 0) && (bufferRows == createCalls));
    Expect("recycled addresses did not collapse into one object", distinctBuffers == bufferRows);

    // Every id the handle map mints gets recorded alongside the raw address that produced it, so
    // e.g. a shaderModules.handle can be resolved back to the api dump's own handle value (needed
    // to build a shader extraction handle map). This must hold even for a recycled address, which
    // is exactly what the buffers above exercise.
    const int64_t handleAddressRows = QueryScalar(db, "select count(*) from apiDumpHandleAddresses");
    Expect("handle addresses were recorded", handleAddressRows > 0);
    const int64_t buffersWithAddress = QueryScalar(
        db,
        "select count(*) from buffers join apiDumpHandleAddresses"
        " on apiDumpHandleAddresses.handle = buffers.handle");
    Expect("every buffer's id resolves back to a raw address", buffersWithAddress == bufferRows);

    // Instances resolve, which only happens if the whole VkInstanceCreateInfo decoded: it carries a
    // pNext chain, a nested struct and two string arrays, so a single byte of drift loses it.
    Expect("instances were recorded", QueryScalar(db, "select count(*) from instances") > 0);
    Expect("application name survived",
           QueryScalar(db, "select count(*) from instances where applicationName != ''") > 0);

    // Command buffer contents, which is what makes the capture worth browsing at all.
    Expect("command buffer commands were recorded",
           QueryScalar(db, "select count(*) from commandBufferCommands") > 0);

    CheckHandWrittenCommands();
    CheckDeviceFeaturePNext();
    CheckRaytracingBuildGeometries();
    CheckPointerGeometryEdgeCases();
    CheckDescriptorMappingSourceData();
    CheckNullEntryPoint();

    if (g_failures == 0)
    {
        std::printf("\nThe fixture converts to a well formed database.\n");
        return 0;
    }

    std::printf("\n%d check(s) failed.\n", g_failures);
    return 1;
}
