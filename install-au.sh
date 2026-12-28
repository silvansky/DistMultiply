#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
exec bash libs/PluginKit/scripts/install-au.sh "build/DistMultiply_artefacts/Release/AU/DistMultiply.component" "$@"
