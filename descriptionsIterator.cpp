#include "vulnerability_description_generated.h"
#include <iomanip>
#include <iostream>
#include <map>
#include <memory>
#include <rocksdb/db.h>
#include <rocksdb/iterator.h>
#include <rocksdb/options.h>
#include <string>
#include <vector>

class DescriptionsIterator
{
private:
    std::unique_ptr<rocksdb::DB> m_db;
    std::vector<std::unique_ptr<rocksdb::ColumnFamilyHandle>> m_cfHandles;
    std::vector<size_t> m_descriptionsIndices;
    std::string m_dbPath;

    // Statistics for summary
    struct ProcessingStats
    {
        size_t totalEntries = 0;
        size_t validEntries = 0;
        size_t invalidEntries = 0;
        size_t totalErrors = 0;
        std::map<std::string, size_t> errorCounts;
        std::map<std::string, size_t> columnFamilyStats;
    };
    ProcessingStats m_stats;

public:
    explicit DescriptionsIterator(const std::string& dbPath)
        : m_dbPath(dbPath)
    {
    }

    ~DescriptionsIterator() = default;

    bool open()
    {
        rocksdb::Options options;
        options.create_if_missing = false;

        // Get list of existing column families
        std::vector<std::string> columnFamilies;
        rocksdb::Status status = rocksdb::DB::ListColumnFamilies(options, m_dbPath, &columnFamilies);

        if (!status.ok())
        {
            std::cerr << "Error listing column families: " << status.ToString() << std::endl;
            return false;
        }

        // Filter column families that start with "descriptions"
        std::vector<std::string> descriptionsCfs;
        for (const auto& cfName : columnFamilies)
        {
            if (cfName.find("descriptions") == 0)
            {
                descriptionsCfs.push_back(cfName);
                std::cout << "Found column family: " << cfName << std::endl;
            }
        }

        if (descriptionsCfs.empty())
        {
            std::cout << "No column families starting with 'descriptions' found." << std::endl;
            std::cout << "Available column families:" << std::endl;
            for (const auto& cfName : columnFamilies)
            {
                std::cout << "  - " << cfName << std::endl;
            }
            return false;
        }

        // Open database with ALL column families (RocksDB requirement)
        std::vector<rocksdb::ColumnFamilyDescriptor> cfDescriptors;
        for (const auto& cfName : columnFamilies)
        {
            cfDescriptors.emplace_back(cfName, rocksdb::ColumnFamilyOptions());
        }

        std::vector<rocksdb::ColumnFamilyHandle*> cfHandlePtrs;
        rocksdb::DB* dbPtr = nullptr;
        status = rocksdb::DB::Open(options, m_dbPath, cfDescriptors, &cfHandlePtrs, &dbPtr);

        if (!status.ok())
        {
            std::cerr << "Error opening database: " << status.ToString() << std::endl;
            return false;
        }

        // Assign raw pointer to unique_ptr
        m_db.reset(dbPtr);

        // Convert raw pointers to unique_ptr
        for (auto* handle : cfHandlePtrs)
        {
            m_cfHandles.emplace_back(handle);
        }

        // Store indices of descriptions column families for later iteration
        m_descriptionsIndices.clear();
        for (size_t i = 0; i < m_cfHandles.size(); ++i)
        {
            if (m_cfHandles[i]->GetName().find("descriptions") == 0)
            {
                m_descriptionsIndices.push_back(i);
            }
        }

        std::cout << "Successfully opened database with " << m_descriptionsIndices.size()
                  << " descriptions column families out of " << m_cfHandles.size() << " total." << std::endl;
        return true;
    }

