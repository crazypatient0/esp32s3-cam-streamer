$proc = Get-Process | Where-Object { $_.MainWindowTitle -match 'COM40' }
if ($proc) {
    $proc | Format-Table Name, Id, Description
} else {
    echo 'No process with COM40 in title'
}

# Also check what's using the port
$connections = netstat -ano | Select-String 'COM40'
echo "Netstat COM40:"
$connections