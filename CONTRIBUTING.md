# Contributing to E-Shell

Thank you for your interest in contributing to **E-Shell**! 

Whether you are fixing bugs, adding new peripheral commands, optimizing memory, or improving documentation, all contributions are warmly welcomed.

---

## 🛠️ Development Setup

1. Fork and clone the repository:
   ```bash
   git clone https://github.com/<your-username>/e-shell.git
   cd e-shell
   ```

2. Open the project in VS Code with the [PlatformIO](https://platformio.org/) extension installed.

3. Compile the firmware:
   ```bash
   pio run
   ```

---

## 💡 Adding a Custom Command

To add a new command, register it with the `CommandRegistry` in `main/commands/`:

```cpp
#include "core/registry.hpp"
#include "core/output.hpp"

static int cmd_myfeature(int argc, char** argv) {
    eshell::print("My feature executed!\r\n");
    return 0;
}

void register_my_command() {
    eshell::CommandRegistry::instance().register_command("myfeature", "Help description", cmd_myfeature);
}
```

### Key Engineering Rules:
- **Zero Memory Leaks:** Ensure any dynamic allocation is freed before exiting command handler.
- **Safety Lock Aware:** If your command writes to NVS or SPIFFS, check `ConfigManager::is_locked()` and reject modification if locked.
- **Non-blocking:** For long-running operations, avoid blocking the main shell task or use FreeRTOS queues.

---

## 🧪 Testing

Before submitting a Pull Request:
1. Verify clean compilation: `pio run` (must compile with 0 errors).
2. Run automated stress and chaos tests on physical hardware:
   ```powershell
   powershell -ExecutionPolicy Bypass -File test_chaos_brutal.ps1
   powershell -ExecutionPolicy Bypass -File verify_full_system.ps1
   ```

---

## 📜 Pull Request Process

1. Create a feature branch: `git checkout -b feature/my-cool-command`
2. Commit changes with clear commit messages: `git commit -m "feat(cmd): add my-cool-command"`
3. Push to your branch and open a Pull Request against `main`.