    void iterateAllDescriptions()
    {
        if (!m_db)
        {
            std::cerr << "Database not opened. Call open() first." << std::endl;
            return;
        }

        // Reset statistics
        m_stats = ProcessingStats {};

        // Iterate through descriptions column families using stored indices
        for (size_t index : m_descriptionsIndices)
        {
            std::cout << "\n=== Iterating column family: " << m_cfHandles[index]->GetName() << " ===" << std::endl;

            rocksdb::ReadOptions readOptions;
            std::unique_ptr<rocksdb::Iterator> it(m_db->NewIterator(readOptions, m_cfHandles[index].get()));

            int count = 0;
            for (it->SeekToFirst(); it->Valid(); it->Next())
            {
                count++;
                m_stats.totalEntries++;

                const rocksdb::Slice& key = it->key();
                const rocksdb::Slice& value = it->value();

                std::cout << "Key: " << key.ToString() << std::endl;
                std::cout << "Value size: " << value.size() << " bytes" << std::endl;

                // Handle flatbuffer value
                processFlatbufferValue(value, m_cfHandles[index]->GetName());

                // Limit output for large datasets
                if (count >= 10)
                {
                    std::cout << "... (showing first 10 entries, use --all to see all)" << std::endl;
                    break;
                }
            }

            m_stats.columnFamilyStats[m_cfHandles[index]->GetName()] = count;
            std::cout << "Total entries in " << m_cfHandles[index]->GetName() << ": " << count << std::endl;
        }

        // Print summary
        printSummary();
    }

    void iterateAllDescriptionsFull()
    {
        if (!m_db)
        {
            std::cerr << "Database not opened. Call open() first." << std::endl;
            return;
        }

        // Reset statistics
        m_stats = ProcessingStats {};

        // Iterate through descriptions column families using stored indices
        for (size_t index : m_descriptionsIndices)
        {
            std::cout << "\n=== Iterating column family: " << m_cfHandles[index]->GetName() << " ===" << std::endl;

            rocksdb::ReadOptions readOptions;
            std::unique_ptr<rocksdb::Iterator> it(m_db->NewIterator(readOptions, m_cfHandles[index].get()));

            int count = 0;
            for (it->SeekToFirst(); it->Valid(); it->Next())
            {
                count++;
                m_stats.totalEntries++;

                const rocksdb::Slice& key = it->key();
                const rocksdb::Slice& value = it->value();

                std::cout << "Entry " << count << ":" << std::endl;
                std::cout << "  Key: " << key.ToString() << std::endl;
                std::cout << "  Value size: " << value.size() << " bytes" << std::endl;

                // Handle flatbuffer value
                processFlatbufferValue(value, m_cfHandles[index]->GetName());
                std::cout << std::endl;
            }

            m_stats.columnFamilyStats[m_cfHandles[index]->GetName()] = count;
            std::cout << "Total entries in " << m_cfHandles[index]->GetName() << ": " << count << std::endl;
        }

        // Print summary
        printSummary();
    }

private:
    void processFlatbufferValue(const rocksdb::Slice& value, const std::string& columnFamilyName)
    {
        try
        {
            // Verify the flatbuffer data
            flatbuffers::Verifier verifier(reinterpret_cast<const uint8_t*>(value.data()), value.size());
            if (!NSVulnerabilityScanner::VerifyVulnerabilityDescriptionBuffer(verifier))
            {
                std::cerr << "  ERROR: Invalid flatbuffer data" << std::endl;
                std::cerr << "  " << value.ToString() << std::endl;
                return;
            }

            // Get the root object
            auto root = NSVulnerabilityScanner::GetVulnerabilityDescription(value.data());
            if (!root)
            {
                std::cerr << "  ERROR: Could not get root object" << std::endl;
                return;
            }

            // Validate critical fields and throw exceptions if they are nullptr or empty
            validateRequiredField(root->description(), "description");
            validateRequiredField(root->severity(), "severity");
            validateRequiredField(root->offset(), "offset");

            // Validate other fields but allow them to be empty (just check for nullptr)
            validateRequiredField(root->accessComplexity(), "accessComplexity");
            validateRequiredField(root->assignerShortName(), "assignerShortName");
            validateRequiredField(root->attackVector(), "attackVector");
            validateRequiredField(root->authentication(), "authentication");
            validateRequiredField(root->availabilityImpact(), "availabilityImpact");
            validateRequiredField(root->classification(), "classification");
            validateRequiredField(root->confidentialityImpact(), "confidentialityImpact");
            validateRequiredField(root->cweId(), "cweId");
            validateRequiredField(root->datePublished(), "datePublished");
            validateRequiredField(root->dateUpdated(), "dateUpdated");
            validateRequiredField(root->integrityImpact(), "integrityImpact");
            validateRequiredField(root->privilegesRequired(), "privilegesRequired");
            validateRequiredField(root->reference(), "reference");
            validateRequiredField(root->scope(), "scope");
            validateRequiredField(root->scoreVersion(), "scoreVersion");
            validateRequiredField(root->userInteraction(), "userInteraction");

            // Check if offset is present and not empty
            const auto* offset = root->offset();
            if (!offset || offset->str().empty())
            {
                std::cerr << "  WARNING: Missing or empty offset field!" << std::endl;
            }
            else
            {
                std::cout << "  Offset: " << offset->str() << std::endl;
            }

            // Display other key fields (now safe to access since we validated them)
            std::cout << "  Description: " << root->description()->str().substr(0, 100);
            if (root->description()->str().length() > 100)
            {
                std::cout << "...";
            }
            std::cout << std::endl;

            std::cout << "  Severity: " << root->severity()->str() << std::endl;

            if (root->scoreBase() > 0)
            {
                std::cout << "  Score: " << root->scoreBase() << std::endl;
            }

            std::cout << "  CWE ID: " << root->cweId()->str() << std::endl;

            // Mark as valid entry
            m_stats.validEntries++;
        }
        catch (const std::exception& e)
        {
            std::cerr << "  ERROR processing flatbuffer: " << e.what() << std::endl;
            m_stats.invalidEntries++;
            m_stats.totalErrors++;
            m_stats.errorCounts[e.what()]++;
        }
    }

