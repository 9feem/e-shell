#pragma once

// Centralized System Configuration & Default Fallbacks
#define ESH_VERSION_STRING     "1.0.1"
#define ESH_SYSTEM_NAME        "E-Shell"
#define ESH_AUTHOR             "LUFFI.H"
#define ESH_DEFAULT_BAUD       115200

#define ESH_DEFAULT_PROMPT     "esh:/$ "
#define ESH_DEFAULT_TZ         "ICT-7"
#define ESH_DEFAULT_NTP_SERVER "pool.ntp.org"
#define ESH_DEFAULT_NTP_BACKUP "time.google.com"

#define ESH_DEFAULT_WEB_PORT   80
#define ESH_DEFAULT_WEB_PASS   "admin"

#define ESH_DEFAULT_I2C_SDA    21
#define ESH_DEFAULT_I2C_SCL    22

#define ESH_FS_MOUNT_POINT     "/fs"
#define ESH_FS_PARTITION       "storage"
#define ESH_BOOT_SCRIPT        "/fs/init.esh"
