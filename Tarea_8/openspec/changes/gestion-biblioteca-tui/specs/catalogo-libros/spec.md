# Spec Delta

## Purpose

Permite mantener el catálogo de libros de la biblioteca, con datos bibliográficos, existencias y disponibilidad coherente con los préstamos activos.

## ADDED Requirements

### Requirement: Registro de libros

El sistema SHALL permitir registrar un libro con título, autor, ISBN, categoría, año de publicación y cantidad total de ejemplares, y SHALL asignar automáticamente un identificador interno único y no reutilizable.

#### Scenario: Registrar un libro nuevo
- **WHEN** el usuario ingresa título, autor, ISBN, categoría, año y una cantidad total de ejemplares mayor que cero
- **THEN** el sistema crea el libro con un identificador único y marca todos sus ejemplares como disponibles

#### Scenario: Identificadores consecutivos
- **WHEN** el usuario registra dos libros en la misma sesión
- **THEN** el sistema asigna identificadores diferentes y crecientes a cada uno

### Requirement: Validación de datos del libro

El sistema SHALL exigir título, autor y cantidad de ejemplares válida, SHALL aceptar años entre 1000 y el año actual, y SHALL rechazar un ISBN no vacío que ya pertenezca a otro libro activo.

#### Scenario: Campos obligatorios vacíos
- **WHEN** el usuario intenta guardar un libro sin título o sin autor
- **THEN** el sistema rechaza el guardado e indica los campos faltantes

#### Scenario: Cantidad de ejemplares inválida
- **WHEN** el usuario ingresa una cantidad total de ejemplares menor que uno o no numérica
- **THEN** el sistema rechaza el valor y conserva el formulario abierto

#### Scenario: ISBN duplicado
- **WHEN** el usuario ingresa un ISBN que ya tiene otro libro activo
- **THEN** el sistema rechaza el registro e informa qué libro utiliza ese ISBN

### Requirement: Consulta y búsqueda de libros

El sistema SHALL listar los libros activos y SHALL permitir buscarlos por título, autor, ISBN o categoría sin distinguir mayúsculas, minúsculas ni acentos.

#### Scenario: Buscar por coincidencia parcial
- **WHEN** el usuario escribe una parte del título, autor, ISBN o categoría
- **THEN** el sistema muestra únicamente los libros activos que coinciden con el texto ingresado

#### Scenario: Sin resultados
- **WHEN** la búsqueda no coincide con ningún libro activo
- **THEN** el sistema muestra un mensaje de sin resultados y permite modificar la búsqueda

### Requirement: Edición y disponibilidad de libros

El sistema SHALL permitir editar los datos de un libro y SHALL recalcular los ejemplares disponibles como el total menos los préstamos activos, rechazando un total menor que dichos préstamos.

#### Scenario: Aumentar ejemplares
- **WHEN** el usuario aumenta el total de ejemplares de un libro
- **THEN** el sistema conserva los préstamos activos y aumenta los ejemplares disponibles en la misma cantidad

#### Scenario: Reducir por debajo de los préstamos activos
- **WHEN** el usuario intenta fijar un total de ejemplares menor que la cantidad de préstamos activos del libro
- **THEN** el sistema rechaza el cambio e indica cuántos ejemplares están prestados

### Requirement: Baja lógica de libros

El sistema SHALL dar de baja un libro marcándolo como inactivo en lugar de borrar sus datos, SHALL impedir la baja si tiene préstamos activos y SHALL excluir los libros inactivos de nuevas consultas y préstamos.

#### Scenario: Dar de baja un libro sin préstamos activos
- **WHEN** el usuario confirma la baja de un libro que no tiene préstamos activos
- **THEN** el libro queda inactivo, deja de aparecer en el catálogo activo y conserva su historial de préstamos

#### Scenario: Intentar dar de baja un libro prestado
- **WHEN** el usuario intenta dar de baja un libro con al menos un préstamo activo
- **THEN** el sistema rechaza la baja e indica que primero deben devolverse los ejemplares
