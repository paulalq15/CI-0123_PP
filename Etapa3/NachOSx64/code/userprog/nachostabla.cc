#include "nachostabla.h"
#include "system.h"

// Constructor de la tabla de archivos abiertos de NachOS.
// Reservar estructura y protegerla con un lock.
NachosOpenFilesTable::NachosOpenFilesTable() {
    DEBUG('f', "Inicializando NachosOpenFilesTable...\n");

    openFiles = new int[MAX_OPEN_FILES];          // Reservar arreglo de descriptores UNIX
    openFilesMap = new BitMap(MAX_OPEN_FILES);    // Crear bitmap para controlar cuáles están ocupados
    filesLock = new Lock("OpenFilesTableLock");   // Crear lock para evitar condiciones de carrera
    usage = 1;                                     // Al menos un hilo está usando la tabla

    // Inicializar todos los descriptores como vacíos (-1)
    for (int i = 0; i < MAX_OPEN_FILES; i++) {
        openFiles[i] = -1;
    }

    // Reservar posiciones para stdin (0), stdout (1) y stderr (2)
    openFilesMap->Mark(0);
    openFilesMap->Mark(1);
    openFilesMap->Mark(2);

    openFiles[0] = 0; // stdin
    openFiles[1] = 1; // stdout
    openFiles[2] = 2; // stderr

    DEBUG('f', "Tabla de archivos creada correctamente con %d espacios\n", MAX_OPEN_FILES);
}

// Destructor: cerrar todos los archivos abiertos y liberar memoria
NachosOpenFilesTable::~NachosOpenFilesTable() {
    DEBUG('f', "Destruyendo NachosOpenFilesTable...\n");

    filesLock->Acquire();

    for (int i = 0; i < MAX_OPEN_FILES; i++) {
        if (openFilesMap->Test(i)) {
            DEBUG('f', "Cerrando NachOS FD %d (UNIX FD %d) desde destructor\n", i, openFiles[i]);
            Close(i);
        }
    }

    delete openFilesMap;
    delete[] openFiles;
    filesLock->Release();
    delete filesLock;

    DEBUG('f', "NachosOpenFilesTable destruida con éxito.\n");
}

// Abrir un archivo: registrar el descriptor UNIX y devolver un descriptor NachOS
int NachosOpenFilesTable::Open(int unixHandle) {
    filesLock->Acquire();

    int index = openFilesMap->Find(); // Buscar primer espacio libre en el bitmap

    if (index == -1) {
        DEBUG('f', "Open: No hay espacio disponible en la tabla.\n");
        filesLock->Release();
        return -1;
    }

    openFilesMap->Mark(index);         // Marcar el espacio como ocupado
    openFiles[index] = unixHandle;     // Guardar el descriptor UNIX

    DEBUG('f', "Open: Archivo UNIX FD %d asignado a NachOS FD %d\n", unixHandle, index);

    filesLock->Release();
    return index;
}

int NachosOpenFilesTable::Close(int nachosHandle) {
    filesLock->Acquire();

    if (nachosHandle < 0 || nachosHandle >= MAX_OPEN_FILES) {
        DEBUG('f', "Close: Descriptor fuera de rango: %d\n", nachosHandle);
        filesLock->Release();
        return -1;
    }

    if (!openFilesMap->Test(nachosHandle)) {
        DEBUG('f', "Close: El descriptor NachOS FD %d no está abierto.\n", nachosHandle);
        filesLock->Release();
        return -1;
    }

    DEBUG('f', "Close: Cerrando NachOS FD %d (UNIX FD %d)\n", nachosHandle, openFiles[nachosHandle]);

    openFiles[nachosHandle] = -1;        // Marcar como disponible
    openFilesMap->Clear(nachosHandle);   // Limpiar bit en el bitmap

    filesLock->Release();
    return 0;
}


// Verificar si un archivo está abierto según la tabla
bool NachosOpenFilesTable::isOpened(int nachosHandle) {
    filesLock->Acquire();
    bool resultado = openFilesMap->Test(nachosHandle);
    filesLock->Release();
    return resultado;
}

// Obtener el descriptor UNIX dado un FD de NachOS
int NachosOpenFilesTable::getUnixHandle(int nachosHandle) {
    filesLock->Acquire();

    if (!openFilesMap->Test(nachosHandle)) {
        DEBUG('f', "getUnixHandle: El FD NachOS %d no está abierto.\n", nachosHandle);
        filesLock->Release();
        return -1;
    }

    int unixFD = openFiles[nachosHandle];
    DEBUG('f', "getUnixHandle: NachOS FD %d → UNIX FD %d\n", nachosHandle, unixFD);

    filesLock->Release();
    return unixFD;
}

// Registrar que un nuevo hilo está usando la tabla
void NachosOpenFilesTable::addThread() {
    filesLock->Acquire();
    usage++;
    DEBUG('f', "addThread: Ahora %d hilo(s) usan esta tabla.\n", usage);
    filesLock->Release();
}

// Indicar que un hilo dejó de usar la tabla; si ya nadie la usa, eliminarla
void NachosOpenFilesTable::delThread() {
    filesLock->Acquire();
    usage--;
    DEBUG('f', "delThread: Quedan %d hilo(s) usando la tabla.\n", usage);
    bool borrar = (usage == 0);
    filesLock->Release();

    if (borrar) {
        DEBUG('f', "delThread: Ningún hilo más usa la tabla. Eliminando...\n");
        delete this;
    }
}

// Imprimir todos los archivos abiertos actuales
void NachosOpenFilesTable::Print() {
    filesLock->Acquire();

    printf("Tabla de archivos abiertos (NachOS FD → UNIX FD):\n");
    for (int i = 0; i < MAX_OPEN_FILES; i++) {
        if (openFilesMap->Test(i)) {
            printf("  [%d] → %d\n", i, openFiles[i]);
        }
    }

    filesLock->Release();
}