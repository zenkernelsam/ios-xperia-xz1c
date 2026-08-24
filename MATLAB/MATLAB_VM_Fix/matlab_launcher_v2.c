#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <libgen.h>

// MATLAB launcher wrapper
// v2 (2026-08-14): USE_SWIFTSHADER 注入改为可配置
//   - 默认（无标记文件）：注入 USE_SWIFTSHADER=1
//   - 若存在 ~/Desktop/Patch/MATLAB/MATLAB_VM_Fix/NO_SWIFTSHADER
//     则不注入，让 CEF 走原生路径（VM 1.2 试验）
int main(int argc, char **argv) {
    char marker[4096];
    const char *home = getenv("HOME");
    snprintf(marker, sizeof(marker), "%s/Desktop/Patch/MATLAB/MATLAB_VM_Fix/NO_SWIFTSHADER", home ? home : "");

    FILE *fp = fopen(marker, "r");
    if (!fp) {
        // 无标记文件 → 注入（原行为）
        setenv("USE_SWIFTSHADER", "1", 1);
    }
    // 有标记文件 → 不注入，走 CEF 原生路径

    char dir[4096];
    strncpy(dir, argv[0], sizeof(dir) - 1);
    dir[sizeof(dir) - 1] = '\0';
    char *d = dirname(dir);
    char real[4096];
    snprintf(real, sizeof(real), "%s/MATLAB_real", d);

    execv(real, argv);
    perror("execv MATLAB_real");
    return 127;
}
