#ifndef C_DRIVER_H
#define C_DRIVER_H

#include <sys/types.h>
#include <cstdint>
#include <cstddef>
#include <cstring>
#include "fscan_prctl.h"
#include <cerrno>
#include <cstdio>
#include <dirent.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <linux/input.h>

// ARM64 client ABI. Copy this header together with fscan_prctl.h.
static_assert(sizeof(void*) == 8, "FastScan requires a native 64-bit client");
static_assert(sizeof(mem_operation) == 32 && offsetof(mem_operation, addr) == 8,
              "FastScan memory ABI");
static_assert(sizeof(process_pid) == 16 && sizeof(version_check) == 24,
              "FastScan PID/handshake ABI");
static_assert(sizeof(fscan_module_query) == 64 &&
              offsetof(fscan_module_query, mapping) == 32, "FastScan SO ABI");
static_assert(sizeof(fscan_gyro_config) == 40 && sizeof(fscan_gyro_status) == 48,
              "FastScan gyroscope ABI");
static_assert(sizeof(fscan_bp_control) == 296 && sizeof(fscan_bp_hit) == 304 &&
              sizeof(fscan_bp_status) == 80 && sizeof(fscan_bp_read) == 320,
              "FastScan hardware breakpoint ABI");

class c_driver {
private:
    pid_t target_pid = -1;

public:
    // Protocol handshake only; this does not compare the KPM build version.
    bool check_available() const {
        char message[32] = {};
        version_check check = {20241105, message, sizeof(message)};
        if (prctl(PRCTL_VERSION_CHECK, (unsigned long)&check, 0UL, 0UL, 0UL) != 0)
            return false;
        if (std::memcmp(message, "hello world", sizeof("hello world")) != 0) {
            errno = EPROTO;
            return false;
        }
        return true;
    }

    // Exact argv[0] when pid=cmdline; short comm compatibility remains.
    // Pass the original name so overlong input is rejected, never truncated.
    bool init_by_name(const char* process_name) {
        target_pid = find_package_pid(process_name);
        return target_pid > 0;
    }
    
    // 通过 PID 直接初始化
    bool init_pid(pid_t pid) {
        if (pid <= 0) { target_pid = -1; errno = EINVAL; return false; }
        target_pid = pid;
        return true;
    }
    
    // 获取当前目标 PID
    pid_t get_pid() const { return target_pid; }

    // Kernel VMA query; exact basename or absolute native d_path path.
    bool get_module_info(pid_t pid, const char* name, fscan_module_info& out) const {
        fscan_module_query query = {};
        out = {};
        query.pid = pid;
        query.name = (uint64_t)(uintptr_t)name;
        if (prctl(PRCTL_MODULE_QUERY, (unsigned long)&query, 0UL, 0UL, 0UL) != 0)
            return false;
        out = query.mapping;
        return true;
    }

    bool get_module_info(const char* name, fscan_module_info& out) const {
        return get_module_info(target_pid, name, out);
    }

    // Mapping start, not ELF load bias. Use get_module_info for file offset.
    uintptr_t get_module_base(pid_t pid, const char* name) const {
        fscan_module_info out;
        return get_module_info(pid, name, out) ? (uintptr_t)out.start : 0;
    }

    uintptr_t get_module_base(const char* name) const {
        return get_module_base(target_pid, name);
    }
    
    // 原始读取内存
    bool read(uintptr_t addr, void *buffer, size_t size) const {
        mem_operation op = {target_pid, addr, buffer, size};
        return prctl(PRCTL_MEM_READ, (unsigned long)&op, 0UL, 0UL, 0UL) == 0;
    }

