# MSI DTB version strings used in build summaries and dtb_build_info.txt.
# Each entry corresponds to a dtb-y entry in arch/arm64/boot/dts/vtx/Makefile.
#
# Key format: DTB_VERSION_<name>  (dtb filename without .dtb, dashes → underscores)
#   e.g. "leipzig-msi-5t09.dtb"  →  DTB_VERSION_leipzig_msi_5t09
#
# For MSI boards: keep in sync with model = "Leipzig SoC - <version>" in the dtsi.

#DTB_VERSION_leipzig                    = v1.0
#DTB_VERSION_leipzig_fpga               = v1.0
#DTB_VERSION_leipzig_klink              = v1.0
#DTB_VERSION_leipzig_evm_it66121        = v1.0
#DTB_VERSION_leipzig_evm_multi_sensor   = v1.0
#DTB_VERSION_leipzig_hdk_3ch            = v1.0
#DTB_VERSION_leipzig_hdk_2ch            = v1.0
#DTB_VERSION_leipzig_hdk_kneo_pi        = v1.0
#DTB_VERSION_leipzig_msi_5t09           = msi-v1.0-20260528
DTB_VERSION_leipzig_msi_5t09           = msi-v1.1-20260626