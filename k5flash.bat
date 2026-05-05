# &cls&title 旧版芯片K5/K6多系统工具 by x7890&type %0|PowerShell -ExecutionPolicy Bypass -Command "-"||pause&goto :eof
Import-Module .\k5utils.psm1 -Force
Add-Type -AssemblyName System.Windows.Forms

$frm = [Windows.Forms.Form]@{ Text = '旧版芯片K5/K6多系统工具(DP32G030) - by x7890'; StartPosition = 'CenterScreen'; AutoSize = $true }
$layout = [Windows.Forms.FlowLayoutPanel]@{ Dock = 'Fill'; FlowDirection = 'TopDown'; AutoSize = $true }
    $coms = [Windows.Forms.FlowLayoutPanel]@{ FlowDirection = 'LeftToRight'; AutoSize = $true }
        $port = [Windows.Forms.ComboBox]@{ DropDownStyle = 'DropDownList' }
            $port.Items.AddRange([IO.Ports.SerialPort]::GetPortNames())
            if ($port.Items.Count) { $port.SelectedIndex = 0 }
            $port.Add_DropDown({
                $port.Items.Clear()
                $null = $port.Items.AddRange([IO.Ports.SerialPort]::GetPortNames())
                if ($port.Items.Count) { $port.SelectedIndex = 0 }
            })
        $coms.Controls.Add($port)
        $btnFlash  = [Windows.Forms.Button]@{ Text = '选择固件, 烧录到FLASH/在RAM中运行'; AutoSize = $true }
        $coms.Controls.Add($btnFlash)
    $layout.Controls.Add($coms)

    $eeprom_group = [Windows.Forms.GroupBox]@{ Text = 'EEPROM操作(需先选择下列槽位)'; AutoSize = $true }
    $eeprom = [Windows.Forms.FlowLayoutPanel]@{ FlowDirection = 'TopDown'; AutoSize = $true; Dock = 'Fill' }
        $locs = [Windows.Forms.TableLayoutPanel]@{ ColumnCount = 3; RowCount = 5; AutoSize = $true }
            $texts = @(
                '#1: 0x44000, 60KB大固件(加密)', '#2: 0x53000, 60KB大固件(加密)', '#3: 0x62000, 60KB大固件(加密)',
                '#1: 0x44000, 60KB大固件', '#2: 0x53000, 60KB大固件', '#3: 0x62000, 60KB大固件',
                '#4: 0x71000, 60KB大固件(加密)', '#5: 0x20000, 60KB大固件(加密)', '#6: 0x2F000, 60KB大固件(加密)',
                '#4: 0x71000, 60KB大固件', '#5: 0x20000, 60KB大固件', '#6: 0x2F000, 60KB大固件',
                '#7: 0x3E000, 8KB小固件', '#8: 0x40000, 8KB小固件', '#9: 0x42000, 8KB小固件')
            for ($i = 0; $i -lt $texts.Count; $i++) {
                $r = [Windows.Forms.RadioButton]@{ Text = $texts[$i]; AutoSize = $true }
                # if ($i -eq 0) { $r.Checked = $true }
                $locs.Controls.Add($r, $i % 4, [Math]::Floor($i / 4))
                $texts[$i] = $r
            }
        $eeprom.Controls.Add($locs)
        $eeprom.Controls.Add([Windows.Forms.Label]@{ Text = '#5, #6, #7需要扩容到至少2Mbit; #1, #2, #3, #4, #8, #9需要扩容到至少4Mbit'; AutoSize = $true })
        $eeprom.Controls.Add([Windows.Forms.Label]@{ Text = '#5, #6与LOSEHU中文输入法不兼容; #6, #7与LOSEHU-SI4732不兼容; #8, #9与LOSEHU多系统引导不兼容'; AutoSize = $true })
        $btns = [Windows.Forms.FlowLayoutPanel]@{ FlowDirection = 'LeftToRight'; AutoSize = $true }
            $btnWrite = [Windows.Forms.Button]@{ Text = '选择固件并写入槽位'; AutoSize = $true }
            $btns.Controls.Add($btnWrite)
            $btnRead  = [Windows.Forms.Button]@{ Text = '读取槽位并保存固件'; AutoSize = $true }
            $btns.Controls.Add($btnRead)
        $eeprom.Controls.Add($btns)
    $eeprom_group.Controls.Add($eeprom)
    $layout.Controls.Add($eeprom_group)
$frm.Controls.Add($layout)


$btnFlash.Add_Click({
    $ofd = [Windows.Forms.OpenFileDialog]@{ Filter = 'bin固件|*.bin' }
    if ($ofd.ShowDialog() -eq 'OK') {
        $data = [IO.File]::ReadAllBytes($ofd.FileName)
        $addr = 0x00000
        if (($data[0] -eq 0) -and ($data[1] -eq 0) -and ($data[2] -eq 0) -and ($data[3] -eq 0)) {
            # 小固件
            $addr += 256 * 256 # x7890写RAM协议
            Write-Host '未加密RAM小固件'
        } else {
            if ($data[6] -ne 0x00) { 
                $data = Unprotect-Firmware $data 
                Write-Host '解密大固件完毕'
            } else {
                Write-Host '未加密大固件'
            }
        }
        try {
            $serial = New-Port $port.Text
            Write-Host Sending-Version
            Send-Version $serial '*OEFW-NONE' # 如果在BootLoader模式，则终止0x0518握手命令
            Start-Sleep 1
            # Write-Host Getting-Version
            # Get-Version $serial # 对泉盛官方BootLoader无效
            Write-FLASH $serial $addr $data $true
            Write-Host
            [Windows.Forms.MessageBox]::Show('完成')
        } catch {
            [Windows.Forms.MessageBox]::Show($_.Exception.Message)
        } finally {
            $serial.Close()
        }
    }
})


# 实测LOSEHU等固件每次写入EEPROM的字节数不支持256，需改为128，代价是写入速度会减慢
# $step = 256
$step = 128

$btnWrite.Add_Click({
    $text = ($locs.Controls | Where-Object { $_.Checked }).Text
    if ($text -eq $null) {
        [Windows.Forms.MessageBox]::Show('未选择槽位')
        return
    }
    if ($text.EndsWith('(加密)')) {
        $ofd = [Windows.Forms.OpenFileDialog]@{ Filter = 'packed bin固件(加密)|*.bin' }
    } else {
        $ofd = [Windows.Forms.OpenFileDialog]@{ Filter = 'bin固件(未加密)|*.bin' }
    }
    if ($ofd.ShowDialog() -eq 'OK') {
        $data = [IO.File]::ReadAllBytes($ofd.FileName)
        # if ($text.EndsWith('(加密)')) {
        #     $data = Unprotect-Firmware $data
        # }
        if ($data[6] -ne 0x00) { 
            $data = Unprotect-Firmware $data 
            Write-Host '解密大固件完毕'
        }
        $addr = [uint32]$text.Substring(4, 7)
        $len = $data.Length
        $data += [byte[]]::new(256) # 数据凑齐256的倍数
        try {
            $serial = New-Port $port.Text
            Write-Host Sending-Version
            Send-Version $serial '*OEFW-NONE' # 如果在BootLoader模式，则终止0x0518握手命令
            Start-Sleep 1
            Write-Host Getting-Version
            Get-Version $serial
            for ($i = 0; $i -lt $len; $i += $step) {
                Write-Host "Writing $($i+$step)/$len"
                Write-EEPROM $serial ($addr+$i) $data[$i..($i+$step-1)] $step
                [Windows.Forms.Application]::DoEvents()
            }
            Write-Host
            [Windows.Forms.MessageBox]::Show('完成')
        } catch {
            [Windows.Forms.MessageBox]::Show($_.Exception.Message)
        } finally {
            $serial.Close()
        }
    }
})

$btnRead.Add_Click({
    $text = ($locs.Controls | Where-Object { $_.Checked }).Text
    if ($text -eq $null) {
        [Windows.Forms.MessageBox]::Show('未选择槽位')
        return
    }
    $addr = [uint32]$text.Substring(4, 7)
    if ($text.Contains('大')) {
        $len = 1024*60
    } else {
        $len = 1024*8
    }
    try {
        $serial = New-Port $port.Text
        Write-Host Sending-Version
        Send-Version $serial '*OEFW-NONE' # 如果在BootLoader模式，则终止0x0518握手命令
        Start-Sleep 1
        Write-Host Getting-Version
        Get-Version $serial
        $data = @()
        for ($i = 0; $i -lt $len; $i += $step) { # LOSEHU固件不支持256B读取
            Write-Host "Reading $($i+$step)/$len"
            $data += (Read-EEPROM $serial ($addr+$i) $step)
            [Windows.Forms.Application]::DoEvents()
        }
        $data = [byte[]] $data
        Write-Host
        if ($text.EndsWith('(加密)')) {
            $data = (Protect-Firmware $data 'NONE')
            $sfd = [Windows.Forms.SaveFileDialog]@{ Filter = 'packed bin固件(加密)|*.bin' }
        } else {
            $sfd = [Windows.Forms.SaveFileDialog]@{ Filter = 'bin固件(未加密)|*.bin' }
        }
        if ($sfd.ShowDialog() -eq 'OK') {
            [IO.File]::WriteAllBytes($sfd.FileName, $data)
            [Windows.Forms.MessageBox]::Show('已保存: ' + $sfd.FileName)
        }
    } catch {
        [Windows.Forms.MessageBox]::Show($_.Exception.Message)
    } finally {
        $serial.Close()
    }
})


$null = $frm.ShowDialog()
