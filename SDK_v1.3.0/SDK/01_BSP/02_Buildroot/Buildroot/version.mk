# Custom OS identity written to /etc/os-release
# Edit the values below, then rebuild.
#
#   NAME        - Human-readable OS name
#   VERSION     - Full version string shown to users (may include suffix)
#   ID          - Machine-readable OS identifier (lowercase, no spaces)
#   VERSION_ID  - Version used by scripts for comparison (keep clean)
#   PRETTY_NAME - Auto-composed from NAME + VERSION (do not set here)

OS_NAME       = MSI Buildroot
OS_VERSION    = msi-v1.1-20260602
OS_ID         = msi_buildroot
OS_VERSION_ID = $(OS_VERSION)