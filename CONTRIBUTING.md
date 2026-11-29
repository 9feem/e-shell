# Contributing to E-Shell

Contributions to **E-Shell** are welcome, including bug fixes, hardware drivers, memory optimizations, and documentation improvements.

---

## 1. Development Setup

1. Fork and clone the repository:
   ```bash
   git clone https://github.com/<your-username>/e-shell.git
   cd e-shell
   ```

2. Open the project in VS Code with the PlatformIO extension installed.

3. Compile the firmware:
   ```bash
   pio run
   ```

---

## 2. Adding a Custom Command

To add a new command, register it with the `CommandRegistry`:

```cpp
#include "core/registry.hpp"
#include "core/output.hpp"

static int cmd_myfeature(int argc, char** argv) {
    eshell::print("My feature executed.\r\n");
    return 0;
}

void register_my_command() {
    eshell::CommandRegistry::instance().register_command("myfeature", "Help description", cmd_myfeature);
}
```

### Engineering Rules:
- **Zero Memory Leaks:** Ensure all allocated memory is properly freed.
- **Safety Lock Integration:** If modifying persistent NVS or SPIFFS, verify `ConfigManager::is_locked()`.
- **Non-blocking Execution:** Do not block the primary shell loop indefinitely.

---

## 3. Testing & Verification

Before submitting a Pull Request:
1. Verify compilation: `pio run` (must pass with 0 errors).
2. Execute automated hardware stress and chaos tests:
   ```powershell
   powershell -ExecutionPolicy Bypass -File test_chaos_brutal.ps1
   powershell -ExecutionPolicy Bypass -File verify_full_system.ps1
   ```

---

## 4. Pull Request Process

1. Create a branch: `git checkout -b feature/new-driver`
2. Commit changes: `git commit -m "feat(driver): add support for sensor"`
3. Push to your fork and submit a Pull Request to `main`.
