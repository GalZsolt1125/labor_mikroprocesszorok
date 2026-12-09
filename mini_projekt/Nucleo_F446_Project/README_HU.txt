NUCLEO-F446ZE – 3 laboros projekt

Tartalom:
1. PWM: TIM3_CH1, PA6 – szervó 0° / 90°
2. I2C2: PF0 (SDA), PF1 (SCL) – SSD1306 128x64 OLED
3. UART3: PD8 (TX), PD9 (RX), 115200 baud – soros adatküldés laptopra
Kapcsoló: PC7 és GND között; a bemenet belső felhúzást használ.

BEKÖTÉS
- Szervó jel: PA6
- Szervó táp: külső 5 V, megfelelő áramterhelhetőséggel
- Szervó GND: közösítendő az STM32 GND-vel
- OLED GND: GND
- OLED VCC: 3.3 V
- OLED SDA: PF0
- OLED SCL: PF1
- Kapcsoló: PC7 és GND közé

USB/UART
A program USART3-at használ: PD8=TX, PD9=RX, 115200 8N1.
Ha a Nucleo ST-LINK virtuális COM-portja USART3-ra van kötve és a szükséges
forraszhidak engedélyezettek, elegendő az ST-LINK USB-kábelt csatlakoztatni.
Ellenkező esetben külső USB-UART átalakítóval köthető össze:
STM32 PD8 (TX) -> adapter RX; STM32 PD9 (RX) -> adapter TX; GND -> GND.
Az adapter logikai szintje 3.3 V legyen.

MEGJEGYZÉSEK
- A soros adatküldés 500 ms-onként történik CSV formátumban.
- A UART-ot közvetlen USART regiszterkezelés inicializálja, ezért a projektbe
  nem kell HAL UART modult vagy új HAL UART forrásfájlokat felvenni.
- Az OLED a projektben meglévő SSD1306 meghajtót használja.
- Szervót ne táplálj az STM32 3.3 V kimenetéről.

IMPORTÁLÁS STM32CubeIDE-BE
1. Csomagold ki a ZIP-et.
2. File > Import > Existing Projects into Workspace.
3. Válaszd ki a kicsomagolt Nucleo_F446_Project mappát.
4. Finish, majd Project > Clean és Build Project.

A projektet a kapott forrás alapján módosítottam. Ebben a környezetben az
STM32 arm-none-eabi fordító nem állt rendelkezésre, ezért a hardveres fordítást
és futtatást nem tudtam ténylegesen ellenőrizni.
