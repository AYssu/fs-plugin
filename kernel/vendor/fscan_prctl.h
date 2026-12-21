/* SPDX-License-Identifier: GPL-2.0-or-later */
/*
 * FastScan prctl 接口定义
 * 内核模块和用户空间程序共享此头文件
 */

#ifndef _FSCAN_PRCTL_H
#define _FSCAN_PRCTL_H

#ifdef __KERNEL__
    // 内核空间 - 类型由 fscan.c 中的头文件提供
    #ifndef __user
        #define __user
    #endif
#else
    // 用户空间
    #include <stdint.h>
    #include <sys/types.h>
    #include <sys/prctl.h>
#endif

/* Read/write ABI: 0 means the entire request completed; negative errno means
 * failure (an already-copied prefix may still have changed). Not transactional.
 * ARM64 software top-byte tags are normalized only when TCR_EL1.TBI0 is on.
 * Kernel/noncanonical addresses are rejected. Split larger transfers into bounded calls.
 */
#define FSCAN_MAX_TRANSFER_SIZE (16UL * 1024 * 1024)

// 内存操作结构体
struct mem_operation {
    pid_t target_pid;      // 目标进程 PID
    uint64_t addr;         // 目标地址
#ifdef __KERNEL__
    void __user *buffer;   // 内核空间：用户空间缓冲区指针
#else
    void *buffer;          // 用户空间：普通指针
#endif
    uint64_t size;         // 读写大小
};

// 进程 PID 查询：pid=cmdline 时优先精确匹配完整 argv[0]，保留 comm
// 子串兼容回退；pid=comm 表示只能使用旧 comm 查询。见 ctl0 status。
struct process_pid {
#ifdef __KERNEL__
    char __user *taskname; // 内核空间：用户空间字符串指针
#else
    char *taskname;        // 用户空间：进程名字符串
#endif
    pid_t pid;             // 返回的进程 PID（内核回写）
};

/* SO query v1: first (lowest-address) exact matching file mapping. These are
 * VMA bounds and file byte offset, not ELF load bias or a guessed BSS region.
 * Input name: exact basename or absolute path rendered by native d_path,
 * excluding its optional " (deleted)" annotation. No substring or :bss matching.
 * The VMA backend does not read maps or use a userspace scratch buffer.
 */
#define FSCAN_SO_NAME_MAX 4096
#define FSCAN_SO_SCRATCH_SIZE 512 /* Legacy client source compatibility only. */
struct fscan_module_info {
    uint64_t start;
    uint64_t end;
    uint64_t file_offset;
};

struct fscan_module_query {
    int32_t pid;
    uint32_t flags;          /* Must be zero. */
    uint64_t name;           /* Userspace NUL-terminated string address. */
    uint64_t scratch;        /* Legacy field, ignored; new clients set zero. */
    uint64_t scratch_size;   /* Legacy field, ignored; new clients set zero. */
    struct fscan_module_info mapping; /* Output, valid only on success. */
    uint64_t reserved;       /* Must be zero. */
};

// 版本验证结构体（用于检查模块是否可用）
struct version_check {
    int version;           // 输入：版本号
#ifdef __KERNEL__
    char __user *message;  // 内核空间：用户空间字符串缓冲区指针
#else
    char *message;         // 用户空间：接收消息的缓冲区
#endif
    size_t message_size;   // 输入：缓冲区大小
};

// prctl 命令定义
// 项目自定义命令空间；不表示标准 prctl 或任何隐蔽性保证
// "MEM" 的 ASCII 码 + 操作类型
#define PRCTL_MEM_READ      0x4D454D01  // "MEM\x01" 
#define PRCTL_MEM_WRITE     0x4D454D02  // "MEM\x02"
#define PRCTL_PROCESS_PID   0x4D454D03  // "MEM\x03" - 获取进程PID
// 0x4D454D04 was retired; do not reuse it for another FastScan operation.
#define PRCTL_VERSION_CHECK 0x4D454D05  // "MEM\x05" - 版本验证（检查模块是否可用）
#define PRCTL_MODULE_QUERY  0x4D454D06  // PID + SO name -> file mapping snapshot
/* Explicit read-only windows; same mem_operation and completion semantics.
 * Availability depends on native helpers and actual mapping attributes.
 * EOPNOTSUPP never triggers an automatic read/write fallback. In particular,
 * KMA's fast AttrIndx values normally select Device memory on GKI, which this
 * port rejects for WB RAM. Names do not promise uncached access or speed.
 */
