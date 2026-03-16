# CI-0123 Proyecto integrador de redes y sistemas operativos

## Sistema de archivos distribuido (pirofs® para aArt)

### Segunda Entrega

Para esta entrega realizamos:

1. Definición grupal preliminar del protocolo de interacción de servidores:
[Protocolo comunicación](Protocolo/Protocolo_Grupo03.pdf)

2. Diseño lógico en “Packet Tracer” para los conmutadores de interconexión en el laboratorio:
[PacketTracer](PacketTracer/ptGrp02Entrega2.pkt)

**Configuración:**
- I1_Tenedor Fa0 -> I1_SwitchL2 Fa0/1
- I1_Servidor Fa0 -> I1_SwitchL2 Fa0/2
- I2_Tenedor Fa0 -> I2_SwitchL2 Fa0/1
- I2_Servidor Fa0 -> I2_SwitchL2 Fa0/2
- I1_SwitchL2 Fa0/24 -> I_SwitchL3 Fa0/1
- I2_SwitchL2 Fa0/24 -> I_SwitchL3 Fa0/2

*I1_Tenedor*
- IP Address: 172.16.123.18
- Subnet Mask: 255.255.255.240
- Default Gateway: 172.16.123.17

*I1_Servidor*
- IP Address: 172.16.123.19
- Subnet Mask: 255.255.255.240
- Default Gateway: 172.16.123.17

*I2_Tenedor*
- IP Address: 172.16.123.34
- Subnet Mask: 255.255.255.240
- Default Gateway: 172.16.123.33

*I2_Servidor*
- IP Address: 172.16.123.35
- Subnet Mask: 255.255.255.240
- Default Gateway: 172.16.123.33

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

Abra otra terminal y diríjase a la carpeta Server y use el comando:
```
./Client.out
```

Siga las instrucciones del menu.
