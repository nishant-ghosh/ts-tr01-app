#!/bin/bash

L2_API_DEF=$TS_REPO_ROOT/docs/user_api/tropic01_L2_api.yml
L2_API_TEX_OUTPUT=$TS_REPO_ROOT/docs/user_api/tropic01_L2_api.tex
L2_API_PYTHON_OUTPUT=$TS_REPO_ROOT/docs/user_api/tropic01_L2_api.py
L2_API_HEADER_OUTPUT=$TS_REPO_ROOT/main/api/tropic01_l2_api.h

L3_API_DEF=$TS_REPO_ROOT/docs/user_api/tropic01_L3_api.yml
L3_API_TEX_OUTPUT=$TS_REPO_ROOT/docs/user_api/tropic01_L3_api.tex
L3_API_PYTHON_OUTPUT=$TS_REPO_ROOT/docs/user_api/tropic01_L3_api.py
L3_API_HEADER_OUTPUT=$TS_REPO_ROOT/main/api/tropic01_l3_api.h

echo "########################################################################"
echo "Generating L2 Layer..."
echo "########################################################################"

api_generator \
    -i $L2_API_DEF \
    -t l2_api.tex.j2 \
    -o $L2_API_TEX_OUTPUT $L2_API_PYTHON_OUTPUT $L2_API_HEADER_OUTPUT \
    -v

echo "########################################################################"
echo "Generating L3 Layer..."
echo "########################################################################"

api_generator \
    -i $L3_API_DEF \
    -t l3_api.tex.j2 l3_api.py.j2 l3_api.h.j2 \
    -o $L3_API_TEX_OUTPUT $L3_API_PYTHON_OUTPUT $L3_API_HEADER_OUTPUT \
    -v

echo "########################################################################"
echo "Generating User Configuration Objects"
echo "########################################################################"

ordt_run.sh -parms $TS_REPO_ROOT/scripts/param_file \
            -tslatexdoc $TS_REPO_ROOT/docs/user_api/tropic01_application_co.tex \
            -cheader $TS_REPO_ROOT/main/api/tropic01_application_co.h \
            -xml $TS_REPO_ROOT/docs/user_api/tropic01_application_co.xml \
            $TS_REPO_ROOT/docs/user_api/tropic01_application_co.rdl

ts_mem_map_generate.py      --source-file $TS_REPO_ROOT/docs/user_api/tropic01_application_co.yml \
                            --py-file     $TS_REPO_ROOT/docs/user_api/tropic01_application_co.py \
                            --force

# Format L3 Latex Commands with style used in datasheet.
sed -i 's/\([a-zA-Z0-9_=]*\) L2 Request Frame/\\TsApiCmd{\1} L2 Request Frame/' $TS_REPO_ROOT/docs/user_api/tropic01_application_co.tex
sed -i 's/\([a-zA-Z0-9_=]*\) L3 Command packet/\\TsApiCmd{\1} L3 Command packet/' $TS_REPO_ROOT/docs/user_api/tropic01_application_co.tex
sed -i 's/\([a-zA-Z0-9_=]*\) L3 Field/\\TsApiCmd{\1} field/' $TS_REPO_ROOT/docs/user_api/tropic01_application_co.tex
sed -i 's/\([a-zA-Z0-9_=]*\) L2 Field/\\TsApiCmd{\1} field/' $TS_REPO_ROOT/docs/user_api/tropic01_application_co.tex

sed -i 's/\([a-zA-Z0-9_=]*\) L3 Command packet/\\TsApiCmd{\1} L3 Command packet/' $L3_API_TEX_OUTPUT
sed -i 's/\([a-zA-Z0-9_=]*\) L3 Field/\\TsApiCmdFld{\1} field/' $L3_API_TEX_OUTPUT
sed -i 's/\([a-zA-Z0-9_=]*\) L3 Field/\\TsApiCmdFld{\1} field/' $L3_API_TEX_OUTPUT

sed -i 's/\([a-zA-Z0-9_=]*\) L3 Command packet/\\TsApiCmd{\1} L3 Command packet/' $L2_API_TEX_OUTPUT
sed -i 's/\([a-zA-Z0-9_=]*\) L3 Field/\\TsApiCmdFld{\1} field/' $L2_API_TEX_OUTPUT
sed -i 's/\([a-zA-Z0-9_=]*\) L3 Field/\\TsApiCmdFld{\1} field/' $L2_API_TEX_OUTPUT
