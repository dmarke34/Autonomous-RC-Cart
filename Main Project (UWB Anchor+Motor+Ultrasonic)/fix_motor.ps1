
$mainPath = "main.c"
$uartPath = "uart.c"

# Update uart.c
$uartContent = Get-Content $uartPath -Raw
# Fix UART1_Init for 16MHz (115200 baud)
# Existing: IBRD = 325, FBRD = 33
$uartContent = $uartContent -replace "UART1->IBRD = 325;", "UART1->IBRD = 8;"
$uartContent = $uartContent -replace "UART1->FBRD = 33;", "UART1->FBRD = 44;"
Set-Content -Path $uartPath -Value $uartContent -NoNewline

# Update main.c
$mainContent = Get-Content $mainPath -Raw

# 1. Enable 16MHz clock
$mainContent = $mainContent -replace "//Clock_Use16MHz\(\);", "Clock_Use16MHz();"

# 2. Fix UART0_init for 16MHz (9600 baud)
# Existing: IBRD = 325, FBRD = 33 (copied from UART1 logic in original code?) or check values
# From Read: UART0->IBRD = 325; UART0->FBRD = 33; (in main.c line 50-51)
$mainContent = $mainContent -replace "UART0->IBRD = 325;", "UART0->IBRD = 104;"
$mainContent = $mainContent -replace "UART0->FBRD = 33;", "UART0->FBRD = 11;"

# 3. Move HW_Init
# Remove the late call
$mainContent = $mainContent -replace "HW_Init\(\);", "// HW_Init(); // Moved up"
# Add the early call (before UART0_init)
# Finding "UART0_init();       // PC debug"
$mainContent = $mainContent -replace "UART0_init\(\);       // PC debug", "HW_Init();`r`n    UART0_init();       // PC debug"

# 4. Disable GPIOF LED usage in UWB loop
$mainContent = $mainContent -replace "GPIOF->DATA \^= GREEN_LED;", "// GPIOF->DATA ^= GREEN_LED;"
$mainContent = $mainContent -replace "GPIOF->DATA \^= RED_LED;", "// GPIOF->DATA ^= RED_LED;"

Set-Content -Path $mainPath -Value $mainContent -NoNewline

Write-Host "Patched files successfully."
