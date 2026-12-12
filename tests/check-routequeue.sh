#!/bin/bash
# Two-party Cruiser holds after the Gewan realignment (docs/RouteQueue.md).
set -eu
cd "$(dirname "$0")/.."
exec bash tests/check-queue-recovery.sh --routequeue
