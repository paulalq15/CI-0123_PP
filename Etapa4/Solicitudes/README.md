# CI-0123 Proyecto integrador de redes y sistemas operativos

# Sistema de archivos distribuido (pirofs® para aArt)

## Cuarta Entrega

## Implementación de Cliente, Tenedor y Servidor de Figuras

### Cliente

El cliente es el solicitante de figuras ASCII. Se comunica exclusivamente con el servidor Tenedor a través de TCP, usando el protocolo HTTP. Si el Tenedor no está disponible, el cliente reporta un error y termina la ejecución de manera controlada.

**Flujo de ejecución**

- Solicita al usuario el nombre de una figura, puede pedir el listado de los dibujos con list

- Construye una solicitud HTTP GET /figura HTTP/1.1. Por ejemplo: GET /list HTTP/1.1 o GET /cat HTTP/1.1

- Establece conexión TCP con el Tenedor en el puerto 8080 en la red pública.

- Si no hay conexión, informa al usuario y termina.

- Recibe respuesta HTTP, separa encabezado y cuerpo.

- Imprime la lista de figuras, el contenido ASCII o mensaje de error.

**Tecnologías utilizadas**

- TCP (stream socket)

- HTTP (formato de peticiones y respuestas)


### Servidor Tenedor (BookKeeper)

El Tenedor es el intermediario entre el cliente y los servidores de figuras. No almacena figuras directamente, sino que mantiene un mapa actualizado de qué servidor tiene cada dibujo. Escucha mensajes broadcast UDP de los servidores y maneja peticiones de clientes en paralelo mediante hilos.

**Descubrimiento y actualización**

- Envía GET /servers por UDP broadcast al iniciar y cada 120 segundos para actualizar la información.

- Escucha respuestas UDP de los servidores de figuras, que reportan su IP y lista de dibujos.

- Registra cada figura en un mapa (std::map) que asocia el nombre del dibujo con su estructura correspondiente, facilitando su búsqueda. La estructura de la figura almacena su nombre, el servidor y su IP.

- Se conecta con el servidor usando TCP una vez que tiene su nombre y su IP.

- Si un servidor envía SHUTDOWN <name>, elimina sus dibujos del mapa.

**Manejo de solicitudes HTTP**

- Escucha peticiones TCP de clientes en el puerto 8080 en la red pública.

- Extrae el nombre de la figura solicitada.

- Si el Client solicita la lista usando GET /list, envía el nombre de todas sus figuras conocidas.

- Si solicita una figura, consulta su mapa de dibujos.

    - Si la figura existe:

        - Solicita la figura usando GET /figure/<name> al servidor de figuras correspondiente.

        - Recibe la figura ASCII y la envía como respuesta HTTP al cliente.

        - Si el servidor no responde o ya no existe, utiliza un time out de 5 segundos y responde al cliente Drawing not found o Error communicating with server.

    - Si no existe, devuelve Drawing not found.

**Tecnologías utilizadas**

- TCP para clientes y servidores de figuras

- UDP broadcast

- HTTP para enviar respuesta a los clientes

- Hilos para atender varios clientes, 5 hilos para conectarse a los servers y 1 hilo para estar escuchando en el puerto broadcast

### Servidor de Figuras

Cada servidor de figuras mantiene figuras ASCII almacenadas en un sistema de archivos simulado (drawings.img). Al iniciar, anuncia sus figuras por broadcast y responde solicitudes de figuras de los Tenedores.

**Descubrimiento**

- Al iniciar, transmite por UDP broadcast un mensaje con su informacion como: Server | IP | cat, moose

- Escucha peticiones UDP GET /servers y responde con su información.

**Manejo de solicitudes**

- Escucha conexiones TCP en el puerto 8081.

- Cada conexión se maneja en un hilo separado.

- Si la solicitud es GET /figure/<name>, busca en su almacenamiento

- Si existe, responde con el contenido ASCII.

- Si no existe, responde con 404 Not Found.

**Apagado controlado**

- Si recibe la señal SIGINT (Ctrl+C), envía SHUTDOWN <serverName> por UDP broadcast.

**Tecnologías utilizadas**

- TCP para tenedores

- UDP broadcast

- Manejo de archivos binarios

- Hilos para atender varios tenedores y 1 hilo para estar escuchando en el puerto broadcast

- Manejo de señales para apagado

### Consideraciones adicionales

- Se permite levantar servidores y tenedores en cualquier orden.

- Si un servidor cae, el Tenedor limpia su mapa.

- Los clientes nunca se conectan directamente a los servidores de figuras.

- Cada componente puede operar en paralelo mediante hilos.

### Forma de Uso

Primero debe compilar el programa. Abra una terminal y diríjase a la carpeta de Solicitudes dentro del directorio del proyecto, y use el comando:
```
make
```

Los ejecutables se guardan en el folder bin, para ejecutarlos use los siguientes comandos:

**Server**
```
./bin/Server.out
```

**Tenedor**
Abra otra terminal en el mismo directorio y use el comando:
```
./bin/Tenedor.out
```

**Cliente**
Abra otra terminal en el mismo directorio y use el comando:
```
./bin/Client.out
```

1. Para correr el programa, desde el cliente puede usar el comando list  para obtener la lista de figuras:
```
list
```

2. Ingrese el nombre de la figura que quiere ver desplegada:
```
cat
```

3. Adicionalmente, puede hacer una conexion desde la terminal usando curl, wget o un navegador.


