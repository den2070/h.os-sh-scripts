SH Launcher для cubegm — запуск .sh через /bin/sh прямо из меню

1) Сборка (на ПК с Linux):
     sudo apt install gcc-mipsel-linux-gnu
     make
     make check      # должно быть: ELF 32-bit LSB shared object, MIPS, MIPS32
   Если у тебя Codescape/Buildroot:  make CROSS=mipsel-buildroot-linux-gnu-

2) Установка:
   - libemu_sh.so  -> cubegm/cores/
   - содержимое config_snippet.xml вставь в cubegm/cores/config.xml
     (перед закрывающим концом файла, рядом с другими блоков <core>)
   - положи любой .sh в папку с играми и обнови список (allfiles.lst пересоздаётся меню)

3) Как работает:
   меню -> выбираешь .sh -> rkgame грузит ядро -> ядро делает fork + execl("/bin/sh", "sh", файл)
   -> ждёт завершения -> возвращает "игра не загружена" -> меню продолжает работать.
   Рабочая папка скрипта = папка, где он лежит. Вывод (stdout/stderr) пишется в /tmp/sh_launcher.log.

Не проверялось на устройстве. Возможные грабли:
 - rkgame может показать ошибку загрузки после скрипта — это нормально для этого трюка.
 - скрипты, которым нужен экран/звук/кнопки, конфликтуют с rkgame (он держит framebuffer и SDL).
   Для них лучше в начале скрипта делать: killall rkgame; ...; /mnt/sdcard/cubegm/icube &
 - если в твоём libc нет /bin/sh — замени путь в sh_launcher.c на /bin/busybox sh.
