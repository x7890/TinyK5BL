# UV-K5/K6工具函数(PowerShell版) - by x7890

### 编解码部分
function Measure-CRC16([byte[]] $data) {
    # 计算CRC16
    $crc = 0x0000
    $poly = 0x1021
    foreach ($byte in $data) {
        $crc = $crc -bxor ([uint16]$byte -shl 8)
        for ($i = 0; $i -lt 8; $i++) {
            if ($crc -band 0x8000) {
                $crc = ($crc -shl 1) -bxor $poly
            } else {
                $crc = $crc -shl 1
            }
        }
    }
    $crc = $crc -band 0xFFFF
    [uint16]$crc
}

function Convert-Firmware([byte[]] $data) {
    # 固件XOR编解码
    $key = @(
        0x47, 0x22, 0xC0, 0x52, 0x5D, 0x57, 0x48, 0x94, 0xB1, 0x60, 0x60, 0xDB, 0x6F, 0xE3, 0x4C, 0x7C,
        0xD8, 0x4A, 0xD6, 0x8B, 0x30, 0xEC, 0x25, 0xE0, 0x4C, 0xD9, 0x00, 0x7F, 0xBF, 0xE3, 0x54, 0x05,
        0xE9, 0x3A, 0x97, 0x6B, 0xB0, 0x6E, 0x0C, 0xFB, 0xB1, 0x1A, 0xE2, 0xC9, 0xC1, 0x56, 0x47, 0xE9,
        0xBA, 0xF1, 0x42, 0xB6, 0x67, 0x5F, 0x0F, 0x96, 0xF7, 0xC9, 0x3C, 0x84, 0x1B, 0x26, 0xE1, 0x4E,
        0x3B, 0x6F, 0x66, 0xE6, 0xA0, 0x6A, 0xB0, 0xBF, 0xC6, 0xA5, 0x70, 0x3A, 0xBA, 0x18, 0x9E, 0x27,
        0x1A, 0x53, 0x5B, 0x71, 0xB1, 0x94, 0x1E, 0x18, 0xF2, 0xD6, 0x81, 0x02, 0x22, 0xFD, 0x5A, 0x28,
        0x91, 0xDB, 0xBA, 0x5D, 0x64, 0xC6, 0xFE, 0x86, 0x83, 0x9C, 0x50, 0x1C, 0x73, 0x03, 0x11, 0xD6,
        0xAF, 0x30, 0xF4, 0x2C, 0x77, 0xB2, 0x7D, 0xBB, 0x3F, 0x29, 0x28, 0x57, 0x22, 0xD6, 0x92, 0x8B
    )
    $ret = [byte[]]::new($data.Length)
    for ($i = 0; $i -lt $data.Length; $i++) {
        $ret[$i] = $data[$i] -bxor $key[$i % $key.Length]
    }
    $ret
}
function Convert-Uart([byte[]] $data) {
    # UART数据XOR编解码
    $key = @(0x16, 0x6c, 0x14, 0xe6, 0x2e, 0x91, 0x0d, 0x40,
             0x21, 0x35, 0xd5, 0x40, 0x13, 0x03, 0xe9, 0x80)
    $ret = [byte[]]::new($data.Length)
    for ($i = 0; $i -lt $data.Length; $i++) {
        $ret[$i] = $data[$i] -bxor $key[$i % $key.Length]
    }
    $ret
}

function Protect-Firmware([byte[]] $raw, [string] $version, [bool] $reserveVersion = $false) {
    $verdata = ([Text.Encoding]::ASCII.GetBytes("*OEFW-$version") + [byte[]]::new(16))[0..15]
    if ($raw.Length -lt 0x2000) {
        $raw += [byte[]]::new(0x2000 - $raw.Length) # 固件至少需要0x2000字节(8KB)
    }
    $packed = Convert-Firmware ($raw[0..0x1FFF] + $verdata + $raw[0x2000..($raw.Length-1)])
    if ($reserveVersion) {
        for ($i = 0; $i -lt 4*7; $i++) {
            $packed[4*4+$i] = $raw[4*4+$i] # 保持HardFault后的4*7字节不变，便于直接看到版本号
        }
    }
    $packed + [BitConverter]::GetBytes((Measure-CRC16 $packed))
}
function Unprotect-Firmware([byte[]] $raw) {
    $raw = Convert-Firmware $raw[0..($raw.Length-2-1)]
    $raw[0..(0x2000-1)] + $raw[0x2010..($raw.Length-1)]
}


