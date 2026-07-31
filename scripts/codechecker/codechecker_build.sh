#!/bin/bash

# Exit immediately if any command fails
set -e

# Build App
./build_devel.sh

# Run CodeChecker
CodeChecker check --logfile build/compile_commands.json --config scripts/codechecker/codechecker_config.yml