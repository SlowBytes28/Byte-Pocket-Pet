# Compilación y fuentes
Código del juego GPL-2.0-or-later. Se compiló contra Rockbox oficial v4.0-final para iPod Mini 2G, target 21, API de plugins 273. No es un firmware.
Fuente de Rockbox: https://github.com/Rockbox/rockbox/tree/v4.0-final
Para reconstruir el plugin, extrae el código de Rockbox v4.0-final, prepara su toolchain ARM con las instrucciones de Rockbox y copia byte_pet.c, byte_engine.h y byte_sprites.h de Source/ a apps/plugins/. Agrega byte_pet.c al listado de fuentes apps/plugins/SOURCES (en el bloque de plugins de juegos para LCD bitmap), configura el target iPod Mini 2G con tools/configure, construye plugins y toma byte_pet.rock. El script sprites.py genera el header de sprites con Python y Pillow.
Para comprobar el motor sin compilar el firmware: cc -std=c99 -O2 -o test_engine Tests/test_engine.c && ./test_engine