### 基础通信部分
function New-Port([string] $name) {
    $port = New-Object IO.Ports.SerialPort $name, 38400, None, 8, One
    $port.ReadTimeout = 2000
    $port.Open()
    $port
}
function Send-Payload([IO.Ports.SerialPort] $port, [uint16] $cmd, [byte[]] $data) {
    $payload = [BitConverter]::GetBytes($cmd)
    $payload += [BitConverter]::GetBytes([uint16]($data.Length)) # 包含dummy timestamp
    $payload += $data
    $payload += [BitConverter]::GetBytes((Measure-CRC16 $payload))
    # $payload | Format-Hex | Write-Host

    $send = @(0xAB, 0xCD)
    $send += [BitConverter]::GetBytes([uint16]($payload.Length - 2))
    $send += Convert-Uart $payload
    $send += @(0xDC, 0xBA)
    # $send | Format-Hex | Write-Host

    $null = $port.Write([byte[]]$send, 0, $send.Length)
}
function Get-Payload([IO.Ports.SerialPort] $port) {
    $buf = [byte[]]::new(512)
    while ($true) {
        # Start-Sleep 0.01
        $null = $port.read($buf, 0, 1)
        if ($buf[0] -eq 0xAB) {
            $null = $port.Read($buf, 0, 1)
            if ($buf[0] -eq 0xCD) {
                $null = $port.read($buf, 0, 2)
                $len = [BitConverter]::ToInt16($buf, 0)
                $total = 0
                while ($total -lt $len+2+2) {
                    # Start-Sleep 0.01
                    $total += $port.read($buf, $total, $len+2+2 - $total)
                }
                $data = Convert-Uart $buf[0..($len+2-1)]
                
                # $null = $port.read($buf, 0, 512)
                # $buf | Format-Hex | Write-Host
                # Write-Host

                return $data[0..($data.Length-2-1)] # 去除末尾CRC(2B)
                # return $data[4..($data.Length-2-1)] # 去除命令(2B)、长度(2B)和末尾CRC(2B)
            } else {
                Write-Host Err-Inner：$($buf[0] | Format-Hex)
            }
        } else {
            Write-Host Err-Outer：$($buf[0] | Format-Hex)
        }
    }
}


### 高级通信部分
$dummy = @(0x9F, 0x4C, 0x55, 0x64)
function Get-Version([IO.Ports.SerialPort] $port) {
    Send-Payload $port 0x0514 $dummy
    $recv = Get-Payload($port)
    while (($recv[0] -ne 0x15) -or ($recv[1] -ne 0x05)) {
        # 等待回复0x0515，跳过之前的0x0518
        Write-Host "Skipping Response:"
        $recv | Format-Hex | Write-Host
        $recv = Get-Payload($port)
    }
    $recv = $recv | Select-Object -Skip 4
    ([Text.Encoding]::Default.GetString($recv) -split '\0')[0]
}
function Send-Reboot([IO.Ports.SerialPort] $port) {
    Send-Payload $port 0x05DD $dummy
}
function Send-Version([IO.Ports.SerialPort] $port, [string] $version) {
    # 用于刷写FLASH之前与BootLoader握手，停止发送0x0518命令
    [uint16] $len = 16
    $send = [Text.Encoding]::ASCII.GetBytes($version) + [byte[]]::new($len)
    $send = $send[0..($len-1)]
    Send-Payload $port 0x0530 $send
}
function Read-EEPROM([IO.Ports.SerialPort] $port, [uint32] $address, [uint16] $len) {
    if ($address -le 65535) {
    # if ($false) {
        $send = [BitConverter]::GetBytes([uint16] $address)
        $send += [BitConverter]::GetBytes($len) + $dummy
        Send-Payload $port 0x051B $send
    } else {
        $send = [BitConverter]::GetBytes([uint16] ($address -shr 16))
        $send += [BitConverter]::GetBytes($len) + $dummy
        $send += @(($address -band 0xFF), ($address -shr 8 -band 0xFF)) # LOSEHU大容量版本读EEPROM命令
        Send-Payload $port 0x052B $send
    }
    $recv = Get-Payload($port)
    while (($recv[0] -ne 0x1C) -or ($recv[1] -ne 0x05)) {
        # 等待回复0x051C，跳过之前的0x0518
        Write-Host "Skipping Response"
        # $recv | Format-Hex | Write-Host
        $recv = Get-Payload($port)
    }
    # $recv | Format-Hex | Write-Host
    $recv | Select-Object -Skip (4+4)
}
function Write-EEPROM([IO.Ports.SerialPort] $port, [uint32] $address, [byte[]] $data, [uint16] $len = 0) {
    if ($len -eq 0) { $len = $data.Length }
    if ($data.Length -lt $len) { $data += [byte[]]::new($len - $data.Length) }
    if ($address -le 65535) {
    # if ($false) {
        $send = [BitConverter]::GetBytes([uint16] $address)
        $send += [BitConverter]::GetBytes($len) + $dummy
        $send += $data
        Send-Payload $port 0x051D $send
    } else {
        $len += 2
        $send = [BitConverter]::GetBytes([uint16] ($address -shr 16))
        $send += [BitConverter]::GetBytes($len) + $dummy
        $send += @(($address -band 0xFF), ($address -shr 8 -band 0xFF)) # LOSEHU大容量版本写EEPROM命令
        $send += $data
        Send-Payload $port 0x0538 $send
    }
    $recv = Get-Payload($port)
    while (($recv[0] -ne 0x1E) -or ($recv[1] -ne 0x05)) {
        # 等待回复0x051E，跳过之前的0x0518
        Write-Host "Skipping Response"
        # $recv | Format-Hex | Write-Host
        $recv = Get-Payload($port)
    }
}
function Read-FLASH([IO.Ports.SerialPort] $port, [uint32] $address, [uint32] $len) {
    # address, len应为256的倍数
    $data = @()
    for ($i = 0; $i -lt $len; $i += 256) {
        $send = [BitConverter]::GetBytes($address+$i)
        $send += [BitConverter]::GetBytes(256) + $dummy
        Send-Payload $port 0x051A $send
        $recv = Get-Payload($port)
        while (($recv[0] -ne 0x19) -or ($recv[1] -ne 0x05)) {
            # 等待回复0x0519，跳过之前的0x0518
            Write-Host "Skipping Response"
            # $recv | Format-Hex | Write-Host
            $recv = Get-Payload($port)
        }
        $data += ($recv | Select-Object -Skip 4)
    }
    $data
}
function Write-FLASH([IO.Ports.SerialPort] $port, [uint32] $address, [byte[]] $data, [bool] $doEvents = $false) {
    # address应为256的倍数
    [uint32] $len = $data.Length
    $data += [byte[]]::new(256) # 数据凑齐256的倍数
    for ($i = 0; $i -lt $len; $i += 256) {
        $send = $dummy
        $send += [BitConverter]::GetBytes([uint16] [Math]::Floor(($address+$i)/256)) # 本次起始地址，注意0x0519命令的地址均为半扇区号
        $send += [BitConverter]::GetBytes([uint16] [Math]::Ceiling(($address+$len)/256)) # 全部写入的终止地址，最大为240(60KB)
        $send += [BitConverter]::GetBytes([uint32] 256)
        $send += $data[$i..($i+255)]
        Send-Payload $port 0x0519 $send
        $recv = Get-Payload($port)
        while (($recv[0] -ne 0x1A) -or ($recv[1] -ne 0x05)) {
            # 等待回复0x051A，跳过之前的0x0518
            # Write-Progress "Preparing" "Waiting response"
            Write-Host "Skipping Response"
            # $recv | Format-Hex | Write-Host
            $recv = Get-Payload($port)
        }
        # Write-Progress "Flashing $i/$len" "Response: $($recv | Format-Hex)"
        Write-Host "Flashing $i/$len" ($recv | Format-Hex)
        if ($doEvents) { [Windows.Forms.Application]::DoEvents() }
    }
    Write-Host "Flashed: address=$address, len=$len"
    # $data[0..($data.Length-256-1)]
}


Export-ModuleMember -Function *
