/********************************************************************************
    Copyright 2025-2026 The Sokatoa Project Authors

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

#include "run_query.h"

#include <cstring>
#include <fstream>
#include <iostream>
#include <filesystem>
#include <iterator>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <variant>
#include <vector>

#include "create_db_helper.h"
#include "format/format.h"
#include "test_resources_path.h"

using gfxrSqlite::getTestResourcesFolder;

static bool runSimpleQuery(sqlite3* const dbHandle)
{
    const char* sql = "SELECT * FROM frames";
    gfxrSqlite::RunQuery query(dbHandle, sql);
    std::string err;
    bool res = query.run(&err);
    if (!err.empty())
    {
        std::cerr << "Query failed with error: " << err << '\n';
        return false;
    }
    if (!res)
    {
        std::cerr << "Query failed!\n";
        return false;
    }
    if (query.Headers()[0] != "id" || query.Headers()[1] != "beginApiEventId" || query.Headers()[2] != "endApiEventId")
    {
        std::cerr << "Unexpected headers.\n";
        return false;
    }
    if (query.Rows().size() != 2)
    {
        std::cerr << "Unexpected row count.\n";
        return false;
    }
    if (query.Rows()[0].size() != 3 || query.Rows()[1].size() != 3)
    {
        std::cerr << "Unexpected row size.\n";
        return false;
    }
    // Row 0: initial state frame (frameIndex=1)
    if (std::get<std::int64_t>(query.Rows()[0][0]) != 1)
    {
        std::cerr << "Unexpected frameIndex for initial state frame.\n";
        return false;
    }
    // Row 1: first real frame (frameIndex=10)
    if (std::get<std::int64_t>(query.Rows()[1][0]) != 10)
    {
        std::cerr << "Unexpected frame id.\n";
        return false;
    }
    std::cout << "runSimpleQuery passed\n";
    return true;
}

struct DatabaseCloser
{
    void operator()(sqlite3* dbHandle) const { gfxrSqlite::checked_sqlite3_close(dbHandle); }
};
using DatabasePtr = std::unique_ptr<sqlite3, DatabaseCloser>;

static DatabasePtr createDatabase(const std::filesystem::path& gfxrFile)
{
    std::cout << "Loading gfxr file " << gfxrFile << '\n';
    std::string dbFilename = gfxrSqlite::createNewMemoryDbFilename();
    std::optional<std::string> logFilename;

    bool errorReported = false;
    gfxrSqlite::ReportErrorHandler reportError = [&errorReported](const std::string& error) {
        std::cerr << "ERROR: " << error << '\n';
        errorReported = true;
    };

    bool enforceForeignKeys = true;
    gfxrSqlite::CreateDBHelper helper(gfxrFile.string(), dbFilename, logFilename, enforceForeignKeys, reportError);
    helper.createDatabase();
    DatabasePtr dbHandle(helper.getDB());
    if (errorReported)
    {
        std::cerr << "Failing due to reported error\n";
        return nullptr;
    }
    if (dbHandle == nullptr)
    {
        std::cerr << "Failed to create database\n";
        return nullptr;
    }
    return dbHandle;
}

static std::optional<std::string> readCaptureStartQueueSubmitIndex(sqlite3* const dbHandle)
{
    gfxrSqlite::RunQuery query(dbHandle, "SELECT value FROM metaData WHERE key = 'capture start queue submit index'");
    std::string err;
    if (!query.run(&err) || query.Rows().empty())
    {
        return std::nullopt;
    }
    return std::get<std::string>(query.Rows()[0][0]);
}

// Copies test1.gfxr with a capture start queue submit index block right after the file header.
static std::filesystem::path writeGfxrWithQueueSubmitIndex(uint64_t queueSubmitIndex)
{
    std::ifstream in(getTestResourcesFolder() / "test1.gfxr", std::ios::binary);
    const std::vector<char> bytes{ std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>() };

    gfxrecon::format::FileHeader header;
    std::memcpy(&header, bytes.data(), sizeof(header));
    const size_t headerSize = sizeof(header) + header.num_options * sizeof(gfxrecon::format::FileOptionPair);

    gfxrecon::format::CaptureStartQueueSubmitIndexCommand command = {};
    command.meta_header.block_header.type = gfxrecon::format::BlockType::kMetaDataBlock;
    command.meta_header.block_header.size = sizeof(command) - sizeof(command.meta_header.block_header);
    command.meta_header.meta_data_id = gfxrecon::format::MakeMetaDataId(
        gfxrecon::format::ApiFamilyId::ApiFamily_Vulkan,
        gfxrecon::format::MetaDataType::kCaptureStartQueueSubmitIndexCommand
    );
    command.thread_id = 1;
    command.queue_submit_index = queueSubmitIndex;

    const auto path = std::filesystem::temp_directory_path() / "gfxr-sqlite-queue-submit-index.gfxr";
    std::ofstream out(path, std::ios::binary);
    out.write(bytes.data(), headerSize);
    out.write(reinterpret_cast<const char*>(&command), sizeof(command));
    out.write(bytes.data() + headerSize, bytes.size() - headerSize);
    return path;
}

// Runs a query and renders its headers and rows as text, one line per row and cells separated by '|',
// so an assertion can compare a whole result at once and print it when it does not match.
static std::string queryText(sqlite3* const dbHandle, const std::string& sql)
{
    gfxrSqlite::RunQuery query(dbHandle, sql.c_str());
    std::string err;
    if (!query.run(&err))
    {
        return "query failed: " + err;
    }

    std::ostringstream text;
    auto writeRow = [&text](const auto& cells, auto&& writeCell) {
        for (size_t i = 0; i < cells.size(); ++i)
        {
            if (i != 0)
            {
                text << '|';
            }
            writeCell(cells[i]);
        }
        text << '\n';
    };
    writeRow(query.Headers(), [&text](const std::string& header) { text << header; });
    for (const auto& row : query.Rows())
    {
        writeRow(row, [&text](const auto& cell) {
            std::visit(
                [&text](const auto& value) {
                    if constexpr (std::is_same_v<std::decay_t<decltype(value)>, std::nullptr_t>)
                    {
                        text << "NULL";
                    }
                    else
                    {
                        text << value;
                    }
                },
                cell
            );
        });
    }
    return text.str();
}

static bool expectQuery(sqlite3* const dbHandle, const char* what, const std::string& sql, const std::string& expected)
{
    const std::string actual = queryText(dbHandle, sql);
    if (actual != expected)
    {
        std::cerr << what << " failed.\nExpected:\n" << expected << "Actual:\n" << actual;
        return false;
    }
    std::cout << what << " passed\n";
    return true;
}

// The acceleration structure build command arguments of the raytracing scene capture, converted from its api dump. The
// api dump is encoded into the same blocks a .gfxr file holds, so its arguments are recorded by the same code. A build
// info passes its geometries
// through exactly one of pGeometries and ppGeometries, and the other one is NULL. ppGeometries and ppBuildRangeInfos
// are 2D arrays: each outer element is recorded as a nested array of the structs it points at. ppGeometries used to be
// missing, a NULL pGeometries used to be an empty array, and ppBuildRangeInfos used to hold only the first range info
// of the first build info.
static bool runTwoDimensionalArrayTests(sqlite3* const dbHandle)
{
    // Every VkAccelerationStructureBuildGeometryInfoKHR struct, with its geometry count and the type and value of both
    // geometry members.
    const std::string buildInfos =
        "SELECT c.structId AS id, c.value AS geometryCount,"
        "    p.type AS pType, p.value AS pValue, pp.type AS ppType, pp.value AS ppValue"
        " FROM structMembers c"
        " JOIN structMembers p ON p.structId = c.structId AND p.name = 'pGeometries'"
        " JOIN structMembers pp ON pp.structId = c.structId AND pp.name = 'ppGeometries'"
        " WHERE c.name = 'geometryCount'";

    bool passed = true;

    // 228 build infos: 172 in vkCmdBuildAccelerationStructuresKHR pInfos arrays and 56 passed as a single struct
    // argument. 18 of them pass their geometries through ppGeometries, the scene's test cases 22 to 25.
    passed &= expectQuery(
        dbHandle,
        "every build info records both geometry members",
        "SELECT pType, ppType, COUNT(*) AS infos FROM (" + buildInfos +
            ") GROUP BY pType, ppType ORDER BY pType, ppType",
        "pType|ppType|infos\n"
        "ARRAY|const VkAccelerationStructureGeometryKHR* const*|210\n"
        "const VkAccelerationStructureGeometryKHR*|ARRAY|18\n"
    );
    passed &= expectQuery(
        dbHandle,
        "the geometry member that is not an array is NULL",
        "SELECT COUNT(*) AS infos FROM (" + buildInfos +
            ") WHERE (pType != 'ARRAY' AND pValue != 'null') OR (ppType != 'ARRAY' AND ppValue != 'null')",
        "infos\n0\n"
    );

    passed &= expectQuery(
        dbHandle,
        "pGeometries holds geometryCount structs",
        "SELECT COUNT(*) AS infos FROM (" + buildInfos +
            ") i WHERE i.pType = 'ARRAY' AND i.geometryCount != ("
            "    SELECT COUNT(*) FROM arrayMembers m WHERE m.arrayId = i.pValue AND m.type = 'STRUCT')",
        "infos\n0\n"
    );

    passed &= expectQuery(
        dbHandle,
        "ppGeometries holds geometryCount arrays",
        "SELECT COUNT(*) AS infos FROM (" + buildInfos +
            ") i WHERE i.ppType = 'ARRAY' AND i.geometryCount != ("
            "    SELECT COUNT(*) FROM arrayMembers m WHERE m.arrayId = i.ppValue AND m.type = 'ARRAY')",
        "infos\n0\n"
    );
    // 6 ppGeometries build infos with 3 geometries and 12 with 2.
    passed &= expectQuery(
        dbHandle,
        "each ppGeometries inner array holds one struct",
        "SELECT innerMember.type, COUNT(*) AS members FROM (" + buildInfos +
            ") i"
            " JOIN arrayMembers outerMember ON outerMember.arrayId = i.ppValue"
            " JOIN arrayMembers innerMember ON innerMember.arrayId = outerMember.value"
            " WHERE i.ppType = 'ARRAY'"
            " GROUP BY innerMember.type",
        "type|members\n"
        "STRUCT|42\n"
    );

    // Pair each outer element of ppBuildRangeInfos with the pInfos element at the same index. Every one of the 172
    // build infos has its own nested array of range infos. The api dump records one range info per build info rather
    // than one per geometry (sokatoa-internal#6698), so only the 103 single geometry build infos have geometryCount of
    // them. Once the layer writes them all, this becomes 172 matching build infos and 256 range infos.
    passed &= expectQuery(
        dbHandle,
        "ppBuildRangeInfos holds a nested array of range infos per build info",
        "SELECT COUNT(*) AS infos, SUM(ranges.cnt = info.value) AS matching, SUM(ranges.cnt) AS rangeInfos"
        " FROM apiEventArguments r"
        " JOIN apiEventArguments p ON p.apiEventId = r.apiEventId AND p.name = 'pInfos'"
        " JOIN arrayMembers outerRange ON outerRange.arrayId = r.value"
        " JOIN arrayMembers pInfo ON pInfo.arrayId = p.value AND pInfo.idx = outerRange.idx"
        " JOIN structMembers info ON info.structId = pInfo.value AND info.name = 'geometryCount'"
        " JOIN ("
        "    SELECT arrayId, COUNT(*) AS cnt FROM arrayMembers WHERE type = 'STRUCT' GROUP BY arrayId"
        " ) ranges ON ranges.arrayId = outerRange.value"
        " WHERE r.name = 'ppBuildRangeInfos' AND r.type = 'ARRAY' AND outerRange.type = 'ARRAY'",
        "infos|matching|rangeInfos\n"
        "172|103|172\n"
    );

    return passed;
}

static bool runTest()
{
    if (!gfxrSqlite::configSqLite3())
    {
        std::cerr << "Failed to configure sqlite3\n";
        return false;
    }

    const auto test1 = createDatabase(getTestResourcesFolder() / "test1.gfxr");
    if (!test1 || !runSimpleQuery(test1.get()))
    {
        std::cerr << "Simple query test failed\n";
        return false;
    }
    if (readCaptureStartQueueSubmitIndex(test1.get()))
    {
        std::cerr << "A file without the block got a capture start queue submit index\n";
        return false;
    }

    const auto withIndexGfxr = writeGfxrWithQueueSubmitIndex(42);
    const auto withIndex = createDatabase(withIndexGfxr);
    std::filesystem::remove(withIndexGfxr);
    if (!withIndex || readCaptureStartQueueSubmitIndex(withIndex.get()) != "42")
    {
        std::cerr << "Capture start queue submit index was not stored\n";
        return false;
    }
    std::cout << "capture start queue submit index passed\n";

    // A missing input file converts to an empty database without reporting an error, so check for it here rather
    // than fail every query below.
    const auto raytracingFile = getTestResourcesFolder() / "test_raytracing.apidump.gz";
    if (!std::filesystem::exists(raytracingFile))
    {
        std::cerr << "Test resource " << raytracingFile << " not found\n";
        return false;
    }
    const auto raytracing = createDatabase(raytracingFile);
    if (!raytracing || !runTwoDimensionalArrayTests(raytracing.get()))
    {
        std::cerr << "2D array test failed\n";
        return false;
    }
    return true;
}

int main()
{
    std::cout << "\nRunning native tests\n";

    try
    {
        if (!runTest())
        {
            std::cerr << "Test failed\n";
            return 1;
        }
    }
    catch (const std::exception& ex)
    {
        std::cerr << "Failed with exception: " << ex.what() << '\n';
        return 1;
    }
    catch (...)
    {
        std::cerr << "Failed with unknown exception \n";
        return 1;
    }

    std::cout << "test succeeded\n";
    return 0;
}