    // Resident-only window reads: missing target pages fail without fault-in.
    // Inspect errno on failure, including EOPNOTSUPP;
    // neither method silently selects read(). Names do not guarantee speed
    // or uncached access. No safe/fast write interface exists in this port.
    bool read_safe(uintptr_t addr, void *buffer, size_t size) const {
        mem_operation op = {target_pid, addr, buffer, size};
        return prctl(PRCTL_MEM_READ_SAFE, (unsigned long)&op, 0UL, 0UL, 0UL) == 0;
    }
    bool read_fast(uintptr_t addr, void *buffer, size_t size) const {
        mem_operation op = {target_pid, addr, buffer, size};
        return prctl(PRCTL_MEM_READ_FAST, (unsigned long)&op, 0UL, 0UL, 0UL) == 0;
    }
    
    // 原始写入内存
    bool write(uintptr_t addr, const void *buffer, size_t size) const {
        mem_operation op = {target_pid, addr, const_cast<void*>(buffer), size};
        return prctl(PRCTL_MEM_WRITE, (unsigned long)&op, 0UL, 0UL, 0UL) == 0;
    }
    
    pid_t find_package_pid(const char* package_name) const {
        if (!package_name || !*package_name) { errno = EINVAL; return -1; }
        process_pid query = {const_cast<char*>(package_name), 0};
        if (prctl(PRCTL_PROCESS_PID, (unsigned long)&query, 0UL, 0UL, 0UL) != 0)
            return -1;
        if (query.pid <= 0) { errno = ESRCH; return -1; }
        return query.pid;
    }

    // Gyroscope control is independent of target_pid. See ../fscan-prctlhook/GYRO.md.
    bool configure_gyro(const fscan_gyro_config& config) const {
        return prctl(PRCTL_GYRO_SET, (unsigned long)&config, 0UL, 0UL, 0UL) == 0;
    }
    bool disable_gyro() const {
        fscan_gyro_config config = {};
        config.abi_version = FSCAN_GYRO_ABI_VERSION;
        return configure_gyro(config);
    }
    bool get_gyro_status(fscan_gyro_status& status) const {
        status = {};
        return prctl(PRCTL_GYRO_GET, (unsigned long)&status, 0UL, 0UL, 0UL) == 0;
    }
    // ===== 模板方法：简化读写 =====
    
    // 模板方法：读取指定类型
    template<typename T>
    bool read_value(uintptr_t addr, T& value) const {
        return read(addr, &value, sizeof(T));
    }

    template<typename T>
    bool read_safe_value(uintptr_t addr, T& value) const {
        return read_safe(addr, &value, sizeof(T));
    }

    template<typename T>
    bool read_fast_value(uintptr_t addr, T& value) const {
        return read_fast(addr, &value, sizeof(T));
    }
    
    // 模板方法：写入指定类型
    template<typename T>
    bool write_value(uintptr_t addr, const T& value) const {
        return write(addr, &value, sizeof(T));
    }
    
    // ===== 便捷方法：读取常用类型 =====
    
    bool read_int(uintptr_t addr, int& value) const {
        return read(addr, &value, sizeof(int));
    }
    
    bool read_uint(uintptr_t addr, unsigned int& value) const {
        return read(addr, &value, sizeof(unsigned int));
    }
    
    bool read_float(uintptr_t addr, float& value) const {
        return read(addr, &value, sizeof(float));
    }
    
    bool read_double(uintptr_t addr, double& value) const {
        return read(addr, &value, sizeof(double));
    }
    
    bool read_long(uintptr_t addr, long& value) const {
        return read(addr, &value, sizeof(long));
    }
    
    bool read_short(uintptr_t addr, short& value) const {
        return read(addr, &value, sizeof(short));
    }
    
    bool read_char(uintptr_t addr, char& value) const {
        return read(addr, &value, sizeof(char));
    }
    
    bool read_bool(uintptr_t addr, bool& value) const {
        return read(addr, &value, sizeof(bool));
    }
    
    // 读取字符串（最多 size 字节）
    bool read_string(uintptr_t addr, char* buffer, size_t size) const {
        return read(addr, buffer, size);
    }
    
    // ===== 便捷方法：写入常用类型 =====
    
    bool write_int(uintptr_t addr, int value) const {
        return write(addr, &value, sizeof(int));
    }
    
