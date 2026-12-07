# Proposal

## Why

La Tarea 8 requiere un programa en C que demuestre el uso de interfaz de usuario de terminal (TUI), memoria dinámica, persistencia en un archivo JSON de texto plano y la gestión integral de una biblioteca. Actualmente el proyecto no cuenta con una aplicación que integre estos conceptos en un solo sistema ejecutable y verificable.

## What Changes

- Se crea una aplicación de consola en C para la gestión de una biblioteca, con interfaz TUI navegable por teclado (flechas, Enter y Escape) y soporte para UTF-8.
- Se implementa el catálogo de libros con alta, consulta, edición, baja lógica y control de ejemplares totales y disponibles.
- Se implementa la gestión de estudiantes y de empleados con alta, consulta, edición, baja lógica y validación de matrícula/código único.
- Se implementa la gestión de préstamos: registro de un préstamo con fecha de préstamo y fecha de devolución esperada, devolución, detección de préstamos vencidos y consulta del historial.
- Se implementa la persistencia completa en un archivo `biblioteca.json` de texto plano, con carga al iniciar, guardado explícito y guardado automático al salir.
- Se implementa toda la colección de entidades con memoria dinámica (arreglos redimensionables con `realloc` y cadenas reservadas con `malloc`), sin límites fijos de registros.
- Se añade una capa de fechas propia para validar, calcular, comparar y formatear fechas en formato ISO `AAAA-MM-DD`.
- Se incluye compilación con Makefile y script para MinGW/GCC en Windows, además de pruebas automatizadas de la lógica de negocio y de la persistencia JSON.
- Se documenta el uso, la estructura del proyecto y el formato del archivo de datos.

**Fuera de alcance:** base de datos externa, aplicación multiusuario o en red, autenticación de usuarios, interfaz gráfica de escritorio, generación de reportes PDF y uso de bibliotecas externas de TUI o de JSON.

## Capabilities

### New Capabilities

- `interfaz-tui`: navegación, renderizado, formularios, tablas, mensajes y manejo de teclado de la interfaz de terminal.
- `catalogo-libros`: alta, consulta, búsqueda, edición y baja lógica de libros, con control de ejemplares.
- `gestion-estudiantes`: alta, consulta, búsqueda, edición y baja lógica de estudiantes.
- `gestion-empleados`: alta, consulta, búsqueda, edición y baja lógica de empleados.
- `gestion-prestamos`: registro de préstamos, devoluciones, fechas, vencimientos, disponibilidad e historial.
- `persistencia-json`: carga y guardado íntegro de los datos en un archivo JSON de texto plano, con validación y recuperación ante errores.

### Modified Capabilities

Ninguna. El proyecto no tiene capacidades existentes en `openspec/specs/`.

## Impact

- **Código nuevo:** `src/main.c`, módulos de interfaz, lógica de negocio, almacenamiento, JSON, fechas y utilidades; `tests/` para pruebas.
- **Datos:** archivo `biblioteca.json` en el directorio de ejecución; se crea automáticamente si no existe.
- **Dependencias:** solo biblioteca estándar de C y APIs de consola del sistema (Win32 en Windows, termios en POSIX), sin dependencias de terceros.
- **Herramientas:** GCC/MinGW y Make; se incluye un script de compilación para Windows.
- **Documentación:** `README.md` del proyecto con instrucciones de compilación, ejecución y formato de datos.
