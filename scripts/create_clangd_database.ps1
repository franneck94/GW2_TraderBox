<#
.SYNOPSIS
    Creates build/clangd/compile_commands.json for clangd, see .clangd.

.DESCRIPTION
    The generator of Visual Studio cannot write this file, so this configures a second folder with Ninja.
    Nothing is built in it. Run it again after adding files or changing CMakeLists.txt.
#>
$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
$vswhere = Join-Path ${env:ProgramFiles(x86)} "Microsoft Visual Studio\Installer\vswhere.exe"
$studio = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (-not $studio) { throw "Visual Studio with the C++ tools was not found." }

$arguments = @("-S", "`"$root`"", "-B", "`"$root\build\clangd`"", "-G", "Ninja", "-DCMAKE_BUILD_TYPE=Release", "-DCMAKE_EXPORT_COMPILE_COMMANDS=ON")
# use the libraries that the normal build already downloaded
foreach ($library in "imgui", "nlohmann_json") {
    $source = "$root\build\_deps\$library-src"
    if (Test-Path $source) {
        $arguments += "`"-DFETCHCONTENT_SOURCE_DIR_$($library.ToUpper())=$($source.Replace('\', '/'))`""
    }
}
$variables = Join-Path $studio "VC\Auxiliary\Build\vcvars64.bat"
cmd /c "`"$variables`" >nul && cmake $($arguments -join ' ')"
exit $LASTEXITCODE
