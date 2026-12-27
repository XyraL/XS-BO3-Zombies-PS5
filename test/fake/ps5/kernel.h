#pragma once
#include <stdint.h>
#include <sys/types.h>
static inline intptr_t kernel_get_root_vnode(void) { return 0; }
static inline int kernel_set_proc_rootdir(pid_t p, intptr_t v) { (void)p; (void)v; return 0; }
static inline int kernel_set_proc_jaildir(pid_t p, intptr_t v) { (void)p; (void)v; return 0; }
static inline int kernel_set_ucred_uid(pid_t p, int v) { (void)p; (void)v; return 0; }
#define kernel_set_ucred_ruid kernel_set_ucred_uid
#define kernel_set_ucred_svuid kernel_set_ucred_uid
#define kernel_set_ucred_rgid kernel_set_ucred_uid
#define kernel_set_ucred_svgid kernel_set_ucred_uid
static inline uint32_t kernel_get_fw_version(void) { return 0x14400000; }
extern uint64_t fake_authid;
static inline uint64_t kernel_get_ucred_authid(pid_t p) { (void)p; return fake_authid; }
static inline int kernel_set_ucred_authid(pid_t p, uint64_t v) { (void)p; fake_authid = v; return 0; }
intptr_t kernel_dynlib_resolve(pid_t pid, uint32_t handle, const char *nid);