    bool write_uint(uintptr_t addr, unsigned int value) const {
        return write(addr, &value, sizeof(unsigned int));
    }
    
    bool write_float(uintptr_t addr, float value) const {
        return write(addr, &value, sizeof(float));
    }
    
    bool write_double(uintptr_t addr, double value) const {
        return write(addr, &value, sizeof(double));
    }
    
    bool write_long(uintptr_t addr, long value) const {
        return write(addr, &value, sizeof(long));
    }
    
    bool write_short(uintptr_t addr, short value) const {
        return write(addr, &value, sizeof(short));
    }
    
    bool write_char(uintptr_t addr, char value) const {
        return write(addr, &value, sizeof(char));
    }
    
    bool write_bool(uintptr_t addr, bool value) const {
        return write(addr, &value, sizeof(bool));
    }
};

// Process-owned hardware breakpoint handles; each TID selects one thread.
// Default arm captures one hit; continuous=true keeps listening until pause.
// Handle limits are management capacity, not a
// promise of available hardware slots. Inspect errno on every failed call.
class c_breakpoint {
    static bool call(int command, void* request) {
        for (unsigned int i = 0; i < 100; ++i) {
            if (prctl(command, (unsigned long)request, 0UL, 0UL, 0UL) == 0) return true;
            if (errno != EBUSY) return false;
            usleep(1000);
        }
        errno = EBUSY; return false;
    }
    static bool control(uint32_t operation, uint64_t handle) {
        fscan_bp_control request{};
        request.abi_version = FSCAN_BP_ABI_VERSION;
        request.operation = operation; request.handle = handle;
        return call(PRCTL_BP_CONTROL, &request);
    }
public:
    static bool install(pid_t tid, uintptr_t address, uint32_t type, uint32_t length,
                        uint64_t& handle, bool start_disabled = false, bool continuous = false, bool callchain = false) {
        handle = 0;
        fscan_bp_control request{};
        request.abi_version = FSCAN_BP_ABI_VERSION;
        request.operation = FSCAN_BP_INSTALL; request.tid = tid;
        request.address = address; request.type = type; request.length = length;
        request.flags = (start_disabled ? FSCAN_BP_START_DISABLED : 0) |
                        (continuous ? FSCAN_BP_CONTINUOUS : 0) | (callchain ? FSCAN_BP_CALLCHAIN : 0);
        if (!call(PRCTL_BP_CONTROL, &request)) return false;
        handle = request.handle; return true;
    }
    static bool arm(uint64_t handle, uint64_t mask = 0, const uint64_t* gpr = nullptr) {
        if ((mask >> 31) || (mask && !gpr)) { errno = EINVAL; return false; }
        fscan_bp_control request{};
        request.abi_version = FSCAN_BP_ABI_VERSION;
        request.operation = FSCAN_BP_ARM; request.handle = handle;
        request.gpr_mask = mask;
        if (mask) std::memcpy(request.gpr, gpr, sizeof(request.gpr));
        return call(PRCTL_BP_CONTROL, &request);
    }
    static bool disarm(uint64_t handle) { return control(FSCAN_BP_DISARM, handle); }
    static bool remove(uint64_t handle) { return control(FSCAN_BP_REMOVE, handle); }
    static bool pause(uint64_t handle) { return disarm(handle); }
    static bool resume(uint64_t handle) { return arm(handle); }
    static bool clear_owned() { return control(FSCAN_BP_CLEAR, 0); }
    static bool get_status(fscan_bp_status& out, uint64_t handle = 0) {
        out = {};
        fscan_bp_status request{};
        request.abi_version = FSCAN_BP_ABI_VERSION; request.handle = handle;
        if (!call(PRCTL_BP_STATUS, &request)) return false;
        out = request; return true;
    }
    static bool read(uint64_t handle, fscan_bp_hit& out) {
        out = {};
        fscan_bp_read request{};
        request.abi_version = FSCAN_BP_ABI_VERSION; request.handle = handle;
        if (!call(PRCTL_BP_READ, &request)) return false;
        out = request.hit; return true;
    }
    static bool callchain(uint64_t handle, uint64_t sequence, fscan_bp_callchain& out) {
        out = {};
        fscan_bp_callchain request{};
        request.abi_version = FSCAN_BP_ABI_VERSION;
        request.handle = handle; request.sequence = sequence;
        if (!call(PRCTL_BP_CALLCHAIN, &request)) return false;
        out = request; return true;
    }
    // Shared module pre-stop: also shuts down touch until the next reload.
    // Use only for a controlled, serialized module update/unload.
    static bool prepare_unload() { return call(PRCTL_TOUCH_SHUTDOWN, nullptr); }
};

