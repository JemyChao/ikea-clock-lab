# Basic Display：只接管面板 / Panel Only

如果你想用原機的 LED 面板顯示自己的圖案，我建議先照[硬體教學](../tutorial/README.md)接好 U1、U2、U4 的六條訊號線、共地與供電，再上傳 [`basic_display.ino`](basic_display/basic_display.ino)。這份程式不使用 Wi-Fi、時鐘、按鍵或蜂鳴器。

If you want to show your own patterns on the original LED panel, I recommend following the [hardware guide](../tutorial/README.md) to connect the six U1/U2/U4 signal wires, common ground, and power. Then upload [`basic_display.ino`](basic_display/basic_display.ino). This program does not use Wi-Fi, clock functions, buttons, or the buzzer.

上傳後，面板預設顯示邊框，亮度是四階中的**第 4 階**。你可以用 115200 baud 的序列監控輸入一個數字，快速測試面板：

After uploading, the panel shows a border at **level 4 of 4** brightness. Send one digit through a serial monitor at 115200 baud to test the panel:

| 輸入 / Input | 畫面 / Display |
|---|---|
| `0` | 清空 / Clear |
| `1` | 邊框 / Border |
| `2` | 箭頭 / Arrow |
| `3` | 逐點掃描 / Pixel-by-pixel scan |

想畫自己的內容，可以修改程式中的 `drawArrow()`，重新上傳後輸入 `2` 查看。若畫面上下顛倒，可把 `IkeaMatrix::rotate180` 改成 `false`。

To draw your own pattern, edit `drawArrow()`, upload again, and send `2` to view it. If the display is upside down, change `IkeaMatrix::rotate180` to `false`.

若你想要校時、天氣、鬧鐘和手機操作，可以改用[完整 Wi-Fi Clock](../Wi-Fi-Clock/README.md)。

For time synchronization, weather, alarms, and phone controls, use the [complete Wi-Fi Clock](../Wi-Fi-Clock/README.md) instead.
