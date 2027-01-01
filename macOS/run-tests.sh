#!/bin/bash
set -euo pipefail

readonly script_dir="$(
	cd -- "$(dirname -- "${BASH_SOURCE[0]}")"
	pwd
)"
readonly configuration="${CONFIGURATION:-Debug}"
readonly app_dir="${script_dir}/App"
readonly executable="${app_dir}/Siv3D-Test.app/Contents/MacOS/Siv3D-Test"

xcode_args=(
	-quiet
	-project "${script_dir}/OpenSiv3D.xcodeproj"
	-scheme Siv3D-Test
	-configuration "${configuration}"
	-destination "platform=macOS,arch=$(uname -m)"
)

if [[ "${1-}" == --derived-data-path ]]; then
	if [[ -z "${2-}" || "${2-}" == -* ]]; then
		echo "Expected a directory after --derived-data-path" >&2
		exit 2
	fi
	xcode_args+=(-derivedDataPath "$2")
	shift 2
fi

python3 "${script_dir}/../tools/check_test_projects.py"
xcodebuild "${xcode_args[@]}" CODE_SIGNING_ALLOWED=NO build

cd "${app_dir}"
exec "${executable}" --test-only "$@"
