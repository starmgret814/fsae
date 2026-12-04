param([string]$Evidencia = (Join-Path $PSScriptRoot '..\x64\Verificacion'))

$ErrorActionPreference = 'Stop'
$raiz = Split-Path $PSScriptRoot -Parent
$puerto = 33461
$binMySQL = Join-Path $env:ProgramFiles 'MySQL\MySQL Server 8.0\bin'
$mysql = Join-Path $binMySQL 'mysql.exe'
$mysqld = Join-Path $binMySQL 'mysqld.exe'
$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
$msbuild = & $vswhere -latest -requires Microsoft.Component.MSBuild -find 'MSBuild\Current\Bin\MSBuild.exe' | Select-Object -First 1
if (!$msbuild -or !(Test-Path $mysql) -or !(Test-Path $mysqld)) {
    throw 'Se requieren Visual Studio con MSBuild y MySQL Server 8.0.'
}
if (Get-NetTCPConnection -LocalPort $puerto -State Listen -ErrorAction SilentlyContinue) {
    throw "El puerto reservado $puerto está ocupado. La verificación requiere una instancia aislada."
}

$temporal = [IO.Path]::GetFullPath((Join-Path $env:TEMP ('apex-verificacion-' + [guid]::NewGuid().ToString('N'))))
New-Item -ItemType Directory -Path $temporal | Out-Null
$Evidencia = [IO.Path]::GetFullPath($Evidencia)
New-Item -ItemType Directory -Path $Evidencia -Force | Out-Null
$servidor = $null
try {
    $data = '"--datadir=' + $temporal + '"'
    $inicio = Start-Process $mysqld -ArgumentList @('--no-defaults','--initialize-insecure',$data) -WindowStyle Hidden -PassThru -Wait
    if ($inicio.ExitCode) { throw 'Falló la inicialización de la instancia desechable.' }
    $servidor = Start-Process $mysqld -ArgumentList @('--no-defaults', '--bind-address=127.0.0.1', "--port=$puerto", '--mysqlx=OFF', $data) -WindowStyle Hidden -PassThru
    $cliente = @('--protocol=TCP','--host=127.0.0.1',"--port=$puerto",'--user=root','--skip-column-names')
    $propia = $false
    for ($i=0; $i -lt 60; $i++) {
        if ($servidor.HasExited) { throw 'MySQL finalizó al iniciar la instancia desechable.' }
        $escucha = Get-NetTCPConnection -LocalPort $puerto -State Listen -ErrorAction SilentlyContinue | Select-Object -First 1
        $procesoMySQL = if ($escucha) { Get-CimInstance Win32_Process -Filter "ProcessId=$($escucha.OwningProcess)" }
        if ($procesoMySQL -and ($procesoMySQL.ProcessId -eq $servidor.Id -or $procesoMySQL.ParentProcessId -eq $servidor.Id)) {
            $rutaActiva = & $mysql @cliente -e 'SELECT @@datadir'
            if ($LASTEXITCODE -eq 0) {
                $propia = [IO.Path]::GetFullPath($rutaActiva).TrimEnd('\','/') -eq $temporal
                break
            }
        }
        Start-Sleep -Milliseconds 250
    }
    if (!$propia) { throw 'No se pudo verificar la identidad de la instancia desechable.' }
    foreach ($nombre in 'schema.sql','seed.sql','trazabilidad.sql','circuitos.sql','auditoria_parametros.sql') {
        Get-Content -Raw -Encoding utf8 (Join-Path $raiz "FSAE\$nombre") | & $mysql @cliente | Out-Null
        if ($LASTEXITCODE) { throw "Falló $nombre en la instancia de verificación." }
    }
    & $mysql @cliente -e "CREATE USER 'apex_incompleto'@'localhost'; GRANT SELECT ON fsae_db.monoplazas TO 'apex_incompleto'@'localhost';"
    if ($LASTEXITCODE) { throw 'Falló la preparación de la cuenta de permisos parciales.' }

    & $msbuild (Join-Path $raiz 'FSAE\FSAE.vcxproj') /p:Configuration=Debug /p:Platform=x64 /p:FSAEEntryPoint=../tests/Integracion.cpp "/p:OutDir=$Evidencia\bin\" "/p:IntDir=$Evidencia\obj\" /v:minimal
    if ($LASTEXITCODE) { throw 'Falló la compilación del verificador.' }
    foreach ($modo in 'sesion','100') {
        $log = Join-Path $Evidencia "verificacion-$modo.txt"
        $capturas = Join-Path $Evidencia "capturas-$modo"
        $argsApp = @(('"' + $log + '"'), ('"' + $capturas + '"'), $modo)
        $app = Start-Process (Join-Path $Evidencia 'bin\FSAE.exe') -ArgumentList $argsApp -WindowStyle Hidden -PassThru
        if (!$app.WaitForExit(90000)) {
            Stop-Process -Id $app.Id
            throw 'El verificador excedió 90 s.'
        }
        Get-Content -Encoding utf8 $log
        if ($app.ExitCode) { throw "El verificador terminó con código $($app.ExitCode)." }
    }
}
finally {
    if ($servidor -and !$servidor.HasExited) {
        if ($propia) {
            & (Join-Path $binMySQL 'mysqladmin.exe') @($cliente | Where-Object {$_ -ne '--skip-column-names'}) shutdown
            $null = $servidor.WaitForExit(5000)
        }
        if (!$servidor.HasExited) { Stop-Process -Id $servidor.Id; $servidor.WaitForExit() }
    }
    $esperado = Join-Path ([IO.Path]::GetFullPath($env:TEMP)) 'apex-verificacion-'
    if ($temporal.StartsWith($esperado,[StringComparison]::OrdinalIgnoreCase) -and (Test-Path -LiteralPath $temporal)) {
        Remove-Item -LiteralPath $temporal -Recurse -Force
    }
}
