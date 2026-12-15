#!/usr/bin/env bash
set -euo pipefail
cd -- "$(dirname -- "$(readlink -f -- "${BASH_SOURCE[0]}")")"
if [[ ! -x ./MechanicalSandbox-CPP.x86_64 ]]; then
  chmod +x ./MechanicalSandbox-CPP.x86_64
fi
exec ./MechanicalSandbox-CPP.x86_64 "$@"
