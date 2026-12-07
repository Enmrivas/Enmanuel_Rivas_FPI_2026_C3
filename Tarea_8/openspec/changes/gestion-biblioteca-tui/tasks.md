# Tasks

## 1. Base del proyecto y compilación

- [x] 1.1 Crear `src/`, `tests/`, un `src/main.c` mínimo, `.gitignore`, `Makefile`, `build.bat` y `biblioteca.cbp`; verificar que `build.bat` genere `biblioteca.exe` sin errores y que `mingw32-make clean all` funcione con el GCC de Code::Blocks.
- [x] 1.2 Documentar en `README.md` los requisitos, la compilación con `build.bat`/Make y la ejecución; verificar que los comandos copiados desde el README funcionen en una compilación limpia.

## 2. Utilidades y fechas

- [x] 2.1 Implementar `src/util.h` y `src/util.c` con reserva/liberación segura, duplicación y recorte de cadenas, búsqueda sin mayúsculas ni acentos, longitud y truncado UTF-8, y el runner de pruebas en `tests/test_core.c`; verificar `mingw32-make test` con casos de acentos, `ñ`, comillas y límites.
- [x] 2.2 Implementar `src/dates.h` y `src/dates.c` con parseo/formato `AAAA-MM-DD`, validación de calendario, comparación, suma de días y diferencia; verificar pruebas de bisiestos, fin de mes, cambio de año y fechas inválidas.
- [x] 2.3 Documentar en `README.md` el formato de fecha y las reglas de validación; verificar que los ejemplos documentados coincidan con las pruebas.

## 3. Modelo y gestión de entidades

- [x] 3.1 Definir `src/model.h` (`Book`, `Student`, `Employee`, `Loan`, `Date`, `Library`) e implementar en `src/db.c` la inicialización, liberación y crecimiento dinámico de los cuatro arreglos; verificar con una prueba que agregue más registros que la capacidad inicial y libere todo sin errores.
- [x] 3.2 Implementar CRUD y validación de libros (campos, año, ejemplares, ISBN único activo, IDs automáticos, disponibilidad inicial y baja lógica); verificar pruebas de alta, edición, duplicados y baja.
- [x] 3.3 Implementar CRUD y validación de estudiantes (matrícula única, correo, IDs y baja lógica); verificar pruebas de alta, edición, matrícula duplicada y baja.
- [x] 3.4 Implementar CRUD y validación de empleados (código único, correo, IDs y baja lógica); verificar pruebas de alta, edición, código duplicado y baja.
- [x] 3.5 Documentar en `README.md` el modelo de datos, los campos obligatorios y los límites de longitud; verificar que las reglas documentadas coincidan con las pruebas de las tareas 3.2–3.4.

## 4. Préstamos y reglas transversales

- [x] 4.1 Implementar la creación de préstamos con libro/estudiante/empleado activos, disponibilidad, rechazo de préstamo duplicado, ID único y vencimiento según `loan_days`; verificar pruebas de éxito, sin existencias, entidad inactiva y duplicado.
- [x] 4.2 Implementar la devolución con fecha, rechazo de doble devolución, cálculo de retraso y estados activo/vencido/devuelto; verificar pruebas de devolución normal, duplicada, tardía, vencida y vence hoy.
- [x] 4.3 Integrar las reglas de baja: libro o estudiante con préstamos activos no se desactivan, empleado sí, y disponibilidad recalculada; verificar pruebas de cada caso.
- [x] 4.4 Implementar consultas y filtros de préstamos (estado, estudiante, libro, empleado), historial y configuración del plazo 1–365; verificar pruebas de filtros, préstamo histórico con entidad inactiva y cambio de plazo que no altera préstamos existentes.
- [x] 4.5 Documentar en `README.md` el ciclo del préstamo, vencimientos y configuración; verificar que los ejemplos coincidan con las pruebas de 4.1–4.4.

## 5. Persistencia JSON

