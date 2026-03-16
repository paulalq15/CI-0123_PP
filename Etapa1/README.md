# CI-0123 Proyecto integrador de redes y sistemas operativos

## Sistema de archivos distribuido (pirofs® para aArt)

### Primera Entrega

Para esta entrega realizamos:

1. Diseño de un protocolo de comunicación:
[Protocolo comunicación](doc/Protocolo_Comunicacion.pdf)

2. Diseño del modelo de almacenamiento:
[File System](doc/File_system.pdf)

3. Diseño lógico en “Packet Tracer” para el switch de interconexión de servidores en la red privada
[PacketTracer](PacketTracerG2.pkt)

4. Simulación del protocolo de comunicación:

Primero debe compilar el programa. Abra una terminal y diríjase a la carpeta donde está el proyecto, y use el comando:
```
make
```

Para correr el programa, use este comando:
```
./bin/Simulator
```

5. Programa Cliente que se conecta a un servidor de dibujos y arma el dibujo solicitado, usando HTTP:

Si, ya compilo el programa en el punto 4, entonces solo debe correr el cliente con el siguiente comando y el nombre del dibujo como argumento:
```
./bin/Client <nombre_dibujo.txt>
```

