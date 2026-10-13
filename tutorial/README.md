# 硬體改造：接管 LED 面板 / Hardware: Taking Over the LED Panel

我使用 **XIAO ESP32 C6** 接管原機的 LED 面板。這裡照片上的 **D1、D2、D3、D5～D10 都是 XIAO ESP32 C6 的 D 腳名稱**。改造需要拆除小型 SMD 電阻、在細小焊盤焊線；拆焊與剪線前請先斷電。

I use a **XIAO ESP32 C6** to control the original LED panel. **D1, D2, D3, and D5–D10 in these photos refer to the XIAO ESP32 C6 pin labels.** This modification requires removing small SMD resistors and soldering to tiny pads. Disconnect power before desoldering or cutting wires.

![整板接線總覽 / Full-board wiring overview](images/01-panel-overview.png)

## LED 面板 / LED panel

我把 U1、U2、U4 旁各兩顆電阻拆掉，再將線焊到圖中圈出的**左側焊盤**：

I remove two resistors beside each of U1, U2, and U4, then solder the wires to the **left-hand pads circled in the photo**:

| 位置 / Location | 拆除電阻 / Remove | 接到 XIAO ESP32 C6 / Connect to XIAO ESP32 C6 |
|---|---|---|
| U4 DATA | R78 | D10 |
| U4 CLK | R77 | D9 |
| U2 DATA | R12 | D8 |
| U2 CLK | R4 | D7 |
| U1 CLK | R1 | D5 |
| U1 DATA | R37 | D6 |

![LED 訊號焊盤與 D44 / LED signal pads and D44](images/02-led-d44.png)

Image label translations: 「拆」= remove the resistor；「連接左側焊盤」= solder to the left-hand pad；D44 label = replace the original diode with a 1N5408 and match its polarity.

我遇過面板一直閃爍：當時驅動晶片約以 **4.6V** 供電，而 XIAO ESP32 C6 的控制訊號是 **3.3V**。我將 D44 原二極體換成 **1N5408**，讓驅動晶片供電約降到 **4.3V**；我的面板因此不再閃爍，沒有另外加訊號電位轉換。

My panel used to flicker continuously. The driver chips were supplied at about **4.6V**, while the XIAO ESP32 C6 control signals are **3.3V**. I replaced the original D44 diode with a **1N5408**, bringing the driver supply to about **4.3V**. This stopped the flicker on my panel without an additional signal-level converter.

![我換上 1N5408 後的實裝照片 / My installed 1N5408](images/d44-1n5408-installed.jpg)

如果你只想顯示圖案，接好六條 LED 訊號線和共地後，就可以使用 [Basic Display](../Basic-Display/README.md)；按鍵與蜂鳴器不用接。**原板的 5V 請接到 XIAO ESP32 C6 的 5V，不要接到 3V3。**

If you only want to display patterns, connect the six LED signal lines and a common ground, then use [Basic Display](../Basic-Display/README.md). You do not need the buttons or buzzer. **Connect the original board's 5V to the XIAO ESP32 C6 5V pin, not its 3V3 pin.**

## 選配：按鍵與蜂鳴器 / Optional: Buttons and buzzer

若要使用完整的 [Wi-Fi Clock](../Wi-Fi-Clock/README.md)，我還會接管上方 **TOP-KEY** 的休眠、燈光調節、模式、鬧鈴／鈴聲四鍵，以及背面 **POWER** 的鬧鐘、設定、加、減四鍵。每組四鍵共用一條按鍵訊號線。

For the complete [Wi-Fi Clock](../Wi-Fi-Clock/README.md), I also connect the top **TOP-KEY** buttons (sleep, brightness, mode, and alarm/sound) and the rear **POWER** buttons (alarm, settings, plus, and minus). Each group of four buttons shares one signal wire.

![按鍵與蜂鳴器的線色及剪線位置 / Button and buzzer wire colors and cut points](images/03-buttons-buzzer.png)

Image label translations: 「按鍵」= buttons；「蜂鳴器」= buzzer；「剪」= cut；「保留」= leave connected. The wire colors and destinations are translated in the table below.

圖上的紅 X 是要**剪斷原線**的位置。我把按鍵或蜂鳴器那一側的線頭延長到 XIAO ESP32 C6；原控制器側的斷線分別絕緣，沒有打 X 的線保留。

The red X marks where I **cut the original wires**. I extend the button- or buzzer-side ends to the XIAO ESP32 C6, insulate the cut ends on the original-controller side, and leave wires without an X in place.

| 位置 / Location | 剪斷後接到 XIAO ESP32 C6 / After cutting, connect to XIAO ESP32 C6 | 保留 / Keep |
|---|---|---|
| TOP-KEY | 黑線 / Black 3.3V → 3V3；紅線 / Red Button2 → D2 | 白線 / White GND |
| POWER | 黑線 / Black Button1 → D1；藍線 / Blue 3.3V → 3V3 | 白線、紅線 / White and red GND |
| BUZ | 紅線 / Red BUZ+ → D3；白線 / White BUZ− → GND | 黃線、藍線、黑線 / Yellow, blue, and black |

## 組回外殼前 / Before reassembling the case

我建議先上傳選好的程式，確認三個 LED 區域都能發亮；也可以用 Basic Display 的逐點掃描檢查每顆 LED。若有接按鍵與蜂鳴器，再逐一試按、試聲音。確認後整理電線並組回外殼。

I recommend uploading your chosen program before reassembly. Check that all three LED sections light up; Basic Display's pixel-by-pixel scan can check each LED. If you connected the buttons and buzzer, test each one. Once everything works, tidy the wires and reassemble the case.

![組回外殼前的亮燈照片 / LEDs lit before reassembly](images/panel-lit-before-assembly.jpg)
