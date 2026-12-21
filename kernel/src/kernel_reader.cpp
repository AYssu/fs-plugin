#include "../../include/memory_reader.h"
#include "../vendor/c_driver.h"
#ifndef SGG_KERNEL_VARIANT
#define SGG_KERNEL_VARIANT 0
#endif
// Only this adapter knows the kernel transport. No fallback to /proc or syscall readers.
class KernelReader final : public memtool::MemoryReader {
    c_driver driver;
public:
    bool init(pid_t pid) override { return driver.check_available() && driver.init_pid(pid); }
    pid_t pid() const override { return driver.get_pid(); }
    bool read(uintptr_t address, void* output, size_t length) override {
        if (SGG_KERNEL_VARIANT == 1) return driver.read_safe(address, output, length);
        if (SGG_KERNEL_VARIANT == 2) return driver.read_fast(address, output, length);
        return driver.read(address, output, length);
    }
    bool write(uintptr_t address, const void* input, size_t length) override { return driver.write(address, input, length); }
    bool is_page_resident(uintptr_t) override { errno = ENOTSUP; return false; }
    size_t* check_pages(uintptr_t, size_t) override { errno = ENOTSUP; return nullptr; }
    void close() override { driver.init_pid(-1); }
    const char* name() const override {
        return SGG_KERNEL_VARIANT == 1 ? "FastScan kernel safe" : SGG_KERNEL_VARIANT == 2 ? "FastScan kernel fast" : "FastScan kernel standard";
    }
};
extern "C" __attribute__((visibility("default"))) memtool::MemoryReader* create_memory_reader() {
    static KernelReader instance;
    return &instance;
}
