#!/usr/bin/env python3
from pathlib import Path
import shutil
import sys


def replace_once(text, old, new, description):
    count = text.count(old)
    if count != 1:
        raise SystemExit(
            f"error: expected one {description} in Mesa log.c, found {count}"
        )
    return text.replace(old, new, 1)


def main():
    if len(sys.argv) != 2:
        raise SystemExit("usage: apply-android-logging.py path-to-mesa")

    root = Path(__file__).resolve().parents[1]
    mesa = Path(sys.argv[1])
    helper = root / "src/util/u_android_app_dir.h"
    helper_target = mesa / "src/util/u_android_app_dir.h"
    log_path = mesa / "src/util/log.c"

    if not helper.is_file() or not log_path.is_file():
        raise SystemExit("error: expected Mesa source files were not found")

    if helper.resolve() != helper_target.resolve():
        shutil.copyfile(helper, helper_target)
    text = log_path.read_text()
    if "static FILE *\nmesa_log_open_default_android_file(void)" in text:
        if '#include "util/u_android_app_dir.h"' not in text:
            raise SystemExit("error: Android logger is only partially applied")
        if "Mesa driver log file: %s" not in text:
            text = replace_once(
                text,
                "   setvbuf(fp, NULL, _IOLBF, 0);",
                '   __android_log_print(ANDROID_LOG_INFO, "MESA",\n'
                '                       "Mesa driver log file: %s", path);\n'
                "   setvbuf(fp, NULL, _IOLBF, 0);",
                "Android logger path message",
            )
            log_path.write_text(text)
        return

    text = replace_once(
        text,
        "#include <stdarg.h>",
        "#include <errno.h>\n#include <stdarg.h>",
        "stdarg include",
    )
    text = replace_once(
        text,
        "#include <string.h>",
        "#include <string.h>\n#include <time.h>",
        "string include",
    )
    text = replace_once(
        text,
        '#include "util/ralloc.h"',
        '#include "util/ralloc.h"\n#include "util/u_android_app_dir.h"',
        "ralloc include",
    )

    function = """#if DETECT_OS_ANDROID
static FILE *
mesa_log_open_default_android_file(void)
{
   char app[256], dir[1024], path[1536], timestamp[32];
   if (!u_android_app_package_name(app, sizeof(app))) {
      __android_log_print(ANDROID_LOG_WARN, "MESA",
                          "Cannot determine app name for driver log file");
      return NULL;
   }
   if (!u_android_app_log_dir(dir, sizeof(dir))) {
      __android_log_print(ANDROID_LOG_WARN, "MESA",
                          "Cannot create driver log directory: %s",
                          strerror(errno));
      return NULL;
   }

   time_t now = time(NULL);
   struct tm local_time;
   if (!localtime_r(&now, &local_time) ||
       !strftime(timestamp, sizeof(timestamp), "%Y%m%d_%H%M%S",
                 &local_time)) {
      __android_log_print(ANDROID_LOG_WARN, "MESA",
                          "Cannot create timestamp for driver log file");
      return NULL;
   }

   int n = snprintf(path, sizeof(path), "%s/mesa_log_%s_%s.txt", dir, app,
                    timestamp);
   if (n < 0 || (size_t)n >= sizeof(path)) {
      __android_log_print(ANDROID_LOG_WARN, "MESA",
                          "Driver log file path is too long");
      return NULL;
   }

   FILE *fp = fopen(path, "a");
   if (!fp) {
      __android_log_print(ANDROID_LOG_WARN, "MESA",
                          "Cannot open driver log file %s: %s", path,
                          strerror(errno));
      return NULL;
   }

   __android_log_print(ANDROID_LOG_INFO, "MESA",
                       "Mesa driver log file: %s", path);
   setvbuf(fp, NULL, _IOLBF, 0);
   fprintf(fp, "# Mesa driver log for %s, started %s\\n", app, timestamp);
   return fp;
}
#endif

"""
    marker = "static void\nmesa_log_init_once(void)\n"
    text = replace_once(text, marker, function + marker, "logger initialization")

    marker = "      if (fp) {\n         mesa_log_file = fp;\n"
    android_default = """#if DETECT_OS_ANDROID
      if (!fp && !os_get_option("MESA_LOG_FILE_AUTO") &&
          !os_get_option("MESA_LOG_FILE") && !os_get_option("MESA_LOG"))
         fp = mesa_log_open_default_android_file();
#endif

"""
    text = replace_once(text, marker, android_default + marker, "file sink")
    log_path.write_text(text)


if __name__ == "__main__":
    main()
