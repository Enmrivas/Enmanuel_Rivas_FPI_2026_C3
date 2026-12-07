# Design

## Context

`Tarea_8` es un proyecto nuevo dentro del repositorio de Fundamentos de Programación. No hay código previo que integrar. El entorno principal es Windows con MinGW/GCC (instalado con Code::Blocks), y el programa también debe poder compilarse en POSIX. La aplicación es monousuario, local y sin dependencias externas: toda la interfaz, el almacenamiento JSON y las estructuras dinámicas se implementan con la biblioteca estándar de C y las APIs de consola del sistema.

El cambio debe demostrar de forma verificable los temas del curso: memoria dinámica, archivos de texto, estructuras, modularidad y una interfaz TUI. Por eso la lógica de negocio se separa de la interfaz y se cubre con pruebas automatizadas.

## Goals / Non-Goals

**Goals:**

- Un único ejecutable `biblioteca` con TUI completa y navegación por teclado.
- Colecciones de libros, estudiantes, empleados y préstamos sin límite fijo de registros.
- Persistencia íntegra en `biblioteca.json`, con carga, guardado atómico, respaldo y validación.
- Reglas de negocio comprobables: disponibilidad, unicidad, bajas lógicas, fechas, vencimientos y devoluciones.
- Código modular, compilable con `-Wall -Wextra -Wpedantic` sin advertencias, y pruebas de la lógica central.
- Documentación y datos de ejemplo para demostrar el programa en la entrega.

**Non-Goals:**

- Autenticación, permisos por rol, multiusuario, red o concurrencia.
- Base de datos, ORM o bibliotecas externas de TUI/JSON.
- Interfaz gráfica de escritorio, ratón o exportación de reportes.
- Localización distinta del español o formatos de fecha diferentes de `AAAA-MM-DD`.
- Renovaciones o prórrogas de préstamos; el alcance cubre registro, vencimiento y devolución.

## Decisions

### Arquitectura por capas

La aplicación se divide en módulos con dependencias en una sola dirección:

```text
main
 └── screens (flujos de pantalla)
      ├── ui (terminal y componentes)
      ├── db (reglas de negocio y colecciones)
      └── json (persistencia)
           └── db/model
db ── dates, util
json ── util, model
ui ── util
```

- `util`: reserva/liberación de memoria, cadenas, recorte, comparación sin mayúsculas ni acentos, UTF-8.
- `dates`: fechas civiles, validación, comparación, suma de días y fecha actual.
- `model`: estructuras de dominio y constantes; sin lógica.
- `db`: arreglos dinámicos, CRUD, validaciones, préstamos y disponibilidad. No imprime ni lee archivos.
- `json`: parser y serializador JSON, mapeo al modelo y validación de integridad.
- `ui`: inicialización de terminal, teclado, dibujo, colores, tablas, formularios y diálogos.
- `screens`: menú principal y pantallas de cada capacidad; orquesta db, json y ui.
- `tests`: pruebas ejecutables de dates, db y json.

**Alternativas descartadas:** un solo archivo monolítico (difícil de probar y mantener) y una biblioteca externa de TUI/JSON (prohibida por el objetivo didáctico y añade dependencias).

### Modelo de datos y memoria dinámica

```c
typedef struct { int year, month, day; } Date;

typedef struct {
    int id;
    char *title, *author, *isbn, *category;
    int year;
    int total_copies;
    int available_copies;   /* caché de ejecución; no se persiste */
    bool active;
} Book;

typedef struct {
    int id;
    char *matricula, *first_name, *last_name, *career, *email, *phone;
    bool active;
} Student;

typedef struct {
    int id;
    char *code, *first_name, *last_name, *position, *email, *phone;
    bool active;
} Employee;

typedef struct {
    int id, book_id, student_id, employee_id;
    Date loan_date, due_date;
    bool returned;
    Date return_date;
} Loan;

typedef struct {
    Book *books;       size_t book_count, book_capacity;
    Student *students; size_t student_count, student_capacity;
    Employee *employees; size_t employee_count, employee_capacity;
    Loan *loans;       size_t loan_count, loan_capacity;
    int next_book_id, next_student_id, next_employee_id, next_loan_id;
    int loan_days;
} Library;
```

- Las cadenas de las entidades se reservan con `malloc` y se liberan con una función por entidad.
- Los arreglos crecen duplicando la capacidad; `realloc` se hace sobre un puntero temporal para no perder el bloque original si falla.
- `available_copies` es una caché para mostrar tablas sin recorrer todos los préstamos. Se recalcula desde `total_copies` y los préstamos sin devolver al cargar y después de cada operación que afecte existencias. El archivo no guarda este campo para no confiar en datos derivados.
- Los identificadores se generan con contadores `next_*`. Al cargar se inicializan con el máximo existente más uno. Como las bajas son lógicas y los préstamos históricos nunca se eliminan, no se reutilizan durante la operación normal.
- El estado de un préstamo no se almacena: se deriva de `returned`, `due_date` y la fecha actual (`activo`, `vencido`, `devuelto`).

**Alternativas descartadas:** listas enlazadas (peor localidad y recorrido para tablas), límites fijos (incumplen memoria dinámica) y guardar `available_copies` en JSON (permite inconsistencias).

### Reglas de negocio y transaccionalidad

Cada operación de `db` valida todo antes de modificar la biblioteca. Si una validación o una reserva de memoria falla, no se aplica ningún cambio parcial. Las funciones devuelven `bool` y escriben un mensaje en un búfer de error de 256 bytes.

Reglas principales:

- Texto obligatorio se recorta y se valida como no vacío; se aplican límites de longitud para que la TUI sea usable.
- Matrícula de estudiante y código de empleado son únicos entre todos los registros. El ISBN, si no está vacío, es único entre libros activos.
- Un libro se da de baja solo si no tiene préstamos activos. Un estudiante se da de baja solo si no tiene préstamos activos. Un empleado puede darse de baja aunque tenga préstamos históricos; deja de estar disponible para nuevos préstamos.
- Un préstamo exige libro, estudiante y empleado activos, al menos un ejemplar disponible y que el estudiante no tenga ya un préstamo activo del mismo libro.
- La fecha de préstamo es la fecha actual. El vencimiento es la fecha de préstamo más `loan_days`. La devolución usa la fecha indicada (por defecto hoy), no puede ser anterior al préstamo ni posterior a hoy.
- El plazo configurable debe estar entre 1 y 365 días y solo afecta préstamos nuevos.
- La disponibilidad nunca es negativa ni supera el total; las devoluciones reponen exactamente un ejemplar.

Los mensajes de error son específicos (campo, registro e identidad involucrada) para que la TUI pueda mostrarlos sin traducciones adicionales.

### Formato JSON y persistencia

Archivo `biblioteca.json`, UTF-8, con este esquema (versión 1):

```json
{
  "version": 1,
  "config": { "dias_prestamo": 14 },
  "libros": [
    { "id": 1, "titulo": "Cien años de soledad", "autor": "Gabriel García Márquez",
      "isbn": "978-0307474728", "categoria": "Novela", "anio": 1967,
      "ejemplares": 3, "activo": true }
  ],
  "estudiantes": [
    { "id": 1, "matricula": "2026-0001", "nombre": "Ana", "apellido": "Pérez",
      "carrera": "Software", "correo": "ana@itla.edu.do", "telefono": "809-555-0101",
      "activo": true }
  ],
  "empleados": [
    { "id": 1, "codigo": "EMP-001", "nombre": "Luis", "apellido": "Gómez",
      "cargo": "Bibliotecario", "correo": "luis@itla.edu.do", "telefono": "809-555-0202",
      "activo": true }
  ],
  "prestamos": [
    { "id": 1, "libro_id": 1, "estudiante_id": 1, "empleado_id": 1,
      "fecha_prestamo": "2026-12-01", "fecha_vencimiento": "2026-12-15",
      "fecha_devolucion": null }
  ]
}
```

Decisiones de persistencia:

- **Parser propio con DOM:** se lee el archivo completo en un búfer dinámico, se valida sintaxis y se construye un árbol JSON. Un DOM permite validar estructura, campos desconocidos y errores con línea/columna antes de mapear al modelo. Se rechazan claves duplicadas y una profundidad mayor de 32 niveles. Se soportan objetos, arreglos, cadenas con escapes (`\"`, `\\`, `\n`, `\uXXXX`), números, booleanos y `null`.
- **Carga transaccional:** se construye una `Library` temporal; si cualquier validación falla, se libera y no se reemplaza el estado actual. Al iniciar, un archivo inválido se reporta y el programa termina sin sobrescribirlo.
- **Integridad al cargar:** versión soportada, campos obligatorios, tipos, fechas reales, IDs únicos, referencias existentes, matrícula/código únicos, ISBN único entre activos, coherencia de préstamos (sin devolución futura, vencimiento posterior al préstamo, no duplicar préstamo activo del mismo libro/estudiante, existencias suficientes) y plazo entre 1 y 365. Los campos desconocidos se ignoran; el guardado escribe solo el esquema conocido.
- **Guardado atómico:** se serializa en `biblioteca.json.tmp`, se cierra y se verifica; se copia el archivo actual a `biblioteca.json.bak`; y se reemplaza el principal con `MoveFileExA(..., MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)` en Windows o `rename` en POSIX. Ante cualquier fallo se conserva el original y se elimina el temporal.
- **Guardado automático:** la capa de pantallas marca `dirty` tras cada mutación exitosa y llama a guardar antes de continuar. Si falla, el cambio queda en memoria, se muestra el error y se reintenta en la siguiente operación o al salir. Si el usuario sale con un guardado fallido, se pide confirmación explícita.
- **Límites defensivos:** tamaño máximo de archivo 64 MB, cadenas máximas validadas y comprobación de desbordamientos en capacidades y sumas de fechas.
- **Escritura legible:** JSON con indentación de dos espacios y salto de línea final; las cadenas UTF-8 se escriben directamente y solo se escapan comillas, barras, controles y secuencias inválidas.

**Alternativas descartadas:** guardar con `fprintf` directo sin parser (no se puede validar ni recuperar), un parser que mapee directamente a structs (peor manejo de errores y campos desconocidos) y sobrescribir el archivo en sitio (riesgo de corrupción).

### Fechas

- `Date` contiene año, mes y día; no se usa `struct tm` para la lógica porque normaliza fechas inválidas y depende de la zona horaria.
- La validación comprueba año, mes, día y años bisiestos. La suma de días usa el algoritmo de días civiles (Howard Hinnant), que maneja cambios de mes, año y bisiestos sin casos especiales.
- `today()` obtiene la fecha local con `time()` y `localtime()` una sola vez por operación.
- Comparación por tupla (año, mes, día) y diferencia en días para vencimientos y retrasos.
- Formato único de entrada/salida `AAAA-MM-DD`; la TUI muestra además el estado y los días de retraso.

### Interfaz TUI

**Plataforma.** `ui` encapsula las diferencias:

- Windows: `SetConsoleOutputCP(CP_UTF8)`, habilitación de `ENABLE_VIRTUAL_TERMINAL_PROCESSING`, tamaño con `GetConsoleScreenBufferInfo`, lectura con `_getch()` (flechas como secuencias de dos bytes). Si no se puede habilitar VT, se muestra un mensaje claro y se sale.
- POSIX: modo no canónico sin eco con `termios`, tamaño con `ioctl(TIOCGWINSZ)`, lectura con `read()` y secuencias ANSI.
- En ambos: pantalla alternativa, cursor oculto, colores ANSI y restauración en salida normal, `atexit` y manejador de Ctrl+C.

**Renderizado.** Redibujo completo de la pantalla en cada evento (sin doble búfer) para simplificar y evitar artefactos. Se limpia y se dibuja desde la fila 1. Tamaño mínimo 80×24; si no se cumple, se muestra un aviso y no se dibuja la pantalla. Se usan bordes Unicode (`─│┌┐└┘`) y utilidades UTF-8 para longitud, truncado y alineación por puntos de código, no por bytes.

**Componentes reutilizables:**

- `ui_menu`: título, opciones, selección con flechas, Enter y atajos.
- `ui_table`: columnas con ancho, encabezados, filas, selección, paginación, búsqueda y desplazamiento; indica rango visible y total.
- `ui_form`: campos tipados (`texto`, `entero`, `fecha`), navegación con Tab/flechas, edición UTF-8 con cursor, validación por campo y errores en línea.
- `ui_confirm`: diálogo modal sí/no para acciones destructivas.
- `ui_message`: mensaje modal de éxito, error o información.
- Encabezado con nombre de la biblioteca, fecha actual y sección; pie con atajos contextuales y estado de guardado.

**Paleta.** Colores ANSI de 16 colores: fondo por defecto, cian para títulos, verde para éxito, rojo para errores, amarillo para advertencias y fondo resaltado para la selección. Los colores no son la única señal: cada estado lleva texto.

**Pantallas y flujos:**

- Menú principal: Libros, Estudiantes, Empleados, Préstamos, Configuración, Guardar, Acerca de, Salir.
- Listas de libros/estudiantes/empleados: activos por defecto; `A` alta, `E` edición, `B` baja con confirmación, `/` búsqueda, Enter detalle, Esc volver.
- Formularios de alta/edición con los campos del modelo; el detalle muestra todos los datos, incluidos los préstamos activos y el historial.
- Préstamos: lista de activos por defecto; `H` alterna historial completo, `F` abre filtros (estado, estudiante, libro, empleado, limpiar), `N` nuevo préstamo, `D` devolución, Enter detalle.
- Nuevo préstamo: asistente de cuatro pasos (elegir libro disponible, estudiante activo, empleado activo y confirmar). Cada selector permite búsqueda. Al confirmar se crea el préstamo con fecha de hoy y vencimiento calculado, se guarda y se muestra el resultado.
- Devolución: desde el detalle o con `D`, confirmación y formulario de fecha de devolución (hoy por defecto) con validación.
- Configuración: plazo de préstamo en días con validación 1–365.
- Guardar: guardado manual con resultado; el estado `dirty` se muestra en el pie.
- Acerca de: nombre, versión, curso y formato de datos.

**Alternativas descartadas:** ncurses/PDCurses (dependencia externa y poca disponibilidad en Code::Blocks) y una interfaz línea por línea (no cumple el requisito TUI).

### Búsqueda sin mayúsculas ni acentos

Se decodifican los puntos de código UTF-8 de texto y patrón, se convierten las vocales acentuadas y la `ñ` a su base ASCII, y se comparan en minúsculas. Así “García” coincide con “garcia” y “PÉREZ” con “perez”. La búsqueda es por subcadena y se aplica a los campos indicados en cada listado.

### Compilación, proyecto y pruebas

- C11, GCC/MinGW. Flags: `-std=c11 -Wall -Wextra -Wpedantic -O2` y `-g` para depuración.
- `Makefile` con objetivos `all`, `test`, `run`, `clean`. `build.bat` detecta `gcc` en `PATH` o en la instalación de Code::Blocks y compila el ejecutable.
- `biblioteca.cbp` para abrir el proyecto en Code::Blocks con las mismas fuentes y el directorio de trabajo correcto.
- Pruebas en `tests/test_core.c` con un runner mínimo: fechas (bisiestos, fin de mes, suma, comparación), CRUD y reglas (unicidad, disponibilidad, préstamos duplicados, devoluciones, bajas), y JSON (round-trip con acentos/comillas/barras, archivo mal formado, versión no soportada, IDs duplicados, referencias huérfanas, claves duplicadas). Los archivos de prueba se crean en un directorio temporal y se eliminan al final.
- Verificación manual documentada en README: iniciar sin datos, alta de libro/estudiante/empleado, préstamo, salida, reinicio, devolución, vencimiento, búsqueda, terminal pequeña y restauración del cursor.
- Se compila también con `-fanalyzer` cuando esté disponible; si el entorno lo permite, se ejecutan las pruebas con AddressSanitizer.

### Datos de ejemplo y documentación

- `datos_ejemplo.json` incluye libros, estudiantes, empleados y préstamos (uno activo, uno vencido y uno devuelto) para demostrar la TUI sin cargar datos a mano. Se documenta copiarlo a `biblioteca.json`.
- `README.md` explica requisitos, compilación, ejecución, controles, estructura, formato JSON, reglas de validación, pruebas y solución de problemas (UTF-8, tamaño de terminal, directorio de trabajo en Code::Blocks).
- `.gitignore` excluye ejecutables, objetos, archivos temporales y `biblioteca.json`, pero conserva `datos_ejemplo.json`.

## Risks / Trade-offs

- **Parser JSON propio con errores sutiles** → DOM acotado, rechazo de claves duplicadas, límites de profundidad/tamaño, mensajes con línea/columna y pruebas de casos válidos e inválidos.
- **TUI dependiente de ANSI y UTF-8** → abstracción de plataforma, habilitación explícita de VT/CP 65001, mínimo de terminal y restauración con `atexit`/señales; si el terminal no soporta VT, se informa y se sale sin dejar la consola rota.
- **Desalineación visual por bytes UTF-8** → todas las operaciones de ancho/truncado cuentan puntos de código; se prueba con acentos, `ñ` y signos de apertura.
- **Disponibilidad cacheada desincronizada** → recálculo al cargar y tras cada mutación, validación de invariantes en pruebas y en modo de depuración.
- **Guardado automático lento con muchos registros** → el volumen esperado es pequeño; se reescribe el archivo completo, con escritura atómica y respaldo, priorizando integridad sobre velocidad.
- **Pérdida de datos por archivo corrupto** → nunca se sobrescribe un archivo inválido; se conserva y se muestra el diagnóstico. El respaldo `.bak` permite recuperar la versión anterior.
- **Compatibilidad de `MoveFileEx`/`rename`** → rutas y errores encapsulados por plataforma; se prueba el reemplazo y se conserva el original si falla.
- **Límites de longitud de la TUI** → se validan al guardar y al cargar; los textos largos se truncan solo en pantalla, no en el archivo.

## Migration Plan

No hay datos ni código previos que migrar. La primera ejecución parte de una biblioteca vacía; el archivo se crea en el primer guardado. Si existiera un `biblioteca.json` de una versión futura o inválida, el programa lo rechaza sin modificarlo y el usuario puede restaurar `biblioteca.json.bak` o corregir el archivo. Para revertir el cambio basta con eliminar los archivos generados y el ejecutable; el repositorio no se modifica fuera de `Tarea_8`.

## Open Questions

Ninguna pendiente. El formato de datos, las reglas de validación, los flujos de pantalla y las herramientas de compilación quedan fijados en este diseño.