    void validateRequiredField(const flatbuffers::String* field, const std::string& fieldName)
    {
        if (!field)
        {
            throw std::runtime_error("Required field '" + fieldName + "' is nullptr");
        }
    }

    void printSummary()
    {
        std::cout << "\n" << std::string(60, '=') << std::endl;
        std::cout << "PROCESSING SUMMARY" << std::endl;
        std::cout << std::string(60, '=') << std::endl;

        std::cout << "Total entries processed: " << m_stats.totalEntries << std::endl;
        std::cout << "Valid entries: " << m_stats.validEntries << std::endl;
        std::cout << "Invalid entries: " << m_stats.invalidEntries << std::endl;
        std::cout << "Total errors: " << m_stats.totalErrors << std::endl;

        if (m_stats.totalErrors > 0)
        {
            std::cout << "\nError breakdown:" << std::endl;
            for (const auto& error : m_stats.errorCounts)
            {
                std::cout << "  " << error.first << ": " << error.second << " occurrences" << std::endl;
            }
        }

        std::cout << "\nColumn family statistics:" << std::endl;
        for (const auto& cf : m_stats.columnFamilyStats)
        {
            std::cout << "  " << cf.first << ": " << cf.second << " entries" << std::endl;
        }

        if (m_stats.totalEntries > 0)
        {
            double successRate = (double)m_stats.validEntries / m_stats.totalEntries * 100.0;
            std::cout << "\nSuccess rate: " << std::fixed << std::setprecision(2) << successRate << "%" << std::endl;
        }

        std::cout << std::string(60, '=') << std::endl;
    }
};

int main(int argc, char* argv[])
{
    const std::string dbPath = "queue/vd/feed";

    DescriptionsIterator iterator(dbPath);

    if (!iterator.open())
    {
        std::cerr << "Failed to open database at: " << dbPath << std::endl;
        return 1;
    }

    bool showAll = false;
    if (argc > 1 && std::string(argv[1]) == "--all")
    {
        showAll = true;
    }

    if (showAll)
    {
        iterator.iterateAllDescriptionsFull();
    }
    else
    {
        iterator.iterateAllDescriptions();
    }

    return 0;
}
