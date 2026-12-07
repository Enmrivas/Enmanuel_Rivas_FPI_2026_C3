# Spec Delta

## Purpose

Permite registrar y mantener a los estudiantes que solicitan préstamos, con una matrícula única que los identifica durante todo su historial bibliotecario.

## ADDED Requirements

### Requirement: Registro de estudiantes

El sistema SHALL permitir registrar un estudiante con matrícula, nombre, apellido, carrera, correo electrónico y teléfono, y SHALL asignar un identificador interno único e independiente de la matrícula.

#### Scenario: Registrar un estudiante nuevo
- **WHEN** el usuario ingresa matrícula, nombre, apellido y carrera válidos
- **THEN** el sistema crea el estudiante como activo con un identificador interno único

#### Scenario: Matrícula duplicada
- **WHEN** el usuario intenta registrar un estudiante con una matrícula que ya existe
- **THEN** el sistema rechaza el registro e indica el estudiante que ya usa esa matrícula

### Requirement: Validación de datos del estudiante

El sistema SHALL exigir matrícula, nombre, apellido y carrera no vacíos, y SHALL validar el formato del correo electrónico cuando se proporcione.

#### Scenario: Campos obligatorios vacíos
- **WHEN** el usuario intenta guardar un estudiante sin matrícula, nombre, apellido o carrera
- **THEN** el sistema rechaza el guardado e indica los campos faltantes

#### Scenario: Correo con formato inválido
- **WHEN** el usuario ingresa un correo electrónico sin una estructura válida
- **THEN** el sistema rechaza el valor y muestra un ejemplo de formato aceptado

### Requirement: Consulta y búsqueda de estudiantes

El sistema SHALL listar los estudiantes activos y SHALL permitir buscarlos por matrícula, nombre, apellido o carrera sin distinguir mayúsculas, minúsculas ni acentos.

#### Scenario: Buscar estudiante por matrícula
- **WHEN** el usuario escribe una matrícula o parte de ella
- **THEN** el sistema muestra los estudiantes activos cuya matrícula coincide

#### Scenario: Consultar un estudiante con préstamos
- **WHEN** el usuario abre el detalle de un estudiante
- **THEN** el sistema muestra sus datos y la cantidad de préstamos activos que posee

### Requirement: Edición de estudiantes

El sistema SHALL permitir editar los datos de un estudiante y SHALL rechazar un cambio de matrícula que coincida con la de otro estudiante.

#### Scenario: Editar datos personales
- **WHEN** el usuario modifica el nombre, apellido, carrera, correo o teléfono y confirma
- **THEN** el sistema guarda los cambios y conserva el identificador y el historial de préstamos

#### Scenario: Cambiar a una matrícula existente
- **WHEN** el usuario intenta asignar a un estudiante la matrícula de otro
- **THEN** el sistema rechaza el cambio y conserva la matrícula anterior

### Requirement: Baja lógica de estudiantes

El sistema SHALL dar de baja a un estudiante marcándolo como inactivo, SHALL impedir la baja si mantiene préstamos activos y SHALL excluir a los estudiantes inactivos de nuevos préstamos.

#### Scenario: Dar de baja un estudiante sin préstamos activos
- **WHEN** el usuario confirma la baja de un estudiante sin préstamos activos
- **THEN** el estudiante queda inactivo, deja de aparecer en el listado activo y conserva su historial

#### Scenario: Intentar dar de baja un estudiante con préstamos
- **WHEN** el usuario intenta dar de baja un estudiante con al menos un préstamo activo
- **THEN** el sistema rechaza la baja e indica cuántos préstamos debe devolver primero