// One owner per touchscreen, independent from the memory target PID.
// Call from one thread. Initialize with every physical finger lifted.
class c_touch {
    int fd_ = -1;
    pid_t owner_ = 0;
    uint64_t session_ = 0;
    static bool bit(const unsigned long* bits, unsigned int n) {
        return (bits[n / (8 * sizeof(long))] >> (n % (8 * sizeof(long)))) & 1;
    }
    static int call(int command, void* request) {
        for (unsigned int i = 0; i < 100; ++i) {
            int ret = prctl(command, (unsigned long)request, 0UL, 0UL, 0UL);
            if (!ret || errno != EBUSY) return ret;
            usleep(1000);
        }
        errno = EBUSY; return -1;
    }
    static bool describe(int fd, fscan_touch_config& c) {
        unsigned long props[(INPUT_PROP_MAX + 8 * sizeof(long)) / (8 * sizeof(long))] = {};
        unsigned long keys[(KEY_MAX + 8 * sizeof(long)) / (8 * sizeof(long))] = {};
        input_absinfo slot{}, x{}, y{}, tracking{};
        if (ioctl(fd, EVIOCGPROP(sizeof(props)), props) < 0 || !bit(props, INPUT_PROP_DIRECT) ||
            ioctl(fd, EVIOCGBIT(EV_KEY, sizeof(keys)), keys) < 0 || !bit(keys, BTN_TOUCH) ||
            ioctl(fd, EVIOCGABS(ABS_MT_SLOT), &slot) < 0 || slot.minimum != 0 ||
            slot.maximum < 0 || slot.maximum >= (int)FSCAN_TOUCH_MAX_SLOTS ||
            ioctl(fd, EVIOCGABS(ABS_MT_POSITION_X), &x) < 0 ||
            ioctl(fd, EVIOCGABS(ABS_MT_POSITION_Y), &y) < 0 ||
            ioctl(fd, EVIOCGABS(ABS_MT_TRACKING_ID), &tracking) < 0) return false;
        c.slots = slot.maximum + 1; c.current_slot = slot.value;
        c.x_min = x.minimum; c.x_max = x.maximum;
        c.y_min = y.minimum; c.y_max = y.maximum;
        c.tracking_max = tracking.maximum;
        c.tool_finger = bit(keys, BTN_TOOL_FINGER);
        return true;
    }
    bool send(uint32_t action, unsigned int point, int x, int y) {
        if (!session_ || getpid() != owner_) { errno = EPERM; return false; }
        fscan_touch_event event{};
        event.abi_version = FSCAN_TOUCH_ABI_VERSION; event.action = action;
        event.point = point; event.x = x; event.y = y; event.session = session_;
        return call(PRCTL_TOUCH_EVENT, &event) == 0;
    }
public:
    c_touch() = default;
    c_touch(const c_touch&) = delete;
    c_touch& operator=(const c_touch&) = delete;
    ~c_touch() { int saved = errno; stop(); errno = saved; }
    // width/height describe the current orientation; rotation follows Android
    // Surface.ROTATION_0/90/180/270. Pass an event path only for device selection.
    bool init(unsigned int width, unsigned int height, unsigned int rotation = 0,
              const char* device = nullptr) {
        if (session_) { errno = EALREADY; return false; }
        fscan_touch_config config{};
        config.abi_version = FSCAN_TOUCH_ABI_VERSION;
        config.width = width; config.height = height; config.rotation = rotation;
        if (device) {
            fd_ = open(device, O_RDONLY | O_CLOEXEC | O_NONBLOCK);
            if (fd_ >= 0 && !describe(fd_, config)) { close(fd_); fd_ = -1; errno = ENODEV; }
        } else {
            DIR* dir = opendir("/dev/input");
            if (!dir) return false;
            for (dirent* entry; (entry = readdir(dir));) {
                if (std::strncmp(entry->d_name, "event", 5)) continue;
                char path[300]; std::snprintf(path, sizeof(path), "/dev/input/%s", entry->d_name);
                int fd = open(path, O_RDONLY | O_CLOEXEC | O_NONBLOCK);
                if (fd < 0) continue;
                if (describe(fd, config)) { fd_ = fd; break; }
                close(fd);
            }
            closedir(dir);
            if (fd_ < 0) errno = ENODEV;
        }
        if (fd_ < 0) return false;
        config.fd = fd_;
        if (call(PRCTL_TOUCH_CONFIG, &config) != 0) {
            int saved = errno; close(fd_); fd_ = -1; errno = saved; return false;
        }
        session_ = config.session; owner_ = getpid();
        // A sequence handshake closes the ioctl-vs-event race. Never enable on
        // a stale snapshot, or while a real finger's starting ID is unknown.
        for (unsigned int attempt = 0; attempt < 16; ++attempt) {
            fscan_touch_status status{};
            if (!get_status(status)) break;
            int32_t slots[FSCAN_TOUCH_MAX_SLOTS + 1] = {ABS_MT_TRACKING_ID};
            input_absinfo current{};
            if (ioctl(fd_, EVIOCGMTSLOTS((config.slots + 1) * sizeof(int32_t)), slots) < 0 ||
                ioctl(fd_, EVIOCGABS(ABS_MT_SLOT), &current) < 0) break;
            bool down = false;
            for (unsigned int i = 0; i < config.slots; ++i) down |= slots[i + 1] >= 0;
            if (down) { errno = EBUSY; break; }
            config.stage = FSCAN_TOUCH_ARM; config.sequence = status.sequence;
            config.current_slot = current.value;
            if (call(PRCTL_TOUCH_CONFIG, &config) == 0) return true;
            if (errno != EAGAIN) break;
        }
        int saved = errno; stop(); errno = saved; return false;
    }
    bool down(unsigned int point, int x, int y) { return send(FSCAN_TOUCH_DOWN, point, x, y); }
    bool move(unsigned int point, int x, int y) { return send(FSCAN_TOUCH_MOVE, point, x, y); }
    bool up(unsigned int point) { return send(FSCAN_TOUCH_UP, point, 0, 0); }
    bool stop() {
        bool ok = true;
        if (session_ && getpid() == owner_) {
            fscan_touch_event event{}; event.abi_version = FSCAN_TOUCH_ABI_VERSION;
            event.session = session_;
            ok = call(PRCTL_TOUCH_STOP, &event) == 0;
            if (!ok && errno != EPERM && errno != ENODEV && errno != EOPNOTSUPP) return false;
        }
        if (fd_ >= 0) close(fd_);
        fd_ = -1; session_ = 0; owner_ = 0;
        return ok;
    }
    static bool get_status(fscan_touch_status& out) { return call(PRCTL_TOUCH_GET, &out) == 0; }
    // Call once before KPM unload/update, after all application calls stop.
    // This permanently disables touch in this loaded instance; ordinary
    // gesture cleanup uses stop(), which permits init() again.
    static bool prepare_unload() { return call(PRCTL_TOUCH_SHUTDOWN, nullptr) == 0; }
};
static_assert(sizeof(fscan_touch_config) == 72 && sizeof(fscan_touch_event) == 32 &&
              sizeof(fscan_touch_status) == 48, "FastScan touch ABI");
#endif // C_DRIVER_H
