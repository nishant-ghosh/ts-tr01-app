# About ts-tr01-app

Firmware for TROPIC01 chip.

## Directory structure

```
├── main        # main for application
│   └── api     # API definition headers
├── build       # automatic created build destination
├── docs        # Doxygen documentation build system
├── scripts     # Build support scipts
└── ts-tr01-sdk # main SDK

```

# Build environment Setup

The build system is designed to run in a **Linux-based environment**.  

There are two environment kinds in which the build can be done:
- Tropic Square Internal Environment
- Public Environment

## Tropic Square environment

Tropic Square maintains an internal build system that performs additional proprietary processing on the source code.  

The build system uses the Tropic Square environment and is configured with the `ts_sw_cfg.py` tool.
This tool is part of the `ts-install-scripts` private repository.

Inside Tropic Square environment build script invokes following command to setup required tools versions and env variables.

`source ./setup_env`

The file `ts_sw_setup.yml` lists required tools and their versions.

How to build see [Build in TS private environment](#ts-build-instructions).

## Public environment

The public build environment consists of **Docker-based environment**.
Based on Docker image that can be built from [ts-tr01-build-docker](https://github.com/tropicsquare/ts-tr01-build-docker.git) repository.
For setup instructions, refer to the `README.md` file in that  repository.
 
How to build see [Build in public environment](#pub-build-instructions).

## Dependencies

All required dependencies are already included in the Docker image.  
However, if you are building outside the Docker environment, ensure the following tools are installed:

- **CMake** – version 3.24.3 or higher  
- **Python3** – Python with packages `python3-yaml` and `python3-numpy`  
- **SRecord** – see the [SRecord project page](https://srecord.sourceforge.net/).  
  Must be available in your `PATH` environment variable.  
- **LowRISC Toolchain** – see [LowRISC toolchain releases](https://github.com/lowRISC/lowrisc-toolchains/releases).  
  Set the `RISCV_TOOLCHAIN_ROOT` environment variable to the toolchain installation directory.  

If you want to have the same binary build as official release you need to use the same versions of tools.
See `ts_sw_setup.yml` what was used.

# Build

## Prepare

Make sure submodule is up to date.
`git submodule update --init --recursive`

## Build steps

Included build scripts `./build_devel.sh` will produce FW for development chip version
and `build_tr01-c.sh` will produce FW for ACAB chip (compatible to ABAB).

## Build in TS private environment

To build the firmware in TS private environment run:

```bash
$ ./build_tr01-c.sh
```

## Build in public environment

To build using the Docker image :

```bash
$ sudo docker run --rm -v "$PWD":/data -w / tr01-build-image ./build_tr01-c.sh
```

This command:

 * Mounts the current working directory (`$PWD`) into the container at `/data`
 * Sets `/data` as the working directory
 * Runs the `build_tr01-c.sh` script inside the container (you may use `build_devel.sh` for development version)

The built FW for packaging is placed under `build/app/fw_v***.hex32`.

> [!NOTE]
> This build create just the FW binary, building FW header and digital signature is maintained out of this scope.

## Compiler directives

By default compiler directives are set for normal build and handled automatically.
Supported cmake directives overview:

* `-DCSP=<name>` - Chip support package type, currently only `umc55` supported (default).
* `-DCSP_VERSION=<name>` - select version of the CPS `development` or `tr01-c`
* `-DMEMORY=<type>` - select memory to place FW and data
* `-DVERSION_MAJOR=<n>` , `-DVERSION_MINOR=<n>`, `-DVERSION_PATCH=<n>` - select version (defaults in `version.cmake`)
* `-DSIMULATION_BUILD=<1/0>` - add some simulation support features like FTC messages (only in development version)

# Static code analysis

The CodeChecker tool is used to perform static code analysis and generate reports.

You need to install CodeChecker and dependencies. Check out the [official repository](https://github.com/Ericsson/codechecker) for guidance.

## Generating reports

There are 2 options to get reports:

1. Generate HTML report using CLI.
    - Run following commands:

    ```sh
    CodeChecker check -b "./build_devel.sh" --config ./scripts/codechecker/codechecker_config.yml
    CodeChecker parse -e html ./.codechecker/reports -o ./.codechecker/reports_html
    ```

    - Open `./.codechecker/reports_html/index.html` in your favorite web browser.

2. Use VS Code CodeChecker add-on.
    - Install the add-on from [marketplace](https://marketplace.visualstudio.com/items?itemName=codechecker.vscode-codechecker).
    - Add these lines to your VS Code's workspace settings (`.vscode/settings.json`):

    ```json
    "codechecker.executor.executablePath": <path to CodeChecker>,
    "codechecker.analyze.arguments": "--config ./scripts/codechecker/codechecker_config.yml",
    "codechecker.log.buildCommand": "./build_devel.sh",
    "codechecker.backend.compilationDatabasePath": "${workspaceFolder}/.codechecker/compile_commands.json"
    ```

    - Note: `<path to CodeChecker>` can be replaced with "CodeChecker" if the CodeChecker is available in your `$PATH`. Otherwise, you need to specify full path to the CodeChecker executable.
    - Refer to the add-on's documentation on how to run analysis. Usually, you need to click the "Run CodeChecker log" and "Analyze entire project" buttons.
    - After running analysis, errors will be available either in CodeChecker panel or in VS Code's problems tab in the bottom.

## Remarks
The current CodeChecker configuration is in YAML format, as it is more human-readable than JSON and also supports comments.
The configuration file enables some strict checkers, which may produce a lot of warnings. It is recommended to run the analysis using the full configuration at least once. After that, you can manually disable any checkers you find unnecessary.

## Build documentation

We use Doxygen (1.10.0) and LaTeX (pdfTeX 3.141592653-2.6-1.40.24 (TeX Live 2022))

### Build HTML documentation
```
$ mkdir build/
$ cd build/
$ cmake -DBUILD_DOCS=1 ..
$ make doc_doxygen
```
Generated documentation will be available in directory `build/docs/doxygen/html`.

Start reading here: `build/docs/doxygen/html/index.html`.
