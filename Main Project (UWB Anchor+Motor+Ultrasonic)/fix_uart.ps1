
$uartPath = "uart.c"
$uartContent = Get-Content $uartPath -Raw

# Switch back to 9600 baud logic
# Replace the 115200 comments and values with 9600 ones
$uartContent = $uartContent -replace "// UART1 @ 115200, 16 MHz", "// UART1 @ 9600, 16 MHz"
$uartContent = $uartContent -replace "UART1->IBRD = 8;", "UART1->IBRD = 104;"
$uartContent = $uartContent -replace "UART1->FBRD = 44;", "UART1->FBRD = 11;"

Set-Content -Path $uartPath -Value $uartContent -NoNewline
Write-Host "Patched uart.c to 9600 baud."
