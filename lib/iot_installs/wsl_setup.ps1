param(
    [string]$ConfigPath = "",
    [int]$OtaPort = 8266,
    [switch]$NoMirror,
    [switch]$NoFirewall,
    [switch]$DryRun,
    [string]$LogPath = ""
)

$ErrorActionPreference = "Stop"

$transcriptStarted = $false
if ($LogPath) {
    try {
        Start-Transcript -Path $LogPath -Force | Out-Null
        $transcriptStarted = $true
    } catch {
    }
}

try {
    $isWindowsOS = ($PSVersionTable.PSEdition -eq "Desktop") -or ($IsWindows -eq $true)

    if (-not $ConfigPath) {
        if ($env:USERPROFILE) {
            $ConfigPath = Join-Path $env:USERPROFILE ".wslconfig"
        } else {
            $ConfigPath = Join-Path $HOME ".wslconfig"
        }
    }

    function Test-Admin {
        try {
            $identity = [Security.Principal.WindowsIdentity]::GetCurrent()
            $principal = New-Object Security.Principal.WindowsPrincipal -ArgumentList $identity
            return $principal.IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)
        } catch {
            return $false
        }
    }

    function Set-IniValue {
        param([string]$Path, [string]$Section, [string]$Key, [string]$Value)
        $list = New-Object 'System.Collections.Generic.List[string]'
        if (Test-Path -LiteralPath $Path) {
            foreach ($line in @(Get-Content -LiteralPath $Path)) {
                $list.Add([string]$line)
            }
        }
        $sectionStart = -1
        for ($i = 0; $i -lt $list.Count; $i++) {
            if ($list[$i].Trim().ToLower() -eq ("[" + $Section.ToLower() + "]")) {
                $sectionStart = $i
                break
            }
        }
        if ($sectionStart -lt 0) {
            if ($list.Count -gt 0 -and $list[$list.Count - 1].Trim() -ne "") {
                $list.Add("")
            }
            $list.Add("[" + $Section + "]")
            $sectionStart = $list.Count - 1
        }
        $sectionEnd = $list.Count
        for ($i = $sectionStart + 1; $i -lt $list.Count; $i++) {
            if ($list[$i].Trim() -match '^\[.+\]$') {
                $sectionEnd = $i
                break
            }
        }
        $found = $false
        for ($i = $sectionStart + 1; $i -lt $sectionEnd; $i++) {
            if ($list[$i] -match ("^\s*" + [regex]::Escape($Key) + "\s*=")) {
                $list[$i] = "$Key=$Value"
                $found = $true
                break
            }
        }
        if (-not $found) {
            $list.Insert($sectionEnd, "$Key=$Value")
        }
        Set-Content -LiteralPath $Path -Value $list -Encoding ASCII
    }

    $mirrorApplied = $false

    if (-not $NoMirror) {
        $supported = $true
        if ($isWindowsOS) {
            $build = [System.Environment]::OSVersion.Version.Build
            if ($build -lt 22621) {
                Write-Host "Windows build $build is older than 22621 (Windows 11 22H2); mirrored networking is not supported. Leaving .wslconfig unchanged."
                $supported = $false
            }
        }
        if ($supported) {
            if ($DryRun) {
                Write-Host "[dry-run] would set [wsl2] networkingMode=mirrored and firewall=true in $ConfigPath"
            } else {
                if ((Test-Path -LiteralPath $ConfigPath) -and -not (Test-Path -LiteralPath ($ConfigPath + ".iotempower.bak"))) {
                    Copy-Item -LiteralPath $ConfigPath -Destination ($ConfigPath + ".iotempower.bak")
                }
                Set-IniValue -Path $ConfigPath -Section "wsl2" -Key "networkingMode" -Value "mirrored"
                Set-IniValue -Path $ConfigPath -Section "wsl2" -Key "firewall" -Value "true"
                Write-Host "Updated $ConfigPath : [wsl2] networkingMode=mirrored, firewall=true."
                $mirrorApplied = $true
            }
        }
    }

    if (-not $NoFirewall) {
        $ruleName = "IoTempower OTA"
        $hvName = "IoTempowerOta"
        $creator = '{40E0AC32-46A5-438A-A0B2-2B479E8F2E90}'

        if ($DryRun) {
            Write-Host "[dry-run] New-NetFirewallRule -DisplayName `"$ruleName`" -Profile Private -Direction Inbound -Protocol TCP -LocalPort $OtaPort -RemoteAddress LocalSubnet -Action Allow"
            Write-Host "[dry-run] New-NetFirewallHyperVRule -Name `"$hvName`" -DisplayName `"$ruleName`" -Direction Inbound -Profiles Private -VMCreatorId '$creator' -Protocol TCP -LocalPorts $OtaPort -Action Allow"
        } elseif (-not $isWindowsOS) {
            Write-Host "Firewall rules can only be configured on Windows; skipping."
        } elseif (-not (Test-Admin)) {
            throw "Firewall rules need an elevated PowerShell. Run iot wsl_setup from WSL (accept the UAC prompt) or use an Administrator PowerShell."
        } else {
            $fwExists = $false
            try {
                $fwExists = [bool](Get-NetFirewallRule -DisplayName $ruleName -ErrorAction SilentlyContinue)
            } catch {
            }
            if ($fwExists) {
                Write-Host "Windows Firewall rule '$ruleName' already exists."
            } else {
                New-NetFirewallRule -DisplayName $ruleName -Profile Private -Direction Inbound -Protocol TCP -LocalPort $OtaPort -RemoteAddress LocalSubnet -Action Allow | Out-Null
                Write-Host "Added Windows Firewall rule '$ruleName' (inbound TCP $OtaPort)."
            }

            if (Get-Command New-NetFirewallHyperVRule -ErrorAction SilentlyContinue) {
                $hvExists = $false
                try {
                    $hvExists = [bool](Get-NetFirewallHyperVRule -Name $hvName -ErrorAction SilentlyContinue)
                } catch {
                }
                if ($hvExists) {
                    Write-Host "WSL Hyper-V firewall rule '$hvName' already exists."
                } else {
                    try {
                        if (Get-Command Get-NetFirewallHyperVVMCreator -ErrorAction SilentlyContinue) {
                            $mc = Get-NetFirewallHyperVVMCreator -ErrorAction SilentlyContinue | Where-Object { $_.FriendlyName -like '*WSL*' } | Select-Object -First 1
                            if ($mc -and $mc.VMCreatorId) {
                                $creator = $mc.VMCreatorId
                            }
                        }
                    } catch {
                    }
                    New-NetFirewallHyperVRule -Name $hvName -DisplayName $ruleName -Direction Inbound -Profiles Private -VMCreatorId $creator -Protocol TCP -LocalPorts $OtaPort -Action Allow | Out-Null
                    Write-Host "Added WSL Hyper-V firewall rule '$hvName' (inbound TCP $OtaPort)."
                }
            } else {
                Write-Host "Hyper-V firewall cmdlets are not available; skipping the WSL rule (the Windows Firewall rule is usually enough)."
            }
        }
    }

    if ($mirrorApplied) {
        Write-Host ""
        Write-Host "Run 'wsl --shutdown' in Windows PowerShell, then reopen WSL to activate mirrored networking."
    }
    if (($mirrorApplied -or (-not $NoFirewall)) -and -not $DryRun) {
        Write-Host "Make sure your WiFi network profile is set to Private in Windows."
    }
} finally {
    if ($transcriptStarted) {
        try {
            Stop-Transcript | Out-Null
        } catch {
        }
    }
}
