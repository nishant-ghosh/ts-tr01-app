#
# Query the FW version from GIT
#

# Query the description of the GIT repository state
execute_process(COMMAND git describe --dirty OUTPUT_VARIABLE GIT_DESCRIBE_TEXT)
string(STRIP ${GIT_DESCRIBE_TEXT} GIT_DESCRIBE_TEXT)


# Parse the GIT tag
execute_process(COMMAND git describe --tags --abbrev=0  OUTPUT_VARIABLE GIT_TAG)
string(SUBSTRING ${GIT_TAG} 1 -1 GIT_TAG)
string(REPLACE "." ";" VERSION_LIST ${GIT_TAG})

# temporary hack :
# v1.0.1 is only for packager change, so keep compiler directives to get the same binary
set(VERSION_MAJOR "1")
set(VERSION_MINOR "0")
set(VERSION_PATCH "0")

# Compute the version number for external identification and official FW versioning
# NOTE: the format should allow to simple compare versions using integer operation
math(EXPR VERSION_NUMBER "(${VERSION_MAJOR} << 16) + (${VERSION_MINOR} << 8) + ${VERSION_PATCH}")

add_definitions(
    -DVERSION_MAJOR=${VERSION_MAJOR}
    -DVERSION_MINOR=${VERSION_MINOR}
    -DVERSION_PATCH=${VERSION_PATCH}
    -DVERSION_NUMBER=${VERSION_NUMBER}
)
