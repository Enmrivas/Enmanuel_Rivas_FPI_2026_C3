# Spec Delta

## Purpose

Conserva todos los datos de la biblioteca en un archivo JSON de texto plano, legible y versionado, que puede cargarse nuevamente sin pérdida de información.

## ADDED Requirements

### Requirement: Archivo JSON único y versionado

El sistema SHALL guardar libros, estudiantes, empleados, préstamos y configuración en un único archivo UTF-8 llamado `biblioteca.json`, con un objeto raíz que incluye una versión de esquema y un arreglo por cada tipo de entidad.

#### Scenario: Guardar el estado completo
- **WHEN** el usuario guarda los datos
- **THEN** el archivo contiene todos los registros activos e inactivos, todos los préstamos y la configuración vigente en un JSON válido

#### Scenario: Archivo recién creado
- **WHEN** no existe `biblioteca.json` y el usuario guarda por primera vez
- **THEN** el sistema crea el archivo con la versión de esquema actual y arreglos vacíos para las entidades sin registros

### Requirement: Carga y reconstrucción de datos

El sistema SHALL cargar `biblioteca.json` al iniciar, SHALL reconstruir las colecciones en memoria dinámica y SHALL iniciar con una biblioteca vacía cuando el archivo no existe.

#### Scenario: Inicio sin archivo de datos
- **WHEN** el sistema inicia y `biblioteca.json` no existe
- **THEN** muestra la biblioteca vacía sin generar errores y crea el archivo al primer guardado

#### Scenario: Carga de datos existentes
- **WHEN** el sistema inicia con un archivo válido que contiene libros, estudiantes, empleados y préstamos
- **THEN** todas las entidades quedan disponibles en la interfaz con sus identificadores y relaciones originales

### Requirement: Validación de integridad al cargar

El sistema SHALL validar la estructura JSON, la versión del esquema, los campos obligatorios, los identificadores únicos, las referencias entre préstamos y entidades, y las fechas; si encuentra un error, SHALL rechazar la carga completa sin sobrescribir el archivo.

#### Scenario: Referencia a un libro inexistente
- **WHEN** un préstamo referencia un identificador de libro que no existe en el archivo
- **THEN** el sistema rechaza la carga, informa el préstamo y la referencia inválida, y conserva el archivo intacto

#### Scenario: Identificador duplicado
- **WHEN** el archivo contiene dos libros con el mismo identificador
- **THEN** el sistema rechaza la carga e indica los identificadores repetidos

#### Scenario: Versión de esquema no soportada
- **WHEN** la versión del archivo es mayor que la versión soportada por el programa
- **THEN** el sistema rechaza la carga e indica que el archivo fue creado por una versión más reciente

### Requirement: Guardado atómico con respaldo

El sistema SHALL escribir primero en un archivo temporal, SHALL reemplazar `biblioteca.json` solo cuando la escritura complete correctamente y SHALL conservar la versión anterior como `biblioteca.json.bak`.

#### Scenario: Guardado exitoso
- **WHEN** el guardado termina sin errores
- **THEN** el archivo principal contiene el estado nuevo y el respaldo contiene la versión inmediatamente anterior

#### Scenario: Error durante el guardado
- **WHEN** no se puede escribir el archivo temporal o reemplazar el archivo principal
- **THEN** el sistema informa el error, conserva el archivo original y mantiene los cambios en memoria para reintentar

### Requirement: Guardado automático

El sistema SHALL guardar automáticamente después de cada alta, edición, baja, préstamo, devolución o cambio de configuración, y SHALL volver a intentar el guardado al salir si el último intento falló.

#### Scenario: Guardado tras una operación
- **WHEN** el usuario completa una operación que modifica los datos
- **THEN** el sistema persiste el cambio antes de continuar y muestra un aviso si la escritura falla

#### Scenario: Salida con error de guardado pendiente
- **WHEN** el usuario elige salir después de un guardado fallido
- **THEN** el sistema intenta guardar nuevamente y, si vuelve a fallar, pide confirmación antes de salir sin persistir

### Requirement: Codificación y escapado de cadenas

El sistema SHALL escribir el archivo en UTF-8 y SHALL escapar correctamente comillas, barras invertidas, saltos de línea y caracteres de control, de modo que cualquier texto guardado se recupere idéntico al cargarlo.

#### Scenario: Texto con caracteres especiales
- **WHEN** un libro tiene un título con comillas, acentos o una barra invertida
- **THEN** el sistema lo guarda como JSON válido y al recargar el archivo muestra exactamente el mismo título

#### Scenario: JSON mal formado
- **WHEN** el archivo contiene una coma final, una llave sin cerrar o texto fuera de las cadenas
- **THEN** el sistema detecta el error de sintaxis, no carga datos parciales y conserva el archivo para su revisión