#define PRCTL_MEM_READ_SAFE 0x4D454D07
#define PRCTL_MEM_READ_FAST 0x4D454D08

/* Gyroscope v1: root configures one sender process (TGID), optionally one FD.
 * Off by default. Float offsets are IEEE-754 binary32 bits, in rad/s.
 * event_limit counts events modified before send, including failed sends;
 * zero means unlimited. The sender's buffer must be writable and exclusively
 * owned during send: this backend edits it in place, as documented in GYRO.md.
 */
#define PRCTL_GYRO_SET 0x4D454D09
#define PRCTL_GYRO_GET 0x4D454D0A
#define FSCAN_GYRO_ABI_VERSION 1U
#define FSCAN_GYRO_CALIBRATED 1U
#define FSCAN_GYRO_UNCALIBRATED 2U
struct fscan_gyro_config {
    uint32_t abi_version;
    uint32_t enabled;        /* 0 or 1. Disable ignores the other payload fields. */
    int32_t sender_pid;      /* Process leader PID in the configuring namespace. */
    int32_t sender_fd;       /* -1 for every connected sendto FD in this process. */
    uint32_t type_mask;      /* CALIBRATED (type 4), UNCALIBRATED (type 16), or both. */
    uint32_t rotation;       /* 0/1/2/3: offsets rotated by 0/90/180/270 degrees. */
    uint32_t x_bits;
    uint32_t y_bits;
    uint32_t event_limit;
    uint32_t reserved;       /* Must be zero. */
};
struct fscan_gyro_status {
    struct fscan_gyro_config config;
    uint32_t remaining;      /* Zero also denotes unlimited when event_limit=0. */
    uint32_t ready;          /* Hook and native helpers available, not enabled. */
};

/* Type-B direct touchscreen. Root only, one owning process/session. PREPARE
 * binds an open evdev FD; ARM commits an all-fingers-up ioctl snapshot iff
 * sequence has not changed. Coordinates use the caller's current orientation.
 * Stopping, owner death and physical slot conflicts release simulated points.
 */
#define PRCTL_TOUCH_CONFIG 0x4D454D0B
#define PRCTL_TOUCH_EVENT  0x4D454D0C
#define PRCTL_TOUCH_STOP   0x4D454D0D
#define PRCTL_TOUCH_GET    0x4D454D0E
/* Root-only, arg=0. Permanently quiesce touch before KPM unload; reload to
 * enable again. Must run through prctl, never a legacy manager's ctl0 path.
 */
#define PRCTL_TOUCH_SHUTDOWN 0x4D454D0F
#define FSCAN_TOUCH_ABI_VERSION 1U
#define FSCAN_TOUCH_MAX_POINTS 10U
#define FSCAN_TOUCH_MAX_SLOTS 32U
#define FSCAN_TOUCH_PREPARE 0U
#define FSCAN_TOUCH_ARM 1U
#define FSCAN_TOUCH_DOWN 1U
#define FSCAN_TOUCH_MOVE 2U
#define FSCAN_TOUCH_UP 3U
struct fscan_touch_config {
    uint32_t abi_version, stage;
    int32_t fd;
    uint32_t width, height, rotation; /* Current display size; rotation 0/1/2/3. */
    uint32_t slots, tool_finger;
    int32_t x_min, x_max, y_min, y_max, tracking_max, current_slot;
    uint64_t session, sequence;
};
struct fscan_touch_event {
    uint32_t abi_version, action, point, reserved;
    int32_t x, y;
    uint64_t session;
};
struct fscan_touch_status {
    uint32_t abi_version, ready, layout_source, enabled;
    uint64_t session, sequence;
    uint32_t active, evicted, slots, disconnected;
};

/* Hardware breakpoint v1: native AArch64 user threads, root-only. Default
 * mode captures one hit per ARM. CONTINUOUS opts into native kernel stepping
 * and repeated capture until DISARM/REMOVE. No software fallback, FP/PC override.
 * A TID denotes exactly one thread, never all present/future process threads.
 */
