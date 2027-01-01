# ============================================================
# SIL Kit SOME/IP Ethernet Simulation Launcher
# ============================================================

$ErrorActionPreference = "Stop"

# ============================================================
# 1. CONFIGURATION - EDIT THIS PATH
# ============================================================

# Directory containing SIL Kit DLLs and Registry executable
$SilKitBin = "C:\Users\BV\co-sim\sil-kit-install\bin"

# ============================================================
# 2. PROJECT PATHS
# ============================================================

$ProjectRoot = $PSScriptRoot

$BuildDir = Join-Path $ProjectRoot "Build\Debug"

$EngineExe = Join-Path $BuildDir "EngineEcu.exe"

$GatewayExe = Join-Path $BuildDir "GatewayECU.exe"

$NetworkSimulatorExe = Join-Path $BuildDir "EthernetNetworkSimulator.exe"

$RegistryExe = Join-Path $SilKitBin "sil-kit-registry.exe"

function Start-SimulationProcess
{
    param(
        [string]$ExePath,
        [string]$WorkingDirectory
    )

    $startInfo = New-Object System.Diagnostics.ProcessStartInfo

    $startInfo.FileName = $ExePath
    $startInfo.WorkingDirectory = $WorkingDirectory

    $startInfo.UseShellExecute = $false

    $process = New-Object System.Diagnostics.Process

    $process.StartInfo = $startInfo

    if (-not $process.Start())
    {
        throw "Failed to start process: $ExePath"
    }

    return $process
}
# ============================================================
# 3. VALIDATE PATHS
# ============================================================

Write-Host ""
Write-Host "==========================================" -ForegroundColor Cyan
Write-Host " SIL Kit SOME/IP Simulation"
Write-Host "==========================================" -ForegroundColor Cyan

$RequiredFiles = @(
    $EngineExe,
    $GatewayExe,
    $NetworkSimulatorExe,
    $RegistryExe
)

foreach ($File in $RequiredFiles)
{
    if (-not (Test-Path $File))
    {
        throw "Required file not found: $File"
    }
}

# ============================================================
# 4. CONFIGURE DLL SEARCH PATH
# ============================================================

Write-Host "[INFO] Configuring SIL Kit DLL path..." -ForegroundColor Yellow

$env:PATH = "$SilKitBin;$BuildDir;$env:PATH"

Write-Host "[OK] DLL path configured" -ForegroundColor Green

# ============================================================
# 5. PROCESS VARIABLES
# ============================================================

$RegistryProcess = $null
$GatewayProcess = $null
$EngineProcess = $null
$NetworkSimulatorProcess = $null

try
{
    # ========================================================
    # 6. START SIL KIT REGISTRY
    # ========================================================

    Write-Host ""
    Write-Host "[INFO] Starting SIL Kit Registry..." -ForegroundColor Yellow

    $RegistryProcess = Start-Process `
        -FilePath $RegistryExe `
        -WorkingDirectory $SilKitBin `
        -PassThru `
        -NoNewWindow

    Start-Sleep -Seconds 2

    if ($RegistryProcess.HasExited)
    {
        throw "SIL Kit Registry exited unexpectedly."
    }

    Write-Host "[OK] Registry started" -ForegroundColor Green

    # ========================================================
    # 7. START ETHERNET NETWORK SIMULATOR
    # ========================================================

    Write-Host "[INFO] Starting Ethernet network simulator..." -ForegroundColor Yellow

    $NetworkSimulatorProcess = Start-SimulationProcess `
        -ExePath $NetworkSimulatorExe `
        -WorkingDirectory $BuildDir

    Start-Sleep -Seconds 2

    if ($NetworkSimulatorProcess.HasExited)
    {
        throw "Ethernet network simulator exited unexpectedly"
    }

    Write-Host "[OK] Ethernet network simulator started" -ForegroundColor Green

    # ========================================================
    # 8. START GATEWAY ECU
    # ========================================================

    Write-Host "[INFO] Starting GatewayECU..."

$GatewayProcess = Start-SimulationProcess `
    -ExePath $GatewayExe `
    -WorkingDirectory $BuildDir

Start-Sleep -Seconds 2

if ($GatewayProcess.HasExited)
{
    throw "GatewayECU exited unexpectedly"
}

Write-Host "[OK] GatewayECU started"

    # ========================================================
    # 8. START ENGINE ECU
    # ========================================================

    Write-Host "[INFO] Starting EngineECU..."

$EngineProcess = Start-SimulationProcess `
    -ExePath $EngineExe `
    -WorkingDirectory $BuildDir

Write-Host "[OK] EngineECU started"

    # ========================================================
    # 9. WAIT FOR SIMULATION
    # ========================================================

    Write-Host ""
    Write-Host "==========================================" -ForegroundColor Cyan
    Write-Host " Simulation Running"
    Write-Host "==========================================" -ForegroundColor Cyan

   # ========================================================
# WAIT FOR ENGINE ECU
# ========================================================

# ========================================================
# WAIT FOR ENGINE ECU
# ========================================================

Write-Host "[INFO] Waiting for EngineECU..."

if (-not $EngineProcess.WaitForExit(30000))
{
    throw "EngineECU timed out"
}

$engineExitCode = $EngineProcess.ExitCode

Write-Host "[INFO] EngineECU exit code: $engineExitCode"


# ========================================================
# WAIT FOR GATEWAY ECU
# ========================================================

Write-Host "[INFO] Waiting for GatewayECU..."

if (-not $GatewayProcess.WaitForExit(30000))
{
    throw "GatewayECU timed out"
}

$gatewayExitCode = $GatewayProcess.ExitCode

Write-Host "[INFO] GatewayECU exit code: $gatewayExitCode"


# ========================================================
# VALIDATE RESULTS
# ========================================================

if ($engineExitCode -ne 0)
{
    throw "EngineECU failed with exit code $engineExitCode"
}

if ($gatewayExitCode -ne 0)
{
    throw "GatewayECU failed with exit code $gatewayExitCode"
}

Write-Host "[INFO] Ethernet network simulator validation is complete"

Write-Host ""
Write-Host "==========================================" -ForegroundColor Green
Write-Host " SIL KIT ETHERNET TEST PASSED"
Write-Host "==========================================" -ForegroundColor Green
}
catch
{
    Write-Host ""
    Write-Host "[ERROR] $($_.Exception.Message)" -ForegroundColor Red
}
finally
{
    # ========================================================
    # 10. CLEANUP
    # ========================================================

    Write-Host ""
    Write-Host "[INFO] Stopping simulation processes..." -ForegroundColor Yellow

    $Processes = @(
        $EngineProcess,
        $GatewayProcess,
        $NetworkSimulatorProcess,
        $RegistryProcess
    )

    foreach ($Process in $Processes)
    {
        if ($null -ne $Process)
        {
            if (-not $Process.HasExited)
            {
                Stop-Process `
                    -Id $Process.Id `
                    -Force `
                    -ErrorAction SilentlyContinue
            }
        }
    }

    Write-Host "[OK] Cleanup completed" -ForegroundColor Green
}