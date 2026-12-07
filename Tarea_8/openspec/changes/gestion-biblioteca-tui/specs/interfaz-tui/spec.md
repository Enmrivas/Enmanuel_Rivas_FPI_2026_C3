# Spec Delta

## Purpose

Define una interfaz de terminal navegable por teclado que permite operar todas las funciones de la biblioteca con retroalimentación visual clara y sin depender de una interfaz gráfica.

## ADDED Requirements

### Requirement: Navegación por teclado

La interfaz SHALL permitir recorrer menús y listas con las flechas arriba/abajo, confirmar con Enter y volver a la pantalla anterior con Escape, sin requerir el uso del ratón.

#### Scenario: Seleccionar una opción del menú
- **WHEN** el usuario presiona las flechas para mover el resaltado y Enter sobre una opción
- **THEN** la interfaz abre la pantalla correspondiente a esa opción

#### Scenario: Volver sin guardar
- **WHEN** el usuario presiona Escape dentro de una pantalla secundaria o un formulario
- **THEN** la interfaz regresa a la pantalla anterior sin aplicar cambios pendientes

### Requirement: Listas y tablas legibles

La interfaz SHALL mostrar los registros en tablas con encabezados de columna, fila resaltada, indicador de posición y desplazamiento cuando los registros excedan el espacio disponible.

#### Scenario: Lista con más filas que la pantalla
- **WHEN** una lista contiene más registros de los que caben en la terminal
- **THEN** la interfaz muestra solo una página de filas y permite desplazarse con las flechas sin perder el resaltado

#### Scenario: Lista vacía
- **WHEN** la lista consultada no tiene registros
- **THEN** la interfaz muestra un mensaje explícito de lista vacía en lugar de una tabla sin datos

### Requirement: Formularios con validación

La interfaz SHALL presentar formularios con campos etiquetados, navegación entre campos y mensajes de error junto al campo inválido, manteniendo abierto el formulario hasta que los datos sean válidos o el usuario cancele.

#### Scenario: Guardar un formulario incompleto
- **WHEN** el usuario intenta guardar un formulario con un campo obligatorio vacío
- **THEN** la interfaz resalta el campo, muestra el error y no cierra el formulario

#### Scenario: Guardar un formulario válido
- **WHEN** el usuario completa los campos obligatorios con valores válidos y confirma
- **THEN** la interfaz guarda el registro, muestra un mensaje de éxito y regresa a la lista

### Requirement: Confirmación de acciones destructivas

La interfaz SHALL solicitar confirmación explícita antes de eliminar o desactivar un registro y SHALL mostrar un mensaje de resultado después de la operación.

#### Scenario: Cancelar una eliminación
- **WHEN** el usuario elige eliminar un registro y responde que no en el diálogo de confirmación
- **THEN** el registro permanece sin cambios y la interfaz vuelve a la lista

#### Scenario: Confirmar una eliminación
- **WHEN** el usuario confirma la eliminación de un registro permitido
- **THEN** la interfaz aplica la baja y muestra un mensaje de éxito

### Requirement: Adaptación y restauración de la terminal

La interfaz SHALL adaptar su dibujo al tamaño actual de la terminal, mostrar los caracteres acentuados en UTF-8 y restaurar el cursor, los colores y el modo de entrada al salir o al producirse un error.

#### Scenario: Terminal demasiado pequeña
- **WHEN** el tamaño de la terminal no alcanza el mínimo requerido para dibujar la pantalla
- **THEN** la interfaz muestra un mensaje que indica el tamaño mínimo y no dibuja contenido incompleto

#### Scenario: Salida normal del programa
- **WHEN** el usuario elige salir o la aplicación termina por un error controlado
- **THEN** la terminal recupera el cursor visible, los colores originales y el modo de entrada normal
