# Spec Delta

## Purpose

Permite administrar al personal de la biblioteca que registra los préstamos, manteniendo la trazabilidad del empleado responsable de cada operación.

## ADDED Requirements

### Requirement: Registro de empleados

El sistema SHALL permitir registrar un empleado con código, nombre, apellido, cargo, correo electrónico y teléfono, y SHALL asignar un identificador interno único e independiente del código.

#### Scenario: Registrar un empleado nuevo
- **WHEN** el usuario ingresa código, nombre, apellido y cargo válidos
- **THEN** el sistema crea el empleado como activo con un identificador interno único

#### Scenario: Código duplicado
- **WHEN** el usuario intenta registrar un empleado con un código que ya existe
- **THEN** el sistema rechaza el registro e indica el empleado que ya usa ese código

### Requirement: Validación de datos del empleado

El sistema SHALL exigir código, nombre, apellido y cargo no vacíos, y SHALL validar el formato del correo electrónico cuando se proporcione.

#### Scenario: Campos obligatorios vacíos
- **WHEN** el usuario intenta guardar un empleado sin código, nombre, apellido o cargo
- **THEN** el sistema rechaza el guardado e indica los campos faltantes

#### Scenario: Correo con formato inválido
- **WHEN** el usuario ingresa un correo electrónico sin una estructura válida
- **THEN** el sistema rechaza el valor y muestra un ejemplo de formato aceptado

### Requirement: Consulta y búsqueda de empleados

El sistema SHALL listar los empleados activos y SHALL permitir buscarlos por código, nombre, apellido o cargo sin distinguir mayúsculas, minúsculas ni acentos.

#### Scenario: Buscar empleado por nombre
- **WHEN** el usuario escribe parte del nombre o apellido de un empleado
- **THEN** el sistema muestra los empleados activos que coinciden

#### Scenario: Consultar empleado con préstamos registrados
- **WHEN** el usuario abre el detalle de un empleado
- **THEN** el sistema muestra sus datos y la cantidad de préstamos activos que registró

### Requirement: Edición de empleados

El sistema SHALL permitir editar los datos de un empleado y SHALL rechazar un cambio de código que coincida con el de otro empleado.

#### Scenario: Editar datos del empleado
- **WHEN** el usuario modifica nombre, apellido, cargo, correo o teléfono y confirma
- **THEN** el sistema guarda los cambios y conserva el identificador y los préstamos registrados

#### Scenario: Cambiar a un código existente
- **WHEN** el usuario intenta asignar a un empleado el código de otro
- **THEN** el sistema rechaza el cambio y conserva el código anterior

### Requirement: Baja lógica de empleados

El sistema SHALL dar de baja a un empleado marcándolo como inactivo, SHALL conservar su referencia en los préstamos históricos y SHALL excluir a los empleados inactivos como responsables de nuevos préstamos.

#### Scenario: Dar de baja un empleado con préstamos históricos
- **WHEN** el usuario confirma la baja de un empleado que solo tiene préstamos ya devueltos
- **THEN** el empleado queda inactivo y el historial sigue mostrando su nombre como responsable

#### Scenario: Intentar registrar un préstamo con un empleado inactivo
- **WHEN** el usuario intenta seleccionar un empleado inactivo como responsable de un préstamo
- **THEN** el sistema no lo ofrece en la selección y rechaza la operación si se envía su identificador
