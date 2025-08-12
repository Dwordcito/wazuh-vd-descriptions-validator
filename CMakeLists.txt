cmake_minimum_required(VERSION 3.16)
project(descriptions_iterator)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find RocksDB
find_package(RocksDB REQUIRED)

# Find Flatbuffers
find_package(Flatbuffers REQUIRED)

# Create executable
add_executable(descriptions_iterator descriptionsIterator.cpp)

# Link libraries
target_link_libraries(descriptions_iterator 
    RocksDB::rocksdb
    flatbuffers::flatbuffers
)