#define PRCTL_BP_CONTROL 0x4D454D10
#define PRCTL_BP_STATUS  0x4D454D11
#define PRCTL_BP_READ    0x4D454D12
#define PRCTL_BP_CALLCHAIN 0x4D454D13
#define FSCAN_BP_ABI_VERSION 1U
#define FSCAN_BP_MAX_HANDLES 8U
#define FSCAN_BP_QUEUE_SIZE 16U
#define FSCAN_BP_CONTINUOUS_QUEUE_SIZE 100U
#define FSCAN_BP_READ 1U
#define FSCAN_BP_WRITE 2U
#define FSCAN_BP_ACCESS 3U
#define FSCAN_BP_EXEC 4U
#define FSCAN_BP_INSTALL 1U
#define FSCAN_BP_ARM 2U
#define FSCAN_BP_DISARM 3U
#define FSCAN_BP_REMOVE 4U
#define FSCAN_BP_CLEAR 5U /* Only this owning process's handles. */
#define FSCAN_BP_DISABLED 1U
#define FSCAN_BP_ARMED 2U
#define FSCAN_BP_FIRED 3U
#define FSCAN_BP_DEAD 4U
#define FSCAN_BP_START_DISABLED 1U
#define FSCAN_BP_CONTINUOUS 2U /* INSTALL only; check feature before requesting. */
#define FSCAN_BP_CALLCHAIN 4U /* INSTALL opt-in; existing hit layout is unchanged. */
#define FSCAN_BP_FEATURE_ONESHOT 1U
#define FSCAN_BP_FEATURE_GPR 2U
#define FSCAN_BP_FEATURE_CONTINUOUS 4U
#define FSCAN_BP_FEATURE_CALLCHAIN 8U
#define FSCAN_BP_CALLCHAIN_DEPTH 32U
#define FSCAN_BP_CHAIN_END 1U         /* Reached a zero FP/LR, not proof of all logical frames. */
#define FSCAN_BP_CHAIN_DEPTH_LIMIT 2U
#define FSCAN_BP_CHAIN_BAD_FRAME 4U
#define FSCAN_BP_CHAIN_UNREADABLE 8U
#define FSCAN_BP_CHAIN_STACK_LIMIT 16U
#define FSCAN_BP_CHAIN_UNSUPPORTED 32U
struct fscan_bp_control {
    uint32_t abi_version, operation;
    uint64_t handle;             /* INSTALL: input zero, output opaque token. */
    int32_t tid;
    uint32_t type, length, flags; /* INSTALL only. EXEC length must be 4. */
    uint64_t address;
    uint64_t gpr_mask;           /* x0..x30, applied after original snapshot. */
    uint64_t gpr[31];            /* INSTALL/ARM; no SP/PC/PSTATE modification. */
};
struct fscan_bp_hit {
    uint64_t sequence, time_ns, address; /* address = configured watch address. */
    int32_t tid;
    uint32_t type;
    uint64_t gpr[31], sp, pc, pstate;
};
struct fscan_bp_status {
    uint32_t abi_version, reserved;
    uint64_t handle; /* Zero queries global capability and handle count. */
    uint32_t ready, features, state, queued;
    uint32_t queue_capacity, max_handles, used_handles, length;
    int32_t tid;
    uint32_t type;
    uint64_t address, hits, dropped;
};
struct fscan_bp_read {
    uint32_t abi_version, reserved;
    uint64_t handle;
    struct fscan_bp_hit hit; /* READ pops one only after successful copy-out. */
};
/* Query a queued sequence or the last successfully READ sequence. Read hit,
 * then query its chain before the next READ on that handle. No queue consume.
 * Addresses are sampled at the hit, PC first; return addresses stay unadjusted.
 * error describes a partial unwind, independently of transport success.
 */
struct fscan_bp_callchain {
    uint32_t abi_version, reserved;
    uint64_t handle, sequence;
    uint32_t depth, flags;
    int32_t error;
    uint32_t reserved2;
    uint64_t pcs[FSCAN_BP_CALLCHAIN_DEPTH];
};

// 为了兼容性，也可以使用这些别名
#define OP_READ_MEM      PRCTL_MEM_READ
#define OP_WRITE_MEM     PRCTL_MEM_WRITE
#define OP_GET_PID       PRCTL_PROCESS_PID
#define OP_VERSION_CHECK PRCTL_VERSION_CHECK
#define OP_MODULE_QUERY PRCTL_MODULE_QUERY
#define OP_READ_MEM_SAFE PRCTL_MEM_READ_SAFE
#define OP_READ_MEM_FAST PRCTL_MEM_READ_FAST

// 命令码说明:
// 0x4D454D01 = 1296387329 (十进制)
// 项目私有协议值，不据此保证与未来标准或其他 Hook 永不冲突。

#endif /* _FSCAN_PRCTL_H */

