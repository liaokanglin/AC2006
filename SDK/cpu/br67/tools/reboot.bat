cd /d %~dp0

if not %KEY_FILE_PATH%A==A set KEY_FILE=-key %KEY_FILE_PATH%

isd_download.exe -tonorflash -dev br67 -reboot-only 1000 %KEY_FILE%

