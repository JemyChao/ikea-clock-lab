# Wi-Fi Clock：完整時鐘 / Complete Clock

這是我做好的 XIAO ESP32 C6 時鐘程式。它會顯示時間，也能從手機設定鬧鐘、動畫、天氣和自己畫的圖案。先照[硬體教學](../tutorial/README.md)接管 LED 面板；若要使用原機按鍵與蜂鳴器，再接上教學中的選配線路。程式入口是 [`ikea_clock.ino`](ikea_clock/ikea_clock.ino)。

This is my complete XIAO ESP32 C6 clock firmware. It displays the time and lets you set alarms, animations, weather, and your own drawings from a phone. First, follow the [hardware guide](../tutorial/README.md) to take over the LED panel. Connect the optional button and buzzer wires if you want to use them. The program starts at [`ikea_clock.ino`](ikea_clock/ikea_clock.ino).

## 第一次連線 / First-time Wi-Fi setup

1. 上傳程式並開機後，我會用手機連線到 `IKEA-Clock-xxxxxx` 設定熱點，開啟 `http://192.168.4.1/`。<br>After uploading and powering on, I connect my phone to the `IKEA-Clock-xxxxxx` setup hotspot and open `http://192.168.4.1/`.
2. 在 **Wi-Fi** 頁選擇家中的 **2.4 GHz** 網路，輸入密碼並按「儲存並連線」。<br>On the **Wi-Fi** page, I select my **2.4 GHz** home network, enter its password, and tap 「儲存並連線」 (Save and connect).
3. 手機回到家用網路後，開啟 `http://ikea-pixel-clock.local/`。如果找不到，我會到路由器查看時鐘取得的 IP，再用該 IP 開啟。<br>Once my phone is back on the home network, I open `http://ikea-pixel-clock.local/`. If it does not resolve, I look up the clock's IP on the router and open that address instead.

連上網路後時鐘會校時。網頁的「設定 → 時間與顯示」也能調整時區、12／24 小時制、秒數、畫面方向與四階亮度，或按「立即網路校時」。斷電後重新開機需要再次校時；若沒有 Wi-Fi，可在同一頁使用手機／電腦時間。

The clock synchronizes its time after connecting. Under 「設定 → 時間與顯示」 (Settings → Time & display), I can adjust the time zone, 12/24-hour format, seconds, display orientation, and four brightness levels, or tap 「立即網路校時」 (Sync now). It needs to synchronize again after losing power. Without Wi-Fi, I can use my phone or computer time from the same page.

## 我平常怎麼操作 / Everyday controls

| 網頁位置 / Web page | 可以做的事 / What I can do |
|---|---|
| **時鐘 / Clock** | 切換自動輪播、聲音與睡眠，調整亮度，查看下一個鬧鐘。預設亮度是第 4 階。<br>Toggle auto rotation, sound, and sleep; adjust brightness and see the next alarm. Brightness defaults to level 4. |
| **動畫 / Animations** | 點圖案加入或移出輪播；點 ▷ 先試播。到「整點報時」可選報時圖案、時段和音效。<br>Tap a pattern to add or remove it from rotation, or ▷ to preview it. 「整點報時」 (Hourly chime) controls the chime pattern, hours, and sound. |
| **鬧鐘 / Alarms** | 設定兩組每日鬧鐘的時間、開關及音效，**每組都要按「儲存」**。響鈴時可停止或貪睡 9 分鐘。<br>Set the time, enabled state, and sound for two daily alarms. **Tap 「儲存」 (Save) for each alarm.** When an alarm rings, stop it or snooze for nine minutes. |
| **設定 → 天氣與位置 / Settings → Weather & location** | 選城市或輸入座標、開關天氣輪播，按「更新天氣」。這顯示的是戶外天氣資料。<br>Choose a city or enter coordinates, toggle weather in the rotation, and tap 「更新天氣」 (Refresh weather). These are outdoor weather data. |
| **設定 → 夜間模式 / Settings → Night mode** | 設定自動降低亮度的時段與夜間亮度。<br>Choose when the clock automatically dims and set its nighttime brightness. |
| **設定 → 硬體與測試 / Settings → Hardware & tests** | 使用顯示診斷、按鍵遙控和蜂鳴器測試，檢查接線後的功能。<br>Use the display diagnostics, button remote, and buzzer test to check the wiring. |

我也會從首頁進入「**畫個圖案**」，在 42×9 畫布選一個作品格、畫圖後按**儲存**；想加入自動輪播，再勾選輪播並儲存。「**傳一句話**」可把文字送到面板播放跑馬燈。一般開關與數值調整會自動儲存；鬧鐘和手繪作品要另外按儲存。

From the home page, I also open 「**畫個圖案**」 (Draw a pattern), choose one of the 42×9 drawing slots, draw, and tap **「儲存」 (Save)**. To include it in auto rotation, I check that option and save again. 「**傳一句話**」 (Send a message) plays scrolling text on the panel. Most switches and numeric settings save automatically; alarms and drawings need an explicit save.

## 實體按鍵 / Physical buttons

接好選配線路後，上方四鍵可控制**休眠、亮度、顯示模式、鬧鈴／鈴聲**；背面四鍵用於**鬧鐘、設定、加、減**。我建議先用網頁的「設定 → 硬體與測試」確認每個按鍵與蜂鳴器，再把外殼組回去。

With the optional wiring connected, the four top buttons control **sleep, brightness, display mode, and alarm/sound**. The four rear buttons control **alarm, settings, plus, and minus**. I recommend checking every button and the buzzer under 「設定 → 硬體與測試」 (Settings → Hardware & tests) before reassembling the case.

若要修改網路，到「設定 → Wi-Fi」重新選擇網路並儲存；更換後請用新的 `.local` 網址或 IP 開啟。系統頁可查看版本、IP，下載或匯入**顯示／動畫等設定**；備份**不含** Wi-Fi、接腳、手繪作品與鬧鐘。完整時鐘的網頁程式放在 [`web/`](web/)，與韌體一起收在本資料夾。

To change networks, select and save a new one under 「設定 → Wi-Fi」 (Settings → Wi-Fi), then reconnect using the new `.local` name or IP. The System page shows the version and IP and can export or import **display and animation settings**. That backup **does not include** Wi-Fi, pin assignments, drawings, or alarms. The clock's web app is in [`web/`](web/) alongside the firmware.
