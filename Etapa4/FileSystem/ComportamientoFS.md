# Funcionamiento del File System

El file system del proyecto crea un archivo binario personalizado que permite almacenar, recuperar y eliminar dibujos en formato ASCII. Utiliza una estructura inspirada en sistemas reales: entradas, inodos, bloques de datos y un mapa de bits.

El archivo de almacenamiento se llama `drawings.img`, y toda la información del sistema acá.

## Estructura del archivo

El archivo binario se divide en bloques fijos de 256 bytes. Hay un total de 1024 bloques disponibles. La distribución lógica es la siguiente:

- Bloque 0: Header del sistema (información general y mapa de bits)
- Bloques 1 al 10: Espacio reservado para la tabla de entradas
- Bloques 11 al 21: Espacio reservado para la tabla de inodos
- Bloques 22 en adelante: Datos de los dibujos (texto ASCII)

## Componentes internos

1. StorageHeader (bloque 0):
   - magic[8]: cadena de identificación del sistema ("Storage")
   - totalBlocks: número total de bloques
   - nextFreeBlock: siguiente bloque libre para escritura
   - bitmap[128]: mapa de bits para marcar bloques usados/libres (1 bit por bloque)

2. StorageEntry / Tabla de entradas:
   - name[32]: nombre del dibujo
   - inodeNumber: índice del inodo asociado
   - used: bandera que indica si la entrada está activa
   - padding[3]: espacio para alinear la estructura a 40 bytes

3. StorageInode / Tabla de Inodos:
   - size: tamaño del dibujo en bytes
   - numBlocks: cantidad de bloques usados
   - blockPointersStart: índice donde comienzan los punteros a los bloques de datos (en un vector global)

4. StorageBlock (bloques 22 en adelante):
   - content[256]: contenido del dibujo en formato ASCII

## Funciones principales

- storeDrawing(nombre, datos): guarda un nuevo dibujo en el sistema. Asigna un inodo, bloques de datos y una entrada.
- retrieveDrawing(nombre): recupera el dibujo completo desde sus bloques asignados.
- deleteDrawing(nombre): elimina un dibujo y libera los bloques asociados.
- drawingExists(nombre): verifica si un dibujo ya está almacenado.
- listDrawings(): devuelve una lista con los nombres de todos los dibujos almacenados.
- showStoredDrawings(): imprime en consola los nombres y tamaños de todos los dibujos.

## Gestión de bloques

- Se usa un mapa de bits (bitmap) de 128 bytes para marcar cuáles bloques están ocupados.
- La función allocateBlocks busca el siguiente bloque libre usando el campo nextFreeBlock del header.
- Cuando un dibujo se elimina, los bloques se liberan marcándolos como libres en el bitmap.

## Guardado en archivo

Toda la información del sistema de archivos está en memoria mientras se ejecuta el programa. Al finalizar (o al llamar a createStorage), los datos se escriben en `drawings.img`.

Si el archivo `drawings.img` no existe, el sistema crea uno nuevo con dibujos por defecto como: cat, owl, bat, elephant, cow, dolphin, etc.

Esto permite probar inmediatamente las funciones de carga y recuperación de dibujos.

## Integración con el servidor de dibujos

El file system se utiliza directamente por el servidor para consultar los dibujos disponibles y responder solicitudes de clientes

### Funcionamiento general

1. Al iniciar, el servidor carga el archivo `drawings.img` desde disco usando `fs->loadStorage()`.

2. Luego, crea una cadena de información que contiene:
   - El nombre del servidor
   - Su dirección IP
   - La lista de dibujos almacenados utilizando el método del File System listDrawings.

   Esta información se envía mediante broadcast para que los clientes puedan descubrir el servidor.

4. Cuando recibe una solicitud como `GET /figure/cat`, el servidor:
   - Extrae el nombre del dibujo solicitado
   - Verifica si el dibujo existe en el sistema de archivos usando `fs->drawingExists(nombre)`
   - Si existe, lo recupera con `fs->retrieveDrawing(nombre)`
   - Envía el contenido de vuelta al cliente
   - Si no existe, responde con `"404 Not Found"`