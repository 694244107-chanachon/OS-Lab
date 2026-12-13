#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <ctype.h>
#include <pwd.h>
#include <sys/types.h>

/* ตรวจว่าเป็นตัวเลขทั้งหมดหรือไม่ (ใช้กรองโฟลเดอร์ PID) */
int is_number(const char *s) {
    if (*s == '\0') return 0;
    for (; *s; s++) {
        if (!isdigit((unsigned char)*s)) return 0;
    }
    return 1;
}

/* พิมพ์ข้อความให้กว้าง maxw ถ้ายาวเกินให้ตัดแล้วใส่ ... */
void print_cut(const char *s, int maxw) {
    int len = strlen(s);
    if (len <= maxw) {
        printf("%-*s", maxw, s);
    } else {
        printf("%.*s...", maxw - 3, s);
    }
}

int main(void) {
    DIR *proc = opendir("/proc");
    if (proc == NULL) {
        perror("opendir /proc");
        return 1;
    }

    printf("Process Status Table (from /proc)\n\n");
    printf("%-7s %-7s %-5s %-12s %-7s %-10s %-10s %-24s %s\n",
           "PID", "PPID", "STATE", "USER", "THR", "VSZ(KB)", "RSS(KB)", "NAME", "COMMAND");
    printf("%-7s %-7s %-5s %-12s %-7s %-10s %-10s %-24s %s\n",
           "-------", "-------", "-----", "------------", "-------",
           "----------", "----------", "------------------------",
           "----------------------------------------");

    struct dirent *entry;
    int count = 0;

    while ((entry = readdir(proc)) != NULL) {
        if (!is_number(entry->d_name)) continue;

        /* ---------- อ่านไฟล์ status ---------- */
        char path[64];
        snprintf(path, sizeof(path), "/proc/%s/status", entry->d_name);
        FILE *fp = fopen(path, "r");
        if (fp == NULL) continue;   /* process อาจจบไปแล้ว */

        char name[64] = "(unknown)";
        char state = '?';
        long ppid = 0, threads = 0;
        unsigned long uid = 0, vsz = 0, rss = 0;

        char line[512];
        while (fgets(line, sizeof(line), fp)) {
            if (strncmp(line, "Name:", 5) == 0) {
                sscanf(line + 5, "%63s", name);
            } else if (strncmp(line, "State:", 6) == 0) {
                sscanf(line + 6, " %c", &state);
            } else if (strncmp(line, "PPid:", 5) == 0) {
                sscanf(line + 5, "%ld", &ppid);
            } else if (strncmp(line, "Uid:", 4) == 0) {
                sscanf(line + 4, "%lu", &uid);
            } else if (strncmp(line, "Threads:", 8) == 0) {
                sscanf(line + 8, "%ld", &threads);
            } else if (strncmp(line, "VmSize:", 7) == 0) {
                sscanf(line + 7, "%lu", &vsz);
            } else if (strncmp(line, "VmRSS:", 6) == 0) {
                sscanf(line + 6, "%lu", &rss);
            }
        }
        fclose(fp);

        /* ---------- แปลง UID เป็นชื่อผู้ใช้ ---------- */
        char user[32];
        struct passwd *pw = getpwuid((uid_t)uid);
        if (pw != NULL) {
            snprintf(user, sizeof(user), "%s", pw->pw_name);
        } else {
            snprintf(user, sizeof(user), "%lu", uid);
        }

        /* ---------- อ่านคำสั่งเต็มจาก cmdline ---------- */
        char cmd[256] = "";
        snprintf(path, sizeof(path), "/proc/%s/cmdline", entry->d_name);
        fp = fopen(path, "r");
        if (fp != NULL) {
            size_t n = fread(cmd, 1, sizeof(cmd) - 1, fp);
            fclose(fp);
            cmd[n] = '\0';
            /* อาร์กิวเมนต์คั่นด้วย '\0' ให้เปลี่ยนเป็นช่องว่าง */
            for (size_t i = 0; i + 1 < n; i++) {
                if (cmd[i] == '\0') cmd[i] = ' ';
            }
        }
        /* kernel thread ไม่มี cmdline ให้แสดงเป็น [ชื่อ] */
        if (cmd[0] == '\0') {
            snprintf(cmd, sizeof(cmd), "[%s]", name);
        }

        /* ---------- พิมพ์ 1 แถว ---------- */
        printf("%-7s %-7ld %-5c %-12s %-7ld %-10lu %-10lu ",
               entry->d_name, ppid, state, user, threads, vsz, rss);
        print_cut(name, 24);
        printf(" ");
        print_cut(cmd, 60);
        printf("\n");

        count++;
    }
    closedir(proc);

    printf("\nTotal processes: %d\n", count);
    printf("State legend: R=Running, S=Sleeping, D=Disk sleep, Z=Zombie, "
           "T=Stopped, t=Tracing stop, I=Idle, X=Dead\n");
    return 0;
}
