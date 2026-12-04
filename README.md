# APEX — Race Engineering

Aplicación de escritorio para simulación y análisis de monoplazas, telemetría y circuitos. Está desarrollada en C++/CLI, Windows Forms, .NET Framework 4.8 y GDI+; usa MySQL para almacenar configuraciones y resultados.

## Requisitos

- Windows 10 u 11.
- Visual Studio con la carga de trabajo **Desarrollo para el escritorio con C++**, soporte C++/CLI y Windows SDK.
- .NET Framework 4.8 Developer Pack.
- MySQL Server 8.0.
- MySQL Connector/NET 26.10. El proyecto usa `MySql.Data.dll`; si está instalado en otra ruta, se puede indicar al compilar con la propiedad `MySqlDataPath`.

## Preparar la base de datos

En MySQL Workbench, o con el cliente `mysql`, ejecuta en este orden:

1. `FSAE/schema.sql` — crea `fsae_db` y las tablas base.
2. `FSAE/seed.sql` — carga las configuraciones iniciales necesarias para explorar y simular.
3. `FSAE/trazabilidad.sql` — agrega los campos para guardar contexto y variantes de las simulaciones.
4. `FSAE/circuitos.sql` — habilita circuitos, sectores, puntos y telemetría de vuelta.

Usa una cuenta MySQL local con permisos sobre `fsae_db`. La aplicación solicita usuario, contraseña y puerto al iniciar; no hay credenciales guardadas en el repositorio.

## Compilar y ejecutar

1. Abre `FSAE.slnx` en Visual Studio.
2. Selecciona **x64** y **Debug** o **Release**.
3. Comprueba que `MySql.Data.dll` esté en la ruta definida en `FSAE/FSAE.vcxproj`. Para usar otra ruta, agrega `MySqlDataPath` a las propiedades de MSBuild.
4. Compila e inicia el proyecto `FSAE`.
5. Conecta a MySQL desde la ventana de conexión.

Los archivos de trazado y sus notas de licencia se copian junto al ejecutable desde `FSAE/circuitos/`. Conserva esa carpeta al distribuir o ejecutar una compilación.

## Contenido del repositorio

- `FSAE/` — implementación, recursos CSV y scripts SQL.
- `tests/` — prueba de integración y script de verificación para Windows.
- `docs/` — informe académico y archivos para reproducirlo.

No se versionan ejecutables, objetos, cachés ni carpetas de compilación; Visual Studio los genera localmente.
