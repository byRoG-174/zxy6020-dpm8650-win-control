cd "$env:USERPROFILE\Desktop\ZXY6005-Control"

@'
# Lab PSU Control (MingHe ZXY6005S/6020S & JUNTEK DPM86xx)

Lightweight, fast, standalone Windows desktop utility (pure Win32 API C++, ~150 KB, zero external dependencies) for controlling and monitoring **MingHe (ZXY6005S, ZXY6020S)** and **JUNTEK (DPM8605, DPM8624, DPM8650)** programmable DC power supplies over UART/COM port.

## Key Features
- **Dual Protocol Support:** Instant switching between **MingHe (`ZXY6005`)** and **JUNTEK (`DPM8650`)** protocols with device address selection (`A–Z` or `01–99`).
- **Auto COM-Port Discovery:** Automatically detects active serial ports from Windows Registry.
- **High-Contrast Dark UI:** Resizable, flicker-free interface with large color-coded readouts for Voltage (`V`), Current (`A`), Power (`W`), Capacity (`Ah`), Energy (`Wh`), Load Resistance (`Ohm`), and `CV / CC` mode.
- **Real-Time Charts & Session Stats:** Dual live charts for Voltage and Current with **Linear / Logarithmic (`Log10`)** scale toggle and session **`Min / Max`** peak tracking.
- **10 Traffic-Light Presets (`0–9`):** Color-coded vertical tabs (**Green** = active, **Yellow** = selected, **Red** = saved, **Gray** = empty) stored locally in `PSU_Control.ini`.
- **Automation & Safety:**
  - **Voltage Sweep (`U1 -> U2`):** Automated step voltage generator with configurable step size and dwell time.
  - **Programmable Timer (`From ... To`):** Delayed start and automatic shut-off timer.
  - **Software OPP (`Max W`):** Automatic output cutoff when power exceeds the user-defined limit, plus current offset calibration (`Adj I`).
- **CSV Data Logging:** One-click export to timestamped `.csv` files (`Time_ms;U_out;I_out;W_out;Ah_out;Wh_out;Mode`).

## How to Build
1. Install **Visual Studio** or **Visual Studio Build Tools** with the *Desktop development with C++* workload.
2. Ensure `main.cpp`, `resource.rc`, `app.ico`, and `build.bat` are in the same folder.
3. Run **`build.bat`** — it will automatically locate MSVC, compile resources, and produce a single standalone **`ZXY6005.exe`**.

## Quick Start
1. Select your power supply protocol (**`ZXY6005`** or **`DPM8650`**), **Port**, **Baud rate** (`9600` default), and **Address**.
2. Set your safety limits (**`Max U`**, **`Max I`**, **`Max W`**) and click **Connect**.
3. Adjust voltage/current via input boxes, sliders, presets, or **Voltage Sweep**, then click **START**.
'@ | Set-Content -Encoding UTF8 "README.md"

Write-Host "README.md успешно обновлен!" -ForegroundColor Green