- [x] 5.1 Implementar `src/json.h` y `src/json.c`: parser DOM con objetos, arreglos, cadenas escapadas/`\uXXXX`, números, booleanos y null; rechazar sintaxis inválida, claves duplicadas y profundidad excesiva; verificar pruebas de JSON válido e inválido con línea/columna.
- [x] 5.2 Implementar la serialización JSON con escapado correcto y UTF-8; verificar el round-trip de títulos con comillas, barras, saltos de línea, acentos y `ñ`.
- [x] 5.3 Implementar el mapeo del esquema `version`/`config`/`libros`/`estudiantes`/`empleados`/`prestamos`, la carga transaccional y la validación de integridad (versión, IDs, referencias, fechas, ISBN, matrícula/código y disponibilidad); verificar pruebas de carga válida y de cada error de integridad sin modificar el archivo.
- [x] 5.4 Implementar el guardado atómico con archivo temporal, respaldo `.bak` y reemplazo por plataforma; verificar pruebas de guardado/recarga y de fallo que conserva el archivo original.
- [x] 5.5 Crear `datos_ejemplo.json` con libros, estudiantes, empleados y préstamos activo/vencido/devuelto, y documentar el formato JSON en `README.md`; verificar que una prueba cargue el ejemplo y que el README describa todos los campos.

## 6. Interfaz TUI

- [x] 6.1 Implementar `src/ui.h` y `src/ui.c` para Windows/POSIX: inicialización, tamaño, teclas, colores, cursor, pantalla alternativa y restauración; crear el menú principal con opciones provisionales; verificar ejecución, navegación, salida con Esc, restauración del cursor y aviso con terminal menor a 80×24.
- [x] 6.2 Implementar el componente de tabla y la pantalla de listado/detalle de libros en modo lectura; verificar con `datos_ejemplo.json` la paginación, el resaltado, la búsqueda y el mensaje de lista vacía.
- [x] 6.3 Implementar el componente de formulario y las pantallas de alta, edición y baja de libros con validación, confirmación, mensajes y guardado automático; verificar que los cambios persistan tras reiniciar y que los errores mantengan el formulario abierto.
- [x] 6.4 Implementar listados, formularios y bajas de estudiantes y empleados reutilizando tabla y formulario; verificar altas, ediciones, duplicados, bajas bloqueadas por préstamos y persistencia.
- [x] 6.5 Implementar la pantalla de préstamos con activos/historial, filtros por estado/estudiante/libro/empleado, asistente de nuevo préstamo y devolución con fecha; verificar el flujo completo con datos de ejemplo y que la disponibilidad y el JSON queden actualizados.
- [x] 6.6 Implementar configuración de plazo, guardado manual, pantalla Acerca de, indicador de cambios sin guardar y manejo de errores de carga/guardado; verificar cada opción y que un archivo inválido no se sobrescriba.
- [x] 6.7 Documentar en `README.md` los controles de teclado, pantallas y flujo de uso; verificar que cada tecla documentada funcione en la aplicación.

## 7. Integración y verificación final

- [ ] 7.1 Ejecutar `mingw32-make clean all test` y compilar con `-Wall -Wextra -Wpedantic`; verificar cero advertencias y todas las pruebas en verde.
- [ ] 7.2 Ejecutar el recorrido manual completo: biblioteca vacía, alta de libro/estudiante/empleado, préstamo, salida, reinicio, devolución, préstamo vencido de ejemplo, búsqueda y configuración; verificar que `biblioteca.json` refleje cada cambio.
- [ ] 7.3 Probar rutas de error: JSON mal formado, versión no soportada, claves duplicadas, referencia huérfana, terminal pequeña, terminal sin VT y Ctrl+C; verificar que el archivo original se conserve y la terminal se restaure.
- [ ] 7.4 Validar el cambio con `openspec validate gestion-biblioteca-tui --strict` y revisar que cada requisito de las seis especificaciones tenga cobertura en pruebas o en el recorrido manual; verificar el informe de validación sin errores.
- [ ] 7.5 Revisar memoria dinámica y fugas con las herramientas disponibles (`-fanalyzer`, ASan o revisión dirigida) y corregir hallazgos; verificar que las pruebas sigan pasando y no queden bloques sin liberar en los flujos probados.
- [ ] 7.6 Verificar que `README.md`, `datos_ejemplo.json`, `build.bat`, `Makefile` y `biblioteca.cbp` estén completos y que los comandos documentados funcionen desde una copia limpia; registrar el resultado.

## Workflow follow-up

- Revisar los artefactos y la implementación con el usuario antes de archivar.
- Archivar el cambio `gestion-biblioteca-tui` cuando la revisión esté aprobada.
