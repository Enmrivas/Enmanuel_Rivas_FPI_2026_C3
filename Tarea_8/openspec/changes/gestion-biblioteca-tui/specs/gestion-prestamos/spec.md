# Spec Delta

## Purpose

Gestiona el ciclo completo de un préstamo bibliotecario, desde su registro con fecha de préstamo y vencimiento hasta la devolución, controlando la disponibilidad de ejemplares y los vencimientos.

## ADDED Requirements

### Requirement: Registro de préstamos

El sistema SHALL permitir registrar un préstamo seleccionando un libro activo con ejemplares disponibles, un estudiante activo y un empleado activo, y SHALL asignar un identificador único, la fecha de préstamo y una fecha de vencimiento calculada.

#### Scenario: Registrar un préstamo válido
- **WHEN** el usuario selecciona un libro con ejemplares disponibles, un estudiante activo y un empleado activo
- **THEN** el sistema crea el préstamo con la fecha actual, calcula el vencimiento según el plazo configurado y reduce en uno los ejemplares disponibles

#### Scenario: Libro sin ejemplares disponibles
- **WHEN** el usuario intenta prestar un libro cuyos ejemplares disponibles son cero
- **THEN** el sistema rechaza la operación e indica que no hay existencias disponibles

#### Scenario: Entidad inactiva
- **WHEN** el usuario intenta prestar con un libro, estudiante o empleado inactivo
- **THEN** el sistema rechaza la operación e indica cuál entidad no está activa

### Requirement: Restricciones de préstamo

El sistema SHALL impedir que un mismo estudiante tenga dos préstamos activos del mismo libro y SHALL rechazar cualquier préstamo que dejaría la disponibilidad del libro en un valor negativo.

#### Scenario: Préstamo duplicado del mismo libro
- **WHEN** el usuario intenta prestar a un estudiante un libro que ya tiene prestado sin devolver
- **THEN** el sistema rechaza la operación e informa el préstamo activo existente

#### Scenario: Disponibilidad insuficiente
- **WHEN** otro usuario devuelve o modifica datos mientras se registra un préstamo y ya no quedan ejemplares
- **THEN** el sistema valida nuevamente la disponibilidad y rechaza el préstamo sin alterar el contador

### Requirement: Gestión de fechas

El sistema SHALL almacenar y mostrar fechas en formato `AAAA-MM-DD`, SHALL validar que sean fechas de calendario reales, SHALL impedir fechas de préstamo futuras y SHALL exigir que el vencimiento sea posterior a la fecha de préstamo y que la devolución no sea anterior al préstamo ni posterior a hoy.

#### Scenario: Fecha de calendario inválida
- **WHEN** el usuario ingresa una fecha como `2026-02-30` o un formato distinto de `AAAA-MM-DD`
- **THEN** el sistema rechaza el valor y solicita una fecha válida

#### Scenario: Fecha de préstamo futura
- **WHEN** el usuario intenta registrar un préstamo con fecha posterior a hoy
- **THEN** el sistema rechaza la fecha e indica que el préstamo no puede ser futuro

#### Scenario: Devolución anterior al préstamo
- **WHEN** el usuario intenta registrar una devolución con fecha anterior a la fecha del préstamo
- **THEN** el sistema rechaza la devolución y conserva el préstamo activo

### Requirement: Devolución de préstamos

El sistema SHALL registrar la devolución de un préstamo activo con la fecha indicada o la fecha actual por defecto, SHALL incrementar en uno los ejemplares disponibles del libro y SHALL impedir una segunda devolución del mismo préstamo.

#### Scenario: Devolución normal
- **WHEN** el usuario selecciona un préstamo activo y confirma la devolución
- **THEN** el sistema guarda la fecha de devolución, marca el préstamo como devuelto y repone un ejemplar disponible

#### Scenario: Devolución duplicada
- **WHEN** el usuario intenta devolver un préstamo que ya fue devuelto
- **THEN** el sistema rechaza la operación e indica la fecha en que ya se devolvió

#### Scenario: Devolución tardía
- **WHEN** la fecha de devolución es posterior a la fecha de vencimiento
- **THEN** el sistema registra la devolución y muestra los días de retraso acumulados

### Requirement: Vencimientos y estados

El sistema SHALL derivar el estado de cada préstamo como activo, vencido o devuelto, considerando vencido un préstamo sin devolver cuya fecha de vencimiento sea anterior a hoy, y SHALL mostrar los días transcurridos desde el vencimiento.

#### Scenario: Préstamo vencido
- **WHEN** un préstamo activo tiene fecha de vencimiento anterior a la fecha actual
- **THEN** el sistema lo muestra como vencido y calcula los días de retraso

#### Scenario: Préstamo que vence hoy
- **WHEN** un préstamo activo tiene fecha de vencimiento igual a la fecha actual
- **THEN** el sistema lo mantiene como activo y no lo cuenta como vencido

#### Scenario: Préstamo devuelto
- **WHEN** un préstamo tiene fecha de devolución registrada
- **THEN** el sistema lo muestra como devuelto aunque su vencimiento haya sido anterior a la devolución

### Requirement: Consulta e historial de préstamos

El sistema SHALL listar los préstamos activos y el historial completo, SHALL permitir filtrar por estado, estudiante, libro o empleado y SHALL conservar los préstamos históricos aunque sus entidades asociadas hayan sido dadas de baja.

#### Scenario: Filtrar por estado vencido
- **WHEN** el usuario selecciona el filtro de préstamos vencidos
- **THEN** el sistema muestra solo los préstamos sin devolver cuya fecha de vencimiento es anterior a hoy

#### Scenario: Historial de un libro inactivo
- **WHEN** el usuario consulta el historial de un libro dado de baja
- **THEN** el sistema muestra sus préstamos anteriores y el nombre del libro aunque ya no esté activo

### Requirement: Configuración del plazo de préstamo

El sistema SHALL permitir configurar el plazo de préstamo en días con un rango de 1 a 365, SHALL persistir el valor y SHALL aplicar los cambios únicamente a los préstamos creados después de la modificación.

#### Scenario: Cambiar el plazo predeterminado
- **WHEN** el usuario establece un plazo de 21 días y guarda la configuración
- **THEN** los nuevos préstamos vencen 21 días después de su fecha de préstamo y los préstamos existentes conservan su vencimiento

#### Scenario: Plazo fuera de rango
- **WHEN** el usuario intenta configurar un plazo de cero días o mayor que 365
- **THEN** el sistema rechaza el valor y conserva el plazo anterior

### Requirement: Coherencia de disponibilidad

El sistema SHALL mantener los ejemplares disponibles de cada libro iguales a su total de ejemplares menos sus préstamos activos, y SHALL recalcular ese valor al cargar los datos y después de cada préstamo o devolución.

#### Scenario: Recalcular tras cargar datos
- **WHEN** el sistema carga el archivo de datos con libros y préstamos activos
- **THEN** recalcula la disponibilidad de cada libro a partir del total y de los préstamos sin devolver

#### Scenario: Devolución repone un ejemplar
- **WHEN** se registra la devolución de un préstamo activo
- **THEN** la disponibilidad del libro aumenta exactamente en uno sin superar su total de ejemplares
