# Wazuh Vulnerability Descriptions Validator

This tool validates and iterates through vulnerability descriptions stored in a RocksDB database. It processes flatbuffer-encoded vulnerability data and provides detailed validation reports.

## Prerequisites

- CMake 3.16 or higher
- C++17 compatible compiler
- vcpkg package manager
- curl (for downloading the vulnerability database)

## Setup

### 1. Download the Vulnerability Database

First, download and extract the vulnerability database to your execution directory:

```bash
# Download the vulnerability database
curl -LO http://packages.wazuh.com/deps/vulnerability_model_database/vd_1.0.0_vd_4.13.0.tar.xz

# Extract the database
tar -xf vd_1.0.0_vd_4.13.0.tar.xz
```

This will create the `queue/vd/feed` directory containing the RocksDB database with vulnerability descriptions.

### 2. Install Dependencies with vcpkg

The tool uses vcpkg to manage dependencies. The required packages are:
- `rocksdb`: For database operations
- `flatbuffers`: For data serialization/deserialization

```bash
# Install dependencies
vcpkg install rocksdb flatbuffers
```

## Compilation

### Using CMake with vcpkg

```bash
# Create build directory
mkdir build
cd build

# Configure with CMake (adjust the vcpkg toolchain path as needed)
cmake .. -DCMAKE_TOOLCHAIN_FILE=/path/to/vcpkg/scripts/buildsystems/vcpkg.cmake

# Build the project
cmake --build .
```

### Alternative: Using CMake Presets

The project includes CMake presets for easier configuration:

```bash
# Configure using presets
cmake --preset default

# Build using presets
cmake --build --preset default
```

## Usage

### Basic Execution

Run the tool from the build directory:

```bash
./descriptions_iterator
```

This will:
- Connect to the database at `queue/vd/feed`
- Process all vulnerability descriptions
- Show the first 10 entries from each column family
- Display a summary report

### Show All Entries

To see all entries (not just the first 10):

```bash
./descriptions_iterator --all
```

## Output Interpretation

### Entry Information

For each vulnerability description, the tool displays:

- **Key**: The database key for the entry
- **Value size**: Size of the flatbuffer data in bytes
- **Offset**: Unique identifier for the vulnerability
- **Description**: First 100 characters of the vulnerability description
- **Severity**: Vulnerability severity level
- **Score**: CVSS base score (if available)
- **CWE ID**: Common Weakness Enumeration identifier

### Validation Results

The tool validates the following fields:

#### Required Fields:
- `description`
- `severity`
- `offset`
- `accessComplexity`
- `assignerShortName`
- `attackVector`
- `authentication`
- `availabilityImpact`
- `classification`
- `confidentialityImpact`
- `cweId`
- `datePublished`
- `dateUpdated`
- `integrityImpact`
- `privilegesRequired`
- `reference`
- `scope`
- `scoreVersion`
- `userInteraction`

### Summary Report

At the end of execution, the tool provides a comprehensive summary:

```
============================================================
PROCESSING SUMMARY
============================================================
Total entries processed: 1234
Valid entries: 1200
Invalid entries: 34
Total errors: 34

Error breakdown:
  Required field 'description' is nullptr: 15 occurrences
  Required field 'severity' is nullptr: 12 occurrences
  Invalid flatbuffer data: 7 occurrences

Column family statistics:
  descriptions_2023: 800 entries
  descriptions_2024: 434 entries

Success rate: 97.24%
============================================================
```

### Error Types

- **Invalid flatbuffer data**: The data cannot be parsed as a valid flatbuffer
- **Required field is nullptr**: Critical fields are missing
- **Field is nullptr**: Non-critical fields are missing (but the entry is still valid)

## Database Structure

The tool expects a RocksDB database with column families that start with "descriptions". Each entry contains:
- **Key**: Database identifier
- **Value**: Flatbuffer-encoded vulnerability description

The flatbuffer schema includes all CVSS and vulnerability metadata fields as defined in `vulnerability_descriptions.fbs`.

## Troubleshooting

### Common Issues

1. **Database not found**: Ensure the vulnerability database is extracted to `queue/vd/feed`
2. **No column families found**: Verify the database contains column families starting with "descriptions"
3. **Compilation errors**: Check that vcpkg dependencies are properly installed
4. **Permission errors**: Ensure read access to the database directory

### Debug Information

The tool provides detailed error messages for:
- Database connection issues
- Flatbuffer parsing errors
- Missing or invalid fields
- Column family discovery

## Dependencies

- **RocksDB**: High-performance embedded database
- **Flatbuffers**: Efficient serialization library
- **CMake**: Build system
- **vcpkg**: Package manager for C++ dependencies
