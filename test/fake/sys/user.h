#pragma once
#include <stdint.h>
struct kinfo_vmentry { int kve_structsize, kve_type; uint64_t kve_start, kve_end, kve_offset, kve_vn_fileid; uint32_t kve_vn_fsid;
  int kve_flags, kve_resident, kve_private_resident, kve_protection, kve_ref_count, kve_shadow_count, kve_vn_type; uint64_t kve_vn_size;
  uint32_t kve_vn_rdev; uint16_t kve_vn_mode, kve_status; int _kve_ispare[12]; char kve_path[1024]; };
