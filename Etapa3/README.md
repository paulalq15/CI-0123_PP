# CI-0123 Proyecto integrador de redes y sistemas operativos

## Sistema de archivos distribuido (pirofs® para aArt)

### Tercera Entrega

Para esta entrega realizamos:

1. Definición grupal preliminar del protocolo de interacción de servidores:
[Protocolo comunicación](Protocolo/Protocolo_Grupo03.pdf)

2. Configuración de los equipos físicos L2/L3 en el laboratorio:
[Documento de Configuracion L2/L3](Configuracion_L2L3/L2L3_Config.pdf)
[Packet tracer](Configuracion_L2L3/ptGrp02Entrega3.pkt)

3. Programa de Simulación del protocolo de comunicación:

Primero debe compilar el programa. Abra una terminal y diríjase a la carpeta Simulation dentro del directorio del proyecto, y use el comando:
```
make
```

Para correr el programa, use este comando:
```
./Simulation.out
```

4. Programa “Servidores de dibujos” con su propio contenedor funcional:

Primero debe compilar el programa. Abra una terminal y diríjase a la carpeta Server dentro del directorio del proyecto, y use el comando:
```
make
```

En esta misma terminal puede ejecutar el Server:
```
./Server.out
```

5. Programa Cliente en NachOS

Abra otra terminal y diríjase a la carpeta NachOSx64/code/userprog y use el comando:
```
./nachos -x ../test/client
```

Indique el nombre de la figura o escriba list para pedir la lista de las figuras disponibles

### Se puede probar el curl con estos comandos en la terminal:

curl -k http://localhost:8080/list

curl -k http://localhost:8080/cat

curl -k http://localhost:8080/moose


### Se puede probar el wget con estos comandos en la terminal:

wget -qO - http://localhost:8080/list

wget -qO - http://localhost:8080/cat


### Se puede probar en el navegador escribiendo estos urls:

http://localhost:8080/list

http://localhost:8080/moose

http://localhost:8080/elephant