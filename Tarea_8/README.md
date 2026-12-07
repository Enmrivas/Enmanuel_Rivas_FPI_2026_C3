# Biblioteca ITLA

Sistema de gestión de biblioteca desarrollado en C para la Tarea 8 de Fundamentos de Programación. Incluye una interfaz TUI navegable por teclado, memoria dinámica y persistencia en un archivo JSON de texto plano.

## Requisitos

- Windows 10 o superior con MinGW/GCC (el que incluye Code::Blocks) o un sistema POSIX con GCC.
- Terminal de al menos 80 columnas por 24 filas.
- No requiere bibliotecas externas.

## Compilación

### Windows con `build.bat`

El script busca `gcc` en el `PATH` y, si no lo encuentra, en las rutas habituales de Code::Blocks y MSYS2:

```bat
build.bat
```

Genera `biblioteca.exe` en la carpeta del proyecto.

Para compilar y ejecutar las pruebas:

```bat
build.bat test
```

Para limpiar los artefactos:

```bat
build.bat clean
```

### Windows o POSIX con Make

Agrega el `bin` de MinGW al `PATH` si usas Windows:

```bat
set PATH=C:\Program Files\CodeBlocks\MinGW\bin;%PATH%
mingw32-make
mingw32-make test
```

En POSIX:

```sh
make
make test
```

## Ejecución

Desde la carpeta del proyecto:

```bat
biblioteca.exe
```

En POSIX:

```sh
./biblioteca
```

La aplicación usa `biblioteca.json` en el directorio de trabajo. Si el archivo no existe, inicia con una biblioteca vacía y lo crea en el primer guardado. En Code::Blocks, el directorio de trabajo del proyecto está configurado como la carpeta del proyecto.

## Interfaz TUI

La aplicación usa la pantalla alternativa del terminal, colores ANSI y UTF-8. Requiere al menos 80 columnas por 24 filas; si la ventana es menor, muestra un aviso con el tamaño actual y espera a que se ajuste o se pulse Esc.

### Controles generales

| Tecla | Acción |
| --- | --- |
| Flechas arriba/abajo | Mover la selección en menús y listas |
| Flechas izquierda/derecha | Mover el cursor dentro de un campo |
| Enter | Confirmar, pasar al siguiente campo o guardar |
| Esc | Volver a la pantalla anterior o cancelar sin aplicar cambios |
| Tab | Pasar al siguiente campo de un formulario |
| Inicio / Fin | Ir al inicio o al final del campo |
| Retroceso / Supr | Borrar un carácter |
| Ctrl+S | Guardar el formulario actual |
| Ctrl+C | Salir de forma controlada y restaurar la terminal |

### Menú principal

| Opción | Descripción |
| --- | --- |
| Libros | Alta, edición, baja, búsqueda y detalle de libros. |
| Estudiantes | Alta, edición, baja, búsqueda y detalle de estudiantes. |
| Empleados | Alta, edición, baja, búsqueda y detalle de empleados. |
| Préstamos | Préstamos activos, historial, filtros, alta y devolución. |
| Configuración | Plazo de préstamo entre 1 y 365 días. |
| Guardar | Guardado manual del estado completo. |
| Acerca de | Nombre, versión y formato de datos. |
| Salir | Guarda los cambios pendientes y cierra la aplicación. |

### Listas de libros, estudiantes y empleados

| Tecla | Acción |
| --- | --- |
| `A` | Alta de un registro. |
| `E` | Edición del registro seleccionado. |
| `B` | Baja lógica con confirmación. |
| `/` | Búsqueda por texto; no distingue mayúsculas ni acentos. |
| Enter | Ver el detalle y el historial de préstamos del registro. |
| Esc | Volver al menú principal. |

La cabecera de cada lista indica cuántos registros coinciden y qué rango se está mostrando. Las flechas desplazan la selección cuando hay más filas que espacio disponible. Los formularios marcan los campos obligatorios con `*`; si la validación falla, el campo problemático queda resaltado y el error se muestra dentro del formulario, que permanece abierto.

### Préstamos

La lista muestra por defecto los préstamos activos. Las teclas disponibles son:

| Tecla | Acción |
| --- | --- |
| `N` | Nuevo préstamo con un asistente de cuatro pasos. |
| `D` | Registrar la devolución del préstamo seleccionado. |
| `F` | Abrir el menú de filtros. |
| `H` | Alternar entre préstamos activos e historial completo. |
| Enter | Ver el detalle del préstamo. |
| Esc | Volver al menú principal. |

El asistente de nuevo préstamo pide, en orden, el libro con existencias disponibles, el estudiante activo, el empleado activo y una confirmación. Cada selector incluye la opción **Buscar...** como primera fila; para elegir el primer registro de la lista hay que bajar una vez antes de pulsar Enter. La devolución pide la fecha en formato `AAAA-MM-DD` y la valida contra la fecha de préstamo y la fecha actual.

El menú de filtros permite ver todos, activos, vencidos o devueltos, filtrar por identificador de estudiante, libro o empleado, y limpiar todos los filtros. Los filtros se combinan entre sí.

### Estado de guardado

La esquina superior derecha muestra `Datos guardados` o `Cambios sin guardar`. Cada alta, edición, baja, préstamo, devolución o cambio de configuración se guarda automáticamente antes de continuar. Si el guardado falla, el cambio permanece en memoria, se muestra el error y se vuelve a intentar al guardar de nuevo o al salir. La opción **Guardar** fuerza la escritura aunque no haya cambios pendientes y crea `biblioteca.json` si todavía no existe.

## Flujo de uso recomendado

1. Copia los datos de ejemplo con `copy datos_ejemplo.json biblioteca.json` (o inicia con una biblioteca vacía).
2. Abre **Libros**, **Estudiantes** y **Empleados** para revisar o completar el catálogo. Las altas se hacen con `A` y los formularios guardan automáticamente al confirmar.
3. En **Préstamos**, pulsa `N` y elige un libro con existencias, un estudiante y un empleado activos. El vencimiento se calcula con el plazo configurado.
4. Para registrar una devolución, selecciona el préstamo y pulsa `D`; la fecha se valida contra el préstamo y la fecha actual.
5. Usa `F` para filtrar por estado o entidad y `H` para consultar el historial completo, incluidos los préstamos devueltos.
6. Ajusta el plazo en **Configuración** si lo necesitas. El cambio solo afecta a préstamos nuevos.
7. Sal con **Salir** o `Ctrl+C`; los cambios pendientes se guardan antes de cerrar.

## Estructura del proyecto

```text
Tarea_8/
├── src/
│   ├── main.c           Arranque, carga inicial y cierre
│   ├── ui.h / ui.c      Terminal, teclado, colores, tablas, formularios y diálogos
│   ├── screens.h / .c   Menú principal y pantallas de cada módulo
│   ├── model.h          Estructuras Book, Student, Employee, Loan, Date y Library
│   ├── db.h / db.c      CRUD, préstamos, devoluciones, filtros y validaciones
│   ├── json.h / json.c  Parser, serializador, carga transaccional y guardado atómico
│   ├── dates.h / .c     Fechas ISO, calendario, sumas y diferencias
│   └── util.h / util.c  Memoria, cadenas, UTF-8, búsqueda y archivos
├── tests/
│   └── test_core.c      Pruebas automatizadas (414 comprobaciones)
├── openspec/            Propuesta, especificaciones, diseño y tareas del cambio
├── datos_ejemplo.json   Datos de demostración
├── build.bat            Compilación para Windows
├── Makefile             Compilación con Make
├── biblioteca.cbp       Proyecto de Code::Blocks
└── README.md
```

## Persistencia JSON

Todos los datos se guardan en `biblioteca.json`, en UTF-8 y con un único objeto raíz versionado. El archivo se crea en el directorio de trabajo la primera vez que se guarda. Para probar la aplicación con datos de demostración:

```bat
copy datos_ejemplo.json biblioteca.json
biblioteca.exe
```

El esquema de la versión 1 es:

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
      "carrera": "Software", "correo": "ana@itla.edu.do",
      "telefono": "809-555-0101", "activo": true }
  ],
  "empleados": [
    { "id": 1, "codigo": "EMP-001", "nombre": "Luis", "apellido": "Gómez",
      "cargo": "Bibliotecario", "correo": "luis@itla.edu.do",
      "telefono": "809-555-0202", "activo": true }
  ],
  "prestamos": [
    { "id": 1, "libro_id": 1, "estudiante_id": 1, "empleado_id": 1,
      "fecha_prestamo": "2026-12-01", "fecha_vencimiento": "2026-12-15",
      "fecha_devolucion": null }
  ]
}
```

| Campo | Tipo | Descripción |
| --- | --- | --- |
| `version` | entero | Versión del esquema; actualmente `1`. |
| `config.dias_prestamo` | entero | Plazo de préstamo entre 1 y 365 días. |
| `libros[].id` | entero | Identificador interno único. |
| `libros[].titulo`, `autor` | texto | Datos obligatorios del libro. |
| `libros[].isbn`, `categoria` | texto | Datos opcionales; el ISBN no vacío es único entre libros activos. |
| `libros[].anio` | entero | Año entre 1000 y el año actual. |
| `libros[].ejemplares` | entero | Total de ejemplares, mayor que cero. |
| `libros[].activo` | booleano | `false` para un libro dado de baja. |
| `estudiantes[].id` | entero | Identificador interno único. |
| `estudiantes[].matricula`, `nombre`, `apellido`, `carrera` | texto | Datos obligatorios; la matrícula es única. |
| `estudiantes[].correo`, `telefono` | texto | Datos opcionales; el correo se valida si no está vacío. |
| `estudiantes[].activo` | booleano | `false` para un estudiante dado de baja. |
| `empleados[].id` | entero | Identificador interno único. |
| `empleados[].codigo`, `nombre`, `apellido`, `cargo` | texto | Datos obligatorios; el código es único. |
| `empleados[].correo`, `telefono` | texto | Datos opcionales; el correo se valida si no está vacío. |
| `empleados[].activo` | booleano | `false` para un empleado dado de baja. |
| `prestamos[].id` | entero | Identificador interno único. |
| `prestamos[].libro_id`, `estudiante_id`, `empleado_id` | entero | Referencias a registros existentes. |
| `prestamos[].fecha_prestamo`, `fecha_vencimiento` | texto | Fechas ISO `AAAA-MM-DD`; el vencimiento debe ser posterior al préstamo. |
| `prestamos[].fecha_devolucion` | texto o `null` | Fecha de devolución o `null` si sigue activo. |

La disponibilidad (`available_copies`) no se guarda: se recalcula al cargar y después de cada préstamo o devolución. Al cargar se validan la versión, los tipos, las claves duplicadas, los identificadores, las referencias, las fechas, el ISBN, la matrícula, el código y la coherencia de existencias. Un archivo inválido se rechaza completo y no se sobrescribe.

El guardado es atómico: primero escribe `biblioteca.json.tmp`, luego copia la versión anterior a `biblioteca.json.bak` y finalmente reemplaza el archivo principal. Si falla cualquier paso, se conserva el archivo original y se elimina el temporal.

## Modelo de datos

La biblioteca mantiene cuatro colecciones dinámicas: libros, estudiantes, empleados y préstamos. Cada registro recibe un identificador interno automático, único y no reutilizable; las bajas son lógicas, por lo que los datos y el historial se conservan con `activo` en `false`.

| Entidad | Campos obligatorios | Campos opcionales | Límites de longitud |
| --- | --- | --- | --- |
| Libro | título, autor, año, ejemplares | ISBN, categoría | título 200, autor 120, ISBN 32, categoría 60 |
| Estudiante | matrícula, nombre, apellido, carrera | correo, teléfono | matrícula 40, nombre y apellido 80, carrera 80, correo 120, teléfono 30 |
| Empleado | código, nombre, apellido, cargo | correo, teléfono | código 40, nombre y apellido 80, cargo 60, correo 120, teléfono 30 |

Reglas de validación:

- Los campos de texto se recortan y no pueden quedar vacíos cuando son obligatorios.
- El año del libro debe estar entre 1000 y el año actual; la cantidad de ejemplares debe ser mayor que cero.
- Un ISBN no vacío solo puede pertenecer a un libro activo. La matrícula y el código de empleado son únicos entre todos los registros, activos o inactivos.
- El correo, cuando se proporciona, debe tener una estructura similar a `nombre@dominio.com`.
- Los ejemplares disponibles se calculan como el total menos los préstamos activos; no se guardan en el JSON.
- Un libro o estudiante con préstamos activos no puede darse de baja. Un empleado sí puede darse de baja y conserva su referencia en el historial.

## Formato de fechas

Todas las fechas se ingresan, guardan y muestran en formato ISO `AAAA-MM-DD`, por ejemplo `2026-12-07`.

- El sistema valida que la fecha exista en el calendario, incluidos los años bisiestos. `2024-02-29` es válida; `2023-02-29`, `2026-02-30` y `2026-13-01` no lo son.
- La fecha de préstamo es la fecha actual del sistema.
- La fecha de vencimiento se calcula sumando el plazo configurado (1 a 365 días) a la fecha de préstamo.
- La fecha de devolución no puede ser anterior a la fecha de préstamo ni posterior a hoy.
- Un préstamo está vencido cuando sigue activo y su fecha de vencimiento es anterior a hoy. Si vence hoy, todavía se considera activo.

Las pruebas automatizadas cubren años bisiestos, cambios de mes y de año, fechas inválidas y diferencias de días.

## Préstamos y devoluciones

- Un préstamo requiere un libro, un estudiante y un empleado activos. El libro debe tener al menos un ejemplar disponible.
- Un estudiante no puede tener dos préstamos activos del mismo libro.
- La fecha de préstamo es la fecha actual. El vencimiento se calcula sumando el plazo configurado, que por defecto es de 14 días.
- El plazo se puede cambiar entre 1 y 365 días. El cambio solo afecta a los préstamos creados después; los vencimientos existentes no se modifican.
- La devolución usa la fecha indicada (hoy por defecto). No puede ser anterior al préstamo ni posterior a hoy. Una segunda devolución del mismo préstamo se rechaza e informa la fecha original.
- Los estados se derivan de los datos: `Activo` si no se ha devuelto y el vencimiento es hoy o posterior; `Vencido` si no se ha devuelto y el vencimiento ya pasó; `Devuelto` si tiene fecha de devolución. Un préstamo que vence hoy sigue siendo activo.
- Los días de retraso se calculan contra el vencimiento, tanto para préstamos vencidos como para devoluciones tardías.
- La disponibilidad se recalcula como total de ejemplares menos préstamos sin devolver, al cargar los datos y después de cada préstamo o devolución.
- Los listados permiten filtrar por estado, estudiante, libro o empleado. El historial conserva los préstamos aunque el libro, estudiante o empleado ya esté inactivo.
- Un libro o estudiante con préstamos activos no se puede dar de baja; un empleado sí, y su nombre permanece en el historial.

## Búsqueda

Las búsquedas no distinguen mayúsculas, minúsculas ni acentos: `garcia` encuentra `García`, `PEREZ` encuentra `Pérez` y `nino` encuentra `niño`.

## Estado

La implementación del cambio `gestion-biblioteca-tui` está completa: las seis capacidades (interfaz TUI, catálogo de libros, estudiantes, empleados, préstamos y persistencia JSON) están implementadas y cubiertas por 414 comprobaciones automatizadas. La compilación con MinGW/GCC no produce advertencias con `-Wall -Wextra -Wpedantic`.

Los artefactos de planificación y las especificaciones están en `openspec/changes/gestion-biblioteca-tui/`. El cambio queda listo para revisión y archivo.
