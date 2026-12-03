#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>
#include <commctrl.h>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <cmath>
#include <ctime>
#include <vector>
#include <string>
#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "advapi32.lib")
#pragma comment(linker,"\"/manifestdependency:type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")
const COLORREF COL_BG_MAIN = RGB(24, 27, 32);
const COLORREF COL_BG_CARD = RGB(34, 38, 46);
const COLORREF COL_BG_INPUT = RGB(45, 50, 60);
const COLORREF COL_BORDER = RGB(62, 69, 82);
const COLORREF COL_TEXT_MAIN = RGB(242, 245, 250);
const COLORREF COL_TEXT_DIM = RGB(165, 174, 190);
const COLORREF COL_VOLT = RGB(255, 195, 25);
const COLORREF COL_CURR = RGB(0, 215, 255);
const COLORREF COL_POWR = RGB(210, 130, 255);
const COLORREF COL_ENER = RGB(75, 235, 140);
const COLORREF COL_GREEN_BTN = RGB(34, 165, 85);
const COLORREF COL_RED_BTN = RGB(215, 58, 65);
const COLORREF COL_YELLOW_BTN = RGB(240, 195, 35);
const COLORREF COL_BLUE_BTN = RGB(45, 125, 225);
enum {
ID_BTN_CONNECT = 101, ID_BTN_ONOFF, ID_COMBO_PROTO, ID_COMBO_PORT, ID_COMBO_BAUD, ID_COMBO_ADDR,
ID_EDIT_MAXU, ID_EDIT_MAXI, ID_EDIT_ADJI, ID_EDIT_MAXW, ID_EDIT_USET, ID_EDIT_ISET,
ID_TRACK_U, ID_TRACK_I, ID_BTN_LOGMODE, ID_BTN_CSVLOG, ID_TAB_0 = 200,
ID_PRE_USET = 220, ID_PRE_ISET, ID_BTN_PRESET, ID_BTN_PRESAVE, ID_BTN_RESET_AH,
ID_EDIT_TMR_FROM, ID_EDIT_TMR_TO, ID_BTN_TMR_START,
ID_EDIT_SWP_U1, ID_EDIT_SWP_U2, ID_EDIT_SWP_STEP, ID_EDIT_SWP_DT, ID_BTN_SWP_START,
ID_TIMER_POLL = 301
};
enum ProtocolType { PROTO_ZXY = 0, PROTO_DPM = 1 };
struct PresetData { double uSet, iSet; bool loaded; };
HINSTANCE hInst;
HWND hMainWnd, hBtnConnect, hBtnOnOff, hBtnLogMode, hBtnCsvLog;
HWND hLblProto, hComboProto, hLblPort, hComboPort, hLblBaud, hComboBaud, hLblAddr, hComboAddr, hLblModel, hLblFW;
HWND hLblMaxU, hEditMaxU, hLblMaxI, hEditMaxI, hLblAdjI, hEditAdjI, hLblMaxW, hEditMaxW;
HWND hLblAh, hLblUSet, hLblISet, hEditU, hEditI, hTrackU, hTrackI;
HWND hLblWOut, hLblUOut, hLblIOut;
HWND hTabs[10], hLblPreU, hPreUSet, hLblPreI, hPreISet, hBtnPreSet, hBtnPreSave, hBtnResetAh;
HWND hLblTmrFrom, hEditTmrFrom, hLblTmrTo, hEditTmrTo, hBtnTmrStart;
HWND hLblSwpU, hEditSwpU1, hEditSwpU2, hLblSwpStep, hEditSwpStep, hEditSwpDt, hBtnSwpStart;
HFONT hFontNorm, hFontBold, hFontBig, hFontMed, hFontSmall;
HBRUSH hBrMain, hBrCard, hBrInput, hBrInfoBk;
bool isConnected = false, outputOn = false, isCV = true, isLogScale = false, isCsvLogging = false;
FILE* fCsv = NULL;
DWORD lastPollTick = 0;
int curProto = PROTO_ZXY, dpmAddr = 1;
char zxyAddr = 'A';
HANDLE hSerial = INVALID_HANDLE_VALUE;
int maxU = 60, maxI = 5, adjustI = 0, maxW = 300;
double actU = 0.0, actI = 0.0, actW = 0.0, actAh = 0.0, actWh = 0.0, curSetU = 0.0, curSetI = 0.0;
double minU = 9999.0, peakU = 0.0, minI = 9999.0, peakI = 0.0;
bool hasStats = false;
char modelStr[32] = "---", fwStr[32] = "---";
const int MAX_HIST = 200;
std::vector<double> histU(MAX_HIST, 0.0), histI(MAX_HIST, 0.0);
int pollStep = 0, activeTab = 0, appliedPreset = -1;
PresetData presets[10];
bool timerRunning = false;
int tmrFromSec = 0, tmrToSec = 60;
DWORD tmrStartTick = 0;
char tmrStatus[64] = "Timer: Stopped";
bool sweepRunning = false;
double swpStartU = 5.0, swpEndU = 24.0, swpStepU = 1.0, swpCurU = 5.0;
int swpDtSec = 2;
DWORD swpLastStepTick = 0;
char swpStatus[64] = "Sweep: Ready";
std::string GetAppDir() {
char path[MAX_PATH];
GetModuleFileNameA(NULL, path, MAX_PATH);
char* slash = strrchr(path, '\\');
if (slash) *(slash + 1) = 0;
return std::string(path);
}
std::string GetIniPath() { return GetAppDir() + "PSU_Control.ini"; }
void PopulateComPorts(const char* savedPort) {
SendMessageA(hComboPort, CB_RESETCONTENT, 0, 0);
HKEY hKey;
bool foundSaved = false;
if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, "HARDWARE\\DEVICEMAP\\SERIALCOMM", 0, KEY_READ, &hKey) == ERROR_SUCCESS) {
char valName[128], data[64];
DWORD idx = 0, valLen, dataLen, type;
while (true) {
valLen = sizeof(valName); dataLen = sizeof(data);
if (RegEnumValueA(hKey, idx++, valName, &valLen, NULL, &type, (LPBYTE)data, &dataLen) != ERROR_SUCCESS) break;
if (type == REG_SZ) {
SendMessageA(hComboPort, CB_ADDSTRING, 0, (LPARAM)data);
if (_stricmp(data, savedPort) == 0) foundSaved = true;
}
}
RegCloseKey(hKey);
}
if (!foundSaved && strlen(savedPort) > 0) SendMessageA(hComboPort, CB_ADDSTRING, 0, (LPARAM)savedPort);
SetWindowTextA(hComboPort, savedPort);
}
void PopulateAddressCombo() {
SendMessageA(hComboAddr, CB_RESETCONTENT, 0, 0);
if (curProto == PROTO_ZXY) {
for (int i = 0; i < 26; i++) { char a[4]; sprintf(a, "%c", 'A' + i); SendMessageA(hComboAddr, CB_ADDSTRING, 0, (LPARAM)a); }
SendMessageA(hComboAddr, CB_SETCURSEL, (zxyAddr >= 'A' && zxyAddr <= 'Z') ? (zxyAddr - 'A') : 0, 0);
} else {
for (int i = 1; i <= 99; i++) { char a[8]; sprintf(a, "%02d", i); SendMessageA(hComboAddr, CB_ADDSTRING, 0, (LPARAM)a); }
SendMessageA(hComboAddr, CB_SETCURSEL, (dpmAddr >= 1 && dpmAddr <= 99) ? (dpmAddr - 1) : 0, 0);
}
}
void ToggleCsvLog(bool enable) {
if (enable && !isCsvLogging) {
time_t now = time(NULL); struct tm* t = localtime(&now); char fname[128];
sprintf(fname, "%slog_%04d%02d%02d_%02d%02d%02d.csv", GetAppDir().c_str(), t->tm_year + 1900, t->tm_mon + 1, t->tm_mday, t->tm_hour, t->tm_min, t->tm_sec);
fCsv = fopen(fname, "w");
if (fCsv) { fprintf(fCsv, "Time_ms;U_out(V);I_out(A);W_out(W);Ah_out(Ah);Wh_out(Wh);Mode\n"); isCsvLogging = true; SetWindowTextA(hBtnCsvLog, "CSV Log: ON"); }
} else if (!enable && isCsvLogging) {
if (fCsv) { fclose(fCsv); fCsv = NULL; }
isCsvLogging = false; SetWindowTextA(hBtnCsvLog, "CSV Log: OFF");
}
InvalidateRect(hBtnCsvLog, NULL, TRUE);
}
void LoadSettings() {
std::string ini = GetIniPath(); char port[32], addr[8], buf[64];
curProto = GetPrivateProfileIntA("Main", "Protocol", PROTO_ZXY, ini.c_str());
if (curProto != PROTO_ZXY && curProto != PROTO_DPM) curProto = PROTO_ZXY;
SendMessageA(hComboProto, CB_SETCURSEL, curProto, 0);
GetPrivateProfileStringA("Main", "ComPort", "COM1", port, 32, ini.c_str());
PopulateComPorts(port);
int baud = GetPrivateProfileIntA("Main", "BaudRate", 9600, ini.c_str());
const int bauds[] = { 2400, 4800, 9600, 19200, 38400, 115200 }; int idx = 2;
for (int i = 0; i < 6; i++) if (bauds[i] == baud) idx = i;
SendMessageA(hComboBaud, CB_SETCURSEL, idx, 0);
GetPrivateProfileStringA("Main", "ZxyAddr", "A", addr, 8, ini.c_str());
zxyAddr = (addr[0] >= 'A' && addr[0] <= 'Z') ? addr[0] : 'A';
dpmAddr = GetPrivateProfileIntA("Main", "DpmAddr", 1, ini.c_str());
PopulateAddressCombo();
maxU = GetPrivateProfileIntA("Main", "MaxU", 60, ini.c_str()); maxI = GetPrivateProfileIntA("Main", "MaxI", 5, ini.c_str());
adjustI = GetPrivateProfileIntA("Main", "AdjustI", 0, ini.c_str()); maxW = GetPrivateProfileIntA("Main", "MaxW", 300, ini.c_str());
sprintf(buf, "%d", maxU); SetWindowTextA(hEditMaxU, buf); sprintf(buf, "%d", maxI); SetWindowTextA(hEditMaxI, buf);
sprintf(buf, "%d", adjustI); SetWindowTextA(hEditAdjI, buf); sprintf(buf, "%d", maxW); SetWindowTextA(hEditMaxW, buf);
for (int i = 0; i < 10; i++) {
char sec[16]; sprintf(sec, "Preset%d", i);
presets[i].loaded = GetPrivateProfileIntA(sec, "Saved", 0, ini.c_str()) != 0;
GetPrivateProfileStringA(sec, "U", "5.00", buf, 32, ini.c_str()); presets[i].uSet = atof(buf);
GetPrivateProfileStringA(sec, "I", "1.000", buf, 32, ini.c_str()); presets[i].iSet = atof(buf);
}
}
void SaveMainSettings() {
std::string ini = GetIniPath(); char buf[32];
sprintf(buf, "%d", curProto); WritePrivateProfileStringA("Main", "Protocol", buf, ini.c_str());
GetWindowTextA(hComboPort, buf, 32); WritePrivateProfileStringA("Main", "ComPort", buf, ini.c_str());
GetWindowTextA(hComboBaud, buf, 32); WritePrivateProfileStringA("Main", "BaudRate", buf, ini.c_str());
sprintf(buf, "%c", zxyAddr); WritePrivateProfileStringA("Main", "ZxyAddr", buf, ini.c_str());
sprintf(buf, "%d", dpmAddr); WritePrivateProfileStringA("Main", "DpmAddr", buf, ini.c_str());
sprintf(buf, "%d", maxU); WritePrivateProfileStringA("Main", "MaxU", buf, ini.c_str());
sprintf(buf, "%d", maxI); WritePrivateProfileStringA("Main", "MaxI", buf, ini.c_str());
sprintf(buf, "%d", adjustI); WritePrivateProfileStringA("Main", "AdjustI", buf, ini.c_str());
sprintf(buf, "%d", maxW); WritePrivateProfileStringA("Main", "MaxW", buf, ini.c_str());
}
std::string SendCommand(const std::string& cmd, bool expectReply) {
if (!isConnected || hSerial == INVALID_HANDLE_VALUE) return "";
DWORD written = 0; WriteFile(hSerial, cmd.c_str(), (DWORD)cmd.size(), &written, NULL);
if (!expectReply) return "";
std::string resp; char ch; DWORD readBytes = 0;
char startChar = (curProto == PROTO_ZXY) ? zxyAddr : ':';
DWORD start = GetTickCount();
while (GetTickCount() - start < 240) {
if (ReadFile(hSerial, &ch, 1, &readBytes, NULL) && readBytes > 0) {
if (ch == '\r') continue;
if (ch == startChar) resp = ch;
else if (!resp.empty()) { if (ch == '\n') return resp; resp += ch; }
}
}
return resp;
}
void UpdateStatsAndLog() {
if (outputOn) {
if (!hasStats) { minU = peakU = actU; minI = peakI = actI; hasStats = true; }
else {
if (actU < minU) minU = actU; if (actU > peakU) peakU = actU;
if (actI < minI) minI = actI; if (actI > peakI) peakI = actI;
}
}
DWORD now = GetTickCount();
if (lastPollTick > 0 && outputOn) {
double dtHours = (now - lastPollTick) / 3600000.0;
actWh += actW * dtHours;
if (curProto == PROTO_DPM) actAh += actI * dtHours;
}
lastPollTick = now;
if (isCsvLogging && fCsv) fprintf(fCsv, "%lu;%.2f;%.3f;%.2f;%.3f;%.3f;%s\n", (unsigned long)now, actU, actI, actW, actAh, actWh, isCV ? "CV" : "CC");
if (outputOn && maxW > 0 && actW > (double)maxW) {
char cmd[32]; outputOn = false; sweepRunning = false;
SetWindowTextA(hBtnSwpStart, "Sweep Start"); strcpy(swpStatus, "Sweep: OPP Stop");
if (curProto == PROTO_ZXY) sprintf(cmd, "%cso0\n", zxyAddr); else sprintf(cmd, ":%02dw12=0\n", dpmAddr);
SendCommand(cmd, false); SetWindowTextA(hBtnOnOff, "START"); InvalidateRect(hBtnOnOff, NULL, TRUE);
MessageBoxA(hMainWnd, "Max Power (Max W) limit exceeded! Output turned OFF.", "OPP Protection", MB_ICONWARNING);
}
}
void SetOutputState(bool on) {
if (!isConnected) return;
char cmd[32]; outputOn = on;
if (curProto == PROTO_ZXY) sprintf(cmd, "%cso%c\n", zxyAddr, outputOn ? '1' : '0');
else sprintf(cmd, ":%02dw12=%c\n", dpmAddr, outputOn ? '1' : '0');
SendCommand(cmd, false); SetWindowTextA(hBtnOnOff, outputOn ? "STOP" : "START"); InvalidateRect(hBtnOnOff, NULL, TRUE);
}
void ParseZxyReply(const std::string& res, char queryType) {
if (res.size() < 2 || res[0] != zxyAddr) return;
if (queryType == 'a') strncpy(modelStr, res.substr(1).c_str(), 31);
else if (queryType == 'v') strncpy(fwStr, res.substr(1).c_str(), 31);
else if (res.rfind(std::string(1, zxyAddr) + "ru", 0) == 0 && res.size() >= 8) {
actU = atoi(res.substr(3, 5).c_str()) / 100.0; actW = actU * actI;
histU.erase(histU.begin()); histU.push_back(actU);
} else if (res.rfind(std::string(1, zxyAddr) + "ri", 0) == 0 && res.size() >= 7) {
actI = atoi(res.substr(3, 4).c_str()) / 1000.0; actW = actU * actI;
histI.erase(histI.begin()); histI.push_back(actI); UpdateStatsAndLog();
} else if (res.rfind(std::string(1, zxyAddr) + "ro", 0) == 0 && res.size() >= 4) {
outputOn = (res[3] == '1'); SetWindowTextA(hBtnOnOff, outputOn ? "STOP" : "START"); InvalidateRect(hBtnOnOff, NULL, TRUE);
} else if (res.rfind(std::string(1, zxyAddr) + "rc", 0) == 0 && res.size() >= 4) isCV = (res[3] == '1');
else if (res.rfind(std::string(1, zxyAddr) + "ra", 0) == 0 && res.size() >= 9) actAh = atoi(res.substr(3, 6).c_str()) / 1000.0;
}
void ParseDpmReply(const std::string& res) {
char prefix[16]; sprintf(prefix, ":%02dr00=", dpmAddr);
if (res.rfind(prefix, 0) != 0 || res.size() <= 10) return;
std::string data = res.substr(7); std::vector<std::string> parts; size_t start = 0, pos = 0;
while ((pos = data.find(',', start)) != std::string::npos) { parts.push_back(data.substr(start, pos - start)); start = pos + 1; }
parts.push_back(data.substr(start));
if (parts.size() >= 3) {
actU = atoi(parts[0].c_str()) / 100.0; actI = atoi(parts[1].c_str()) / 1000.0; actW = actU * actI;
histU.erase(histU.begin()); histU.push_back(actU); histI.erase(histI.begin()); histI.push_back(actI);
bool newOut = (atoi(parts[2].c_str()) == 1);
if (newOut != outputOn) { outputOn = newOut; SetWindowTextA(hBtnOnOff, outputOn ? "STOP" : "START"); InvalidateRect(hBtnOnOff, NULL, TRUE); }
}
if (parts.size() >= 4) isCV = (atoi(parts[3].c_str()) == 0);
if (parts.size() >= 6 && !sweepRunning && GetFocus() != hEditU && GetFocus() != hEditI) {
double devSetU = atoi(parts[4].c_str()) / 100.0, devSetI = atoi(parts[5].c_str()) / 1000.0;
if (fabs(devSetU - curSetU) > 0.005) { curSetU = devSetU; char b[16]; sprintf(b, "%5.2f", curSetU); SetWindowTextA(hEditU, b); SendMessageA(hTrackU, TBM_SETPOS, TRUE, (LPARAM)(curSetU * 100)); }
if (fabs(devSetI - curSetI) > 0.0005) { curSetI = devSetI; char b[16]; sprintf(b, "%5.3f", curSetI); SetWindowTextA(hEditI, b); SendMessageA(hTrackI, TBM_SETPOS, TRUE, (LPARAM)(curSetI * 1000)); }
}
UpdateStatsAndLog();
}
void ShowPresetTab(int idx) {
activeTab = idx; char buf[32];
sprintf(buf, "%.2f", presets[idx].uSet); SetWindowTextA(hPreUSet, buf);
sprintf(buf, "%.3f", presets[idx].iSet); SetWindowTextA(hPreISet, buf);
EnableWindow(hBtnPreSet, isConnected); InvalidateRect(hBtnPreSet, NULL, TRUE);
for (int i = 0; i < 10; i++) InvalidateRect(hTabs[i], NULL, TRUE);
}
void SavePresetTab(int idx) {
if (idx < 0 || idx > 9) return;
char buf[32], sec[16];
GetWindowTextA(hPreUSet, buf, 32); presets[idx].uSet = atof(buf);
GetWindowTextA(hPreISet, buf, 32); presets[idx].iSet = atof(buf);
presets[idx].loaded = true;
std::string ini = GetIniPath(); sprintf(sec, "Preset%d", idx);
WritePrivateProfileStringA(sec, "Saved", "1", ini.c_str());
sprintf(buf, "%.2f", presets[idx].uSet); WritePrivateProfileStringA(sec, "U", buf, ini.c_str());
sprintf(buf, "%.3f", presets[idx].iSet); WritePrivateProfileStringA(sec, "I", buf, ini.c_str());
ShowPresetTab(idx);
}
void SendUIValues(double uVal, double iVal) {
if (uVal < 0) uVal = 0; if (uVal > maxU) uVal = maxU;
if (iVal < 0) iVal = 0; if (iVal > maxI) iVal = maxI;
curSetU = uVal; curSetI = iVal;
char buf[32], cmd[32];
sprintf(buf, "%5.2f", curSetU); SetWindowTextA(hEditU, buf);
sprintf(buf, "%5.3f", curSetI); SetWindowTextA(hEditI, buf);
SendMessageA(hTrackU, TBM_SETPOS, TRUE, (LPARAM)(curSetU * 100));
SendMessageA(hTrackI, TBM_SETPOS, TRUE, (LPARAM)(curSetI * 1000));
if (!isConnected) return;
int rawU = (int)(curSetU * 100.0 + 0.5), rawI = (int)(curSetI * 1000.0 + 0.5) - adjustI;
if (rawI < 0) rawI = 0;
if (curProto == PROTO_ZXY) {
sprintf(cmd, "%csu%05d\n", zxyAddr, rawU); SendCommand(cmd, false); Sleep(25);
sprintf(cmd, "%csi%04d\n", zxyAddr, rawI); SendCommand(cmd, false);
} else {
sprintf(cmd, ":%02dw10=%04d\n", dpmAddr, rawU); SendCommand(cmd, false); Sleep(25);
sprintf(cmd, ":%02dw11=%04d\n", dpmAddr, rawI); SendCommand(cmd, false);
}
}
void ToggleConnect() {
if (isConnected) {
KillTimer(hMainWnd, ID_TIMER_POLL); ToggleCsvLog(false);
timerRunning = false; SetWindowTextA(hBtnTmrStart, "Timer Start"); strcpy(tmrStatus, "Timer: Stopped");
sweepRunning = false; SetWindowTextA(hBtnSwpStart, "Sweep Start"); strcpy(swpStatus, "Sweep: Ready");
SetOutputState(false); CloseHandle(hSerial); hSerial = INVALID_HANDLE_VALUE;
isConnected = false; appliedPreset = -1; hasStats = false; strcpy(modelStr, "---"); strcpy(fwStr, "---");
SetWindowTextA(hBtnConnect, "Connect"); SetWindowTextA(hBtnOnOff, "START");
EnableWindow(hBtnOnOff, FALSE); EnableWindow(hEditU, FALSE); EnableWindow(hEditI, FALSE);
EnableWindow(hTrackU, FALSE); EnableWindow(hTrackI, FALSE); EnableWindow(hComboProto, TRUE);
EnableWindow(hComboPort, TRUE); EnableWindow(hComboBaud, TRUE); EnableWindow(hComboAddr, TRUE);
EnableWindow(hEditMaxU, TRUE); EnableWindow(hEditMaxI, TRUE); EnableWindow(hEditAdjI, TRUE); EnableWindow(hEditMaxW, TRUE);
EnableWindow(hBtnPreSet, FALSE); EnableWindow(hBtnResetAh, FALSE); EnableWindow(hBtnTmrStart, FALSE); EnableWindow(hBtnSwpStart, FALSE);
ShowPresetTab(activeTab); InvalidateRect(hMainWnd, NULL, TRUE); return;
}
char buf[32], portPath[64], baudStr[16];
GetWindowTextA(hEditMaxU, buf, 32); maxU = atoi(buf); if (maxU < 5) maxU = 60;
GetWindowTextA(hEditMaxI, buf, 32); maxI = atoi(buf); if (maxI < 1) maxI = 5;
GetWindowTextA(hEditAdjI, buf, 32); adjustI = atoi(buf);
GetWindowTextA(hEditMaxW, buf, 32); maxW = atoi(buf); if (maxW < 1) maxW = 300;
curProto = (int)SendMessageA(hComboProto, CB_GETCURSEL, 0, 0);
int addrIdx = (int)SendMessageA(hComboAddr, CB_GETCURSEL, 0, 0);
if (curProto == PROTO_ZXY) zxyAddr = (addrIdx >= 0 && addrIdx < 26) ? ('A' + addrIdx) : 'A';
else dpmAddr = (addrIdx >= 0 && addrIdx < 99) ? (addrIdx + 1) : 1;
SendMessageA(hTrackU, TBM_SETRANGE, TRUE, MAKELONG(0, maxU * 100)); SendMessageA(hTrackU, TBM_SETTICFREQ, 100, 0);
SendMessageA(hTrackI, TBM_SETRANGE, TRUE, MAKELONG(0, maxI * 1000)); SendMessageA(hTrackI, TBM_SETTICFREQ, 500, 0);
GetWindowTextA(hComboPort, buf, 32); GetWindowTextA(hComboBaud, baudStr, 16); int baud = atoi(baudStr);
sprintf(portPath, "\\\\.\\%s", buf);
hSerial = CreateFileA(portPath, GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, NULL);
if (hSerial == INVALID_HANDLE_VALUE) { MessageBoxA(hMainWnd, "Cannot open COM port!", "Error", MB_ICONERROR); return; }
DCB dcb = { sizeof(DCB) }; GetCommState(hSerial, &dcb);
dcb.BaudRate = baud; dcb.ByteSize = 8; dcb.Parity = NOPARITY; dcb.StopBits = ONESTOPBIT; SetCommState(hSerial, &dcb);
COMMTIMEOUTS to = { 5, 5, 10, 5, 10 }; SetCommTimeouts(hSerial, &to);
SaveMainSettings(); isConnected = true; hasStats = false; lastPollTick = GetTickCount();
SetWindowTextA(hBtnConnect, "Disconnect"); EnableWindow(hBtnOnOff, TRUE);
EnableWindow(hEditU, TRUE); EnableWindow(hEditI, TRUE); EnableWindow(hTrackU, TRUE); EnableWindow(hTrackI, TRUE);
EnableWindow(hComboProto, FALSE); EnableWindow(hComboPort, FALSE); EnableWindow(hComboBaud, FALSE); EnableWindow(hComboAddr, FALSE);
EnableWindow(hEditMaxU, FALSE); EnableWindow(hEditMaxI, FALSE); EnableWindow(hEditAdjI, FALSE); EnableWindow(hEditMaxW, FALSE);
EnableWindow(hBtnPreSet, TRUE); EnableWindow(hBtnResetAh, TRUE); EnableWindow(hBtnTmrStart, TRUE); EnableWindow(hBtnSwpStart, TRUE);
char cmd[32];
if (curProto == PROTO_ZXY) {
sprintf(cmd, "%ca\n", zxyAddr); ParseZxyReply(SendCommand(cmd, true), 'a');
sprintf(cmd, "%cv\n", zxyAddr); ParseZxyReply(SendCommand(cmd, true), 'v');
} else {
strcpy(modelStr, "DPM86xx"); strcpy(fwStr, "ASCII");
sprintf(cmd, ":%02dr00=0\n", dpmAddr); ParseDpmReply(SendCommand(cmd, true));
}
SetOutputState(false); SetTimer(hMainWnd, ID_TIMER_POLL, (curProto == PROTO_ZXY) ? 120 : 250, NULL); InvalidateRect(hMainWnd, NULL, TRUE);
}
void LayoutControls(int w, int h) {
if (w < 1100) w = 1100; if (h < 580) h = 580;
int rightPanelW = 264, leftColW = 178, workW = w - leftColW - rightPanelW - 24, colW = (workW - 24) / 3;
int x1 = leftColW + 12, x2 = x1 + colW + 12, x3 = x2 + colW + 12, rightX = w - rightPanelW;
MoveWindow(hBtnConnect, 12, 12, 158, 38, TRUE);
MoveWindow(hLblProto, 12, 60, 56, 24, TRUE); MoveWindow(hComboProto, 70, 58, 100, 26, TRUE);
MoveWindow(hLblPort, 12, 92, 56, 24, TRUE); MoveWindow(hComboPort, 70, 90, 100, 26, TRUE);
MoveWindow(hLblBaud, 12, 124, 56, 24, TRUE); MoveWindow(hComboBaud, 70, 122, 100, 26, TRUE);
MoveWindow(hLblAddr, 12, 156, 56, 24, TRUE); MoveWindow(hComboAddr, 70, 154, 100, 26, TRUE);
MoveWindow(hLblModel, 12, 190, 56, 24, TRUE); MoveWindow(hLblFW, 12, 220, 56, 24, TRUE);
MoveWindow(hLblMaxU, 12, 254, 66, 24, TRUE); MoveWindow(hEditMaxU, 80, 252, 90, 26, TRUE);
MoveWindow(hLblMaxI, 12, 286, 66, 24, TRUE); MoveWindow(hEditMaxI, 80, 284, 90, 26, TRUE);
MoveWindow(hLblAdjI, 12, 318, 66, 24, TRUE); MoveWindow(hEditAdjI, 80, 316, 90, 26, TRUE);
MoveWindow(hLblMaxW, 12, 350, 66, 24, TRUE); MoveWindow(hEditMaxW, 80, 348, 90, 26, TRUE);
MoveWindow(hBtnLogMode, 12, 386, 158, 32, TRUE); MoveWindow(hBtnCsvLog, 12, 424, 158, 32, TRUE);
MoveWindow(hBtnOnOff, 12, h - 62, 158, 50, TRUE);
MoveWindow(hLblAh, x1, 12, colW, 24, TRUE); MoveWindow(hLblUSet, x2, 12, colW, 24, TRUE); MoveWindow(hLblISet, x3, 12, colW, 24, TRUE);
MoveWindow(hEditU, x2, 38, colW, 78, TRUE); MoveWindow(hEditI, x3, 38, colW, 78, TRUE);
MoveWindow(hTrackU, x2, 120, colW, 30, TRUE); MoveWindow(hTrackI, x3, 120, colW, 30, TRUE);
MoveWindow(hLblWOut, x1, 158, colW, 24, TRUE); MoveWindow(hLblUOut, x2, 158, colW, 24, TRUE); MoveWindow(hLblIOut, x3, 158, colW, 24, TRUE);
for (int i = 0; i < 10; i++) MoveWindow(hTabs[i], rightX, 14 + i * 38, 38, 34, TRUE);
int px = rightX + 46;
MoveWindow(hLblPreU, px, 22, 62, 24, TRUE); MoveWindow(hPreUSet, px + 66, 20, 124, 26, TRUE);
MoveWindow(hLblPreI, px, 54, 62, 24, TRUE); MoveWindow(hPreISet, px + 66, 52, 124, 26, TRUE);
MoveWindow(hBtnPreSet, px, 86, 92, 32, TRUE); MoveWindow(hBtnPreSave, px + 98, 86, 92, 32, TRUE);
MoveWindow(hBtnResetAh, px, 124, 190, 32, TRUE);
MoveWindow(hLblTmrFrom, px, 174, 96, 24, TRUE); MoveWindow(hEditTmrFrom, px + 102, 172, 88, 26, TRUE);
MoveWindow(hLblTmrTo, px, 204, 96, 24, TRUE); MoveWindow(hEditTmrTo, px + 102, 202, 88, 26, TRUE);
MoveWindow(hBtnTmrStart, px, 234, 190, 32, TRUE);
MoveWindow(hLblSwpU, px, 310, 74, 24, TRUE); MoveWindow(hEditSwpU1, px + 76, 308, 54, 26, TRUE); MoveWindow(hEditSwpU2, px + 136, 308, 54, 26, TRUE);
MoveWindow(hLblSwpStep, px, 342, 74, 24, TRUE); MoveWindow(hEditSwpStep, px + 76, 340, 54, 26, TRUE); MoveWindow(hEditSwpDt, px + 136, 340, 54, 26, TRUE);
MoveWindow(hBtnSwpStart, px, 374, 190, 32, TRUE);
}
void DrawModernCard(HDC hdc, int x, int y, int w, int h, COLORREF bg, COLORREF borderCol, int radius = 8) {
HBRUSH br = CreateSolidBrush(bg); HPEN pen = CreatePen(PS_SOLID, 1, borderCol);
HBRUSH oldBr = (HBRUSH)SelectObject(hdc, br); HPEN oldPen = (HPEN)SelectObject(hdc, pen);
RoundRect(hdc, x, y, x + w, y + h, radius, radius);
SelectObject(hdc, oldBr); SelectObject(hdc, oldPen); DeleteObject(br); DeleteObject(pen);
}
void DrawValueBox(HDC hdc, int x, int y, int w, int h, const char* text, COLORREF bg, COLORREF fg, HFONT font, UINT align, COLORREF accentBar = 0) {
DrawModernCard(hdc, x, y, w, h, bg, COL_BORDER, 8);
if (accentBar != 0) { RECT rBar = { x + 2, y + 6, x + 6, y + h - 6 }; HBRUSH brBar = CreateSolidBrush(accentBar); FillRect(hdc, &rBar, brBar); DeleteObject(brBar); }
SetBkMode(hdc, TRANSPARENT); SetTextColor(hdc, fg); SelectObject(hdc, font);
RECT rt = { x + 12, y + 2, x + w - 10, y + h - 2 }; DrawTextA(hdc, text, -1, &rt, align | DT_VCENTER | DT_SINGLELINE);
}
void DrawChartBox(HDC hdc, int x, int y, int w, int h, const std::vector<double>& data, double maxVal, COLORREF lineCol, const char* title, const char* statsStr) {
DrawModernCard(hdc, x, y, w, h, COL_BG_CARD, COL_BORDER, 8);
HPEN gridPen = CreatePen(PS_DOT, 1, RGB(52, 58, 70)); HPEN oldPen = (HPEN)SelectObject(hdc, gridPen);
for (int g = 1; g <= 3; g++) { int gy = y + ((h - 26) * g) / 4; MoveToEx(hdc, x + 6, gy, NULL); LineTo(hdc, x + w - 6, gy); }
SelectObject(hdc, oldPen); DeleteObject(gridPen);
SetBkMode(hdc, TRANSPARENT); SetTextColor(hdc, COL_TEXT_DIM); SelectObject(hdc, hFontSmall);
TextOutA(hdc, x + 10, y + 6, title, (int)strlen(title));
SetTextColor(hdc, lineCol); TextOutA(hdc, x + 10, y + h - 26, statsStr, (int)strlen(statsStr));
HPEN pen = CreatePen(PS_SOLID, 2, lineCol); oldPen = (HPEN)SelectObject(hdc, pen);
for (int i = 0; i < (int)data.size(); i++) {
double v = data[i], ratio = 0.0;
if (isLogScale) { if (v > 0 && maxVal > 0) ratio = log10(1.0 + v * 100.0) / log10(1.0 + maxVal * 100.0); }
else ratio = (maxVal > 0) ? (v / maxVal) : 0.0;
int px = x + 6 + (i * (w - 12)) / (MAX_HIST - 1), py = y + h - 30 - (int)(ratio * (h - 60));
if (py < y + 30) py = y + 30; if (py > y + h - 30) py = y + h - 30;
if (i == 0) MoveToEx(hdc, px, py, NULL); else LineTo(hdc, px, py);
}
SelectObject(hdc, oldPen); DeleteObject(pen);
}
void DrawDashboard(HDC hdc) {
RECT rc; GetClientRect(hMainWnd, &rc); int w = rc.right, h = rc.bottom;
int rightPanelW = 264, leftColW = 178, workW = w - leftColW - rightPanelW - 24, colW = (workW - 24) / 3;
int x1 = leftColW + 12, x2 = x1 + colW + 12, x3 = x2 + colW + 12, rightX = w - rightPanelW;
FillRect(hdc, &rc, hBrMain); DrawModernCard(hdc, 6, 6, leftColW - 4, h - 12, COL_BG_CARD, COL_BORDER, 10);
char buf[64], statU[64], statI[64]; COLORREF dimCol = COL_TEXT_DIM;
DrawValueBox(hdc, 70, 188, 100, 26, modelStr, COL_BG_INPUT, COL_TEXT_MAIN, hFontSmall, DT_CENTER);
DrawValueBox(hdc, 70, 218, 100, 26, fwStr, COL_BG_INPUT, COL_TEXT_MAIN, hFontSmall, DT_CENTER);
sprintf(buf, "%6.3f Ah", actAh); DrawValueBox(hdc, x1, 38, colW, 78, buf, COL_BG_CARD, isConnected ? COL_ENER : dimCol, hFontMed, DT_RIGHT, COL_ENER);
sprintf(buf, "Energy: %6.2f Wh", actWh); DrawValueBox(hdc, x1, 120, colW, 32, buf, COL_BG_CARD, isConnected ? COL_TEXT_MAIN : dimCol, hFontBold, DT_CENTER);
sprintf(buf, "%6.2f", actW); DrawValueBox(hdc, x1, 184, colW, 80, buf, COL_BG_CARD, isConnected ? COL_POWR : dimCol, hFontBig, DT_RIGHT, COL_POWR);
COLORREF bgU = (isConnected && outputOn && isCV) ? RGB(48, 44, 24) : COL_BG_CARD;
sprintf(buf, "%6.2f", actU); DrawValueBox(hdc, x2, 184, colW, 80, buf, bgU, isConnected ? COL_VOLT : dimCol, hFontBig, DT_RIGHT, COL_VOLT);
COLORREF bgI = (isConnected && outputOn && !isCV) ? RGB(20, 48, 58) : COL_BG_CARD;
sprintf(buf, "%6.3f", actI); DrawValueBox(hdc, x3, 184, colW, 80, buf, bgI, isConnected ? COL_CURR : dimCol, hFontBig, DT_RIGHT, COL_CURR);
int chartTop = 276, chartH = h - chartTop - 12; if (chartH < 110) chartH = 110;
if (isConnected && outputOn && actI > 0.002) sprintf(buf, "Load R: %.2f Ohm", actU / actI); else sprintf(buf, "Load R: --- Ohm");
DrawValueBox(hdc, x1, chartTop, colW, 46, buf, COL_BG_CARD, isConnected ? COL_TEXT_MAIN : dimCol, hFontBold, DT_CENTER);
sprintf(buf, "Mode: %s", !isConnected ? "OFFLINE" : (!outputOn ? "STANDBY" : (isCV ? "CV (Const V)" : "CC (Const I)")));
COLORREF modeCol = !isConnected ? dimCol : (!outputOn ? COL_TEXT_MAIN : (isCV ? COL_VOLT : COL_CURR));
DrawValueBox(hdc, x1, chartTop + 52, colW, 46, buf, COL_BG_CARD, modeCol, hFontBold, DT_CENTER);
if (hasStats) { sprintf(statU, "Min: %.2fV  Max: %.2fV", minU, peakU); sprintf(statI, "Min: %.3fA  Max: %.3fA", minI, peakI); }
else { strcpy(statU, "Min: ---    Max: ---"); strcpy(statI, "Min: ---    Max: ---"); }
DrawChartBox(hdc, x2, chartTop, colW, chartH, histU, maxU, COL_VOLT, isLogScale ? "VOLTAGE [Log10]" : "VOLTAGE [Linear]", statU);
DrawChartBox(hdc, x3, chartTop, colW, chartH, histI, maxI, COL_CURR, isLogScale ? "CURRENT [Log10]" : "CURRENT [Linear]", statI);
DrawModernCard(hdc, rightX + 40, 12, w - rightX - 48, 150, COL_BG_CARD, COL_BORDER, 10);
DrawModernCard(hdc, rightX + 40, 166, w - rightX - 48, 130, COL_BG_CARD, COL_BORDER, 10);
DrawModernCard(hdc, rightX + 40, 300, w - rightX - 48, 138, COL_BG_CARD, COL_BORDER, 10);
SetBkMode(hdc, TRANSPARENT); SelectObject(hdc, hFontSmall);
SetTextColor(hdc, timerRunning ? COL_ENER : COL_TEXT_DIM); TextOutA(hdc, rightX + 48, 272, tmrStatus, (int)strlen(tmrStatus));
SetTextColor(hdc, sweepRunning ? COL_VOLT : COL_TEXT_DIM); TextOutA(hdc, rightX + 48, 412, swpStatus, (int)strlen(swpStatus));
}
LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
switch (msg) {
case WM_CREATE: {
hFontSmall = CreateFontA(15, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, "Segoe UI");
hFontNorm = CreateFontA(17, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, "Segoe UI");
hFontBold = CreateFontA(17, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, "Segoe UI");
hFontMed = CreateFontA(36, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, "Consolas");
hFontBig = CreateFontA(62, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, "Consolas");
hBrMain = CreateSolidBrush(COL_BG_MAIN); hBrCard = CreateSolidBrush(COL_BG_CARD); hBrInput = CreateSolidBrush(COL_BG_INPUT); hBrInfoBk = CreateSolidBrush(RGB(42, 46, 56));
hBtnConnect = CreateWindowA("BUTTON", "Connect", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 0, 0, 10, 10, hwnd, (HMENU)ID_BTN_CONNECT, hInst, NULL);
hLblProto = CreateWindowA("STATIC", "Proto:", WS_CHILD | WS_VISIBLE, 0, 0, 10, 10, hwnd, NULL, hInst, NULL);
hComboProto = CreateWindowA("COMBOBOX", "", WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST, 0, 0, 10, 160, hwnd, (HMENU)ID_COMBO_PROTO, hInst, NULL);
SendMessageA(hComboProto, CB_ADDSTRING, 0, (LPARAM)"ZXY6005"); SendMessageA(hComboProto, CB_ADDSTRING, 0, (LPARAM)"DPM8650");
hLblPort = CreateWindowA("STATIC", "Port:", WS_CHILD | WS_VISIBLE, 0, 0, 10, 10, hwnd, NULL, hInst, NULL);
hComboPort = CreateWindowA("COMBOBOX", "", WS_CHILD | WS_VISIBLE | CBS_DROPDOWN | CBS_AUTOHSCROLL | WS_VSCROLL, 0, 0, 10, 200, hwnd, (HMENU)ID_COMBO_PORT, hInst, NULL);
hLblBaud = CreateWindowA("STATIC", "Baud:", WS_CHILD | WS_VISIBLE, 0, 0, 10, 10, hwnd, NULL, hInst, NULL);
hComboBaud = CreateWindowA("COMBOBOX", "", WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST, 0, 0, 10, 200, hwnd, (HMENU)ID_COMBO_BAUD, hInst, NULL);
const char* bauds[] = { "2400", "4800", "9600", "19200", "38400", "115200" };
for (int i = 0; i < 6; i++) SendMessageA(hComboBaud, CB_ADDSTRING, 0, (LPARAM)bauds[i]);
hLblAddr = CreateWindowA("STATIC", "Addr:", WS_CHILD | WS_VISIBLE, 0, 0, 10, 10, hwnd, NULL, hInst, NULL);
hComboAddr = CreateWindowA("COMBOBOX", "", WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_VSCROLL, 0, 0, 10, 240, hwnd, (HMENU)ID_COMBO_ADDR, hInst, NULL);
hLblModel = CreateWindowA("STATIC", "Model:", WS_CHILD | WS_VISIBLE, 0, 0, 10, 10, hwnd, NULL, hInst, NULL);
hLblFW = CreateWindowA("STATIC", "FW:", WS_CHILD | WS_VISIBLE, 0, 0, 10, 10, hwnd, NULL, hInst, NULL);
hLblMaxU = CreateWindowA("STATIC", "Max U:", WS_CHILD | WS_VISIBLE, 0, 0, 10, 10, hwnd, NULL, hInst, NULL);
hEditMaxU = CreateWindowA("EDIT", "60", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_RIGHT, 0, 0, 10, 10, hwnd, (HMENU)ID_EDIT_MAXU, hInst, NULL);
hLblMaxI = CreateWindowA("STATIC", "Max I:", WS_CHILD | WS_VISIBLE, 0, 0, 10, 10, hwnd, NULL, hInst, NULL);
hEditMaxI = CreateWindowA("EDIT", "5", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_RIGHT, 0, 0, 10, 10, hwnd, (HMENU)ID_EDIT_MAXI, hInst, NULL);
hLblAdjI = CreateWindowA("STATIC", "Adj I:", WS_CHILD | WS_VISIBLE, 0, 0, 10, 10, hwnd, NULL, hInst, NULL);
hEditAdjI = CreateWindowA("EDIT", "0", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_RIGHT, 0, 0, 10, 10, hwnd, (HMENU)ID_EDIT_ADJI, hInst, NULL);
hLblMaxW = CreateWindowA("STATIC", "Max W:", WS_CHILD | WS_VISIBLE, 0, 0, 10, 10, hwnd, NULL, hInst, NULL);
hEditMaxW = CreateWindowA("EDIT", "300", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_RIGHT, 0, 0, 10, 10, hwnd, (HMENU)ID_EDIT_MAXW, hInst, NULL);
hBtnLogMode = CreateWindowA("BUTTON", "Scale: Linear", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 0, 0, 10, 10, hwnd, (HMENU)ID_BTN_LOGMODE, hInst, NULL);
hBtnCsvLog = CreateWindowA("BUTTON", "CSV Log: OFF", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 0, 0, 10, 10, hwnd, (HMENU)ID_BTN_CSVLOG, hInst, NULL);
hBtnOnOff = CreateWindowA("BUTTON", "START", WS_CHILD | WS_VISIBLE | WS_DISABLED | BS_OWNERDRAW, 0, 0, 10, 10, hwnd, (HMENU)ID_BTN_ONOFF, hInst, NULL);
hLblAh = CreateWindowA("STATIC", "CAPACITY / ENERGY", WS_CHILD | WS_VISIBLE | SS_CENTER, 0, 0, 10, 10, hwnd, NULL, hInst, NULL);
hLblUSet = CreateWindowA("STATIC", "VOLTAGE SET (V)", WS_CHILD | WS_VISIBLE | SS_CENTER, 0, 0, 10, 10, hwnd, NULL, hInst, NULL);
hLblISet = CreateWindowA("STATIC", "CURRENT SET (A)", WS_CHILD | WS_VISIBLE | SS_CENTER, 0, 0, 10, 10, hwnd, NULL, hInst, NULL);
hEditU = CreateWindowA("EDIT", "0.00", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_RIGHT | WS_DISABLED, 0, 0, 10, 10, hwnd, (HMENU)ID_EDIT_USET, hInst, NULL);
hEditI = CreateWindowA("EDIT", "0.000", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_RIGHT | WS_DISABLED, 0, 0, 10, 10, hwnd, (HMENU)ID_EDIT_ISET, hInst, NULL);
hTrackU = CreateWindowA(TRACKBAR_CLASSA, "", WS_CHILD | WS_VISIBLE | TBS_HORZ | TBS_AUTOTICKS | WS_DISABLED, 0, 0, 10, 10, hwnd, (HMENU)ID_TRACK_U, hInst, NULL);
hTrackI = CreateWindowA(TRACKBAR_CLASSA, "", WS_CHILD | WS_VISIBLE | TBS_HORZ | TBS_AUTOTICKS | WS_DISABLED, 0, 0, 10, 10, hwnd, (HMENU)ID_TRACK_I, hInst, NULL);
hLblWOut = CreateWindowA("STATIC", "POWER OUT (W)", WS_CHILD | WS_VISIBLE | SS_CENTER, 0, 0, 10, 10, hwnd, NULL, hInst, NULL);
hLblUOut = CreateWindowA("STATIC", "VOLTAGE OUT (V)", WS_CHILD | WS_VISIBLE | SS_CENTER, 0, 0, 10, 10, hwnd, NULL, hInst, NULL);
hLblIOut = CreateWindowA("STATIC", "CURRENT OUT (A)", WS_CHILD | WS_VISIBLE | SS_CENTER, 0, 0, 10, 10, hwnd, NULL, hInst, NULL);
for (int i = 0; i < 10; i++) { char t[4]; sprintf(t, "%d", i); hTabs[i] = CreateWindowA("BUTTON", t, WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 0, 0, 10, 10, hwnd, (HMENU)(UINT_PTR)(ID_TAB_0 + i), hInst, NULL); }
hLblPreU = CreateWindowA("STATIC", "U-SET:", WS_CHILD | WS_VISIBLE, 0, 0, 10, 10, hwnd, NULL, hInst, NULL);
hPreUSet = CreateWindowA("EDIT", "5.00", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_RIGHT, 0, 0, 10, 10, hwnd, (HMENU)ID_PRE_USET, hInst, NULL);
hLblPreI = CreateWindowA("STATIC", "I-SET:", WS_CHILD | WS_VISIBLE, 0, 0, 10, 10, hwnd, NULL, hInst, NULL);
hPreISet = CreateWindowA("EDIT", "1.000", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_RIGHT, 0, 0, 10, 10, hwnd, (HMENU)ID_PRE_ISET, hInst, NULL);
hBtnPreSet = CreateWindowA("BUTTON", "Set", WS_CHILD | WS_VISIBLE | WS_DISABLED | BS_OWNERDRAW, 0, 0, 10, 10, hwnd, (HMENU)ID_BTN_PRESET, hInst, NULL);
hBtnPreSave = CreateWindowA("BUTTON", "Save", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 0, 0, 10, 10, hwnd, (HMENU)ID_BTN_PRESAVE, hInst, NULL);
hBtnResetAh = CreateWindowA("BUTTON", "Reset Stats / Ah", WS_CHILD | WS_VISIBLE | WS_DISABLED | BS_OWNERDRAW, 0, 0, 10, 10, hwnd, (HMENU)ID_BTN_RESET_AH, hInst, NULL);
hLblTmrFrom = CreateWindowA("STATIC", "From (sec):", WS_CHILD | WS_VISIBLE, 0, 0, 10, 10, hwnd, NULL, hInst, NULL);
hEditTmrFrom = CreateWindowA("EDIT", "0", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_RIGHT, 0, 0, 10, 10, hwnd, (HMENU)ID_EDIT_TMR_FROM, hInst, NULL);
hLblTmrTo = CreateWindowA("STATIC", "To (sec):", WS_CHILD | WS_VISIBLE, 0, 0, 10, 10, hwnd, NULL, hInst, NULL);
hEditTmrTo = CreateWindowA("EDIT", "60", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_RIGHT, 0, 0, 10, 10, hwnd, (HMENU)ID_EDIT_TMR_TO, hInst, NULL);
hBtnTmrStart = CreateWindowA("BUTTON", "Timer Start", WS_CHILD | WS_VISIBLE | WS_DISABLED | BS_OWNERDRAW, 0, 0, 10, 10, hwnd, (HMENU)ID_BTN_TMR_START, hInst, NULL);
hLblSwpU = CreateWindowA("STATIC", "U1 -> U2:", WS_CHILD | WS_VISIBLE, 0, 0, 10, 10, hwnd, NULL, hInst, NULL);
hEditSwpU1 = CreateWindowA("EDIT", "5.0", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_RIGHT, 0, 0, 10, 10, hwnd, (HMENU)ID_EDIT_SWP_U1, hInst, NULL);
hEditSwpU2 = CreateWindowA("EDIT", "24.0", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_RIGHT, 0, 0, 10, 10, hwnd, (HMENU)ID_EDIT_SWP_U2, hInst, NULL);
hLblSwpStep = CreateWindowA("STATIC", "Step/Dt:", WS_CHILD | WS_VISIBLE, 0, 0, 10, 10, hwnd, NULL, hInst, NULL);
hEditSwpStep = CreateWindowA("EDIT", "1.0", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_RIGHT, 0, 0, 10, 10, hwnd, (HMENU)ID_EDIT_SWP_STEP, hInst, NULL);
hEditSwpDt = CreateWindowA("EDIT", "2", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_RIGHT, 0, 0, 10, 10, hwnd, (HMENU)ID_EDIT_SWP_DT, hInst, NULL);
hBtnSwpStart = CreateWindowA("BUTTON", "Sweep Start", WS_CHILD | WS_VISIBLE | WS_DISABLED | BS_OWNERDRAW, 0, 0, 10, 10, hwnd, (HMENU)ID_BTN_SWP_START, hInst, NULL);
EnumChildWindows(hwnd, [](HWND hChild, LPARAM) -> BOOL { SendMessageA(hChild, WM_SETFONT, (WPARAM)hFontNorm, TRUE); return TRUE; }, 0);
SendMessageA(hLblAh, WM_SETFONT, (WPARAM)hFontSmall, TRUE); SendMessageA(hLblUSet, WM_SETFONT, (WPARAM)hFontSmall, TRUE); SendMessageA(hLblISet, WM_SETFONT, (WPARAM)hFontSmall, TRUE);
SendMessageA(hLblWOut, WM_SETFONT, (WPARAM)hFontSmall, TRUE); SendMessageA(hLblUOut, WM_SETFONT, (WPARAM)hFontSmall, TRUE); SendMessageA(hLblIOut, WM_SETFONT, (WPARAM)hFontSmall, TRUE);
SendMessageA(hEditU, WM_SETFONT, (WPARAM)hFontBig, TRUE); SendMessageA(hEditI, WM_SETFONT, (WPARAM)hFontBig, TRUE);
LoadSettings(); SendMessageA(hTrackU, TBM_SETRANGE, TRUE, MAKELONG(0, maxU * 100)); SendMessageA(hTrackU, TBM_SETTICFREQ, 100, 0);
SendMessageA(hTrackI, TBM_SETRANGE, TRUE, MAKELONG(0, maxI * 1000)); SendMessageA(hTrackI, TBM_SETTICFREQ, 500, 0); ShowPresetTab(0); break;
}
case WM_CTLCOLORSTATIC: {
HDC hdc = (HDC)wParam; HWND hCtl = (HWND)lParam; SetTextColor(hdc, COL_TEXT_DIM);
if (hCtl == hLblAh || hCtl == hLblUSet || hCtl == hLblISet || hCtl == hLblWOut || hCtl == hLblUOut || hCtl == hLblIOut || hCtl == hTrackU || hCtl == hTrackI) { SetBkColor(hdc, COL_BG_MAIN); return (LRESULT)hBrMain; }
SetBkColor(hdc, COL_BG_CARD); return (LRESULT)hBrCard;
}
case WM_CTLCOLOREDIT: {
HDC hdc = (HDC)wParam; HWND hCtl = (HWND)lParam;
if (hCtl == hEditU) { SetBkColor(hdc, RGB(42, 46, 56)); SetTextColor(hdc, isConnected ? COL_VOLT : COL_TEXT_DIM); return (LRESULT)hBrInfoBk; }
if (hCtl == hEditI) { SetBkColor(hdc, RGB(42, 46, 56)); SetTextColor(hdc, isConnected ? COL_CURR : COL_TEXT_DIM); return (LRESULT)hBrInfoBk; }
SetBkColor(hdc, COL_BG_INPUT); SetTextColor(hdc, COL_TEXT_MAIN); return (LRESULT)hBrInput;
}
case WM_DRAWITEM: {
LPDRAWITEMSTRUCT dis = (LPDRAWITEMSTRUCT)lParam; COLORREF bg = COL_BG_INPUT, fg = COL_TEXT_MAIN; HFONT fnt = hFontBold;
if (dis->CtlID >= ID_TAB_0 && dis->CtlID <= ID_TAB_0 + 9) {
int idx = dis->CtlID - ID_TAB_0; bg = RGB(52, 58, 70); fg = COL_TEXT_DIM;
if (idx == appliedPreset && isConnected) { bg = COL_GREEN_BTN; fg = RGB(255, 255, 255); }
else if (idx == activeTab) { bg = COL_YELLOW_BTN; fg = RGB(20, 20, 20); }
else if (presets[idx].loaded) { bg = COL_RED_BTN; fg = RGB(255, 255, 255); }
} else if (dis->CtlID == ID_BTN_ONOFF) {
if (!isConnected) { bg = RGB(50, 55, 65); fg = COL_TEXT_DIM; } else if (outputOn) { bg = COL_RED_BTN; fg = RGB(255, 255, 255); } else { bg = COL_GREEN_BTN; fg = RGB(255, 255, 255); }
} else if (dis->CtlID == ID_BTN_CONNECT) { bg = isConnected ? COL_RED_BTN : COL_BLUE_BTN; fg = RGB(255, 255, 255); }
else if (dis->CtlID == ID_BTN_CSVLOG && isCsvLogging) { bg = COL_GREEN_BTN; fg = RGB(255, 255, 255); }
else if (dis->CtlID == ID_BTN_SWP_START && sweepRunning) { bg = COL_RED_BTN; fg = RGB(255, 255, 255); }
else if (dis->CtlID == ID_BTN_PRESET && isConnected) { bg = COL_BLUE_BTN; fg = RGB(255, 255, 255); }
else if (!IsWindowEnabled(dis->hwndItem)) { bg = RGB(42, 46, 55); fg = RGB(95, 102, 115); }
if (dis->itemState & ODS_SELECTED) bg = RGB(GetRValue(bg) * 8 / 10, GetGValue(bg) * 8 / 10, GetBValue(bg) * 8 / 10);
FillRect(dis->hDC, &dis->rcItem, (dis->CtlID >= ID_TAB_0 && dis->CtlID <= ID_TAB_0 + 9) ? hBrMain : hBrCard);
DrawModernCard(dis->hDC, dis->rcItem.left, dis->rcItem.top, dis->rcItem.right - dis->rcItem.left, dis->rcItem.bottom - dis->rcItem.top, bg, COL_BORDER, 8);
char txt[64]; GetWindowTextA(dis->hwndItem, txt, 64); SetBkMode(dis->hDC, TRANSPARENT); SetTextColor(dis->hDC, fg); SelectObject(dis->hDC, fnt);
DrawTextA(dis->hDC, txt, -1, &dis->rcItem, DT_CENTER | DT_VCENTER | DT_SINGLELINE); return TRUE;
}
case WM_ERASEBKGND: return 1;
case WM_GETMINMAXINFO: { LPMINMAXINFO mmi = (LPMINMAXINFO)lParam; mmi->ptMinTrackSize.x = 1100; mmi->ptMinTrackSize.y = 580; break; }
case WM_SIZE: LayoutControls(LOWORD(lParam), HIWORD(lParam)); InvalidateRect(hwnd, NULL, FALSE); break;
case WM_COMMAND: {
int id = LOWORD(wParam), code = HIWORD(wParam);
if (id == ID_COMBO_PROTO && code == CBN_SELCHANGE) { curProto = (int)SendMessageA(hComboProto, CB_GETCURSEL, 0, 0); PopulateAddressCombo(); }
else if (id == ID_COMBO_PORT && code == CBN_DROPDOWN) { char cur[32]; GetWindowTextA(hComboPort, cur, 32); PopulateComPorts(cur); }
else if (id == ID_BTN_CONNECT) ToggleConnect();
else if (id == ID_BTN_ONOFF && isConnected) SetOutputState(!outputOn);
else if (id == ID_BTN_LOGMODE) { isLogScale = !isLogScale; SetWindowTextA(hBtnLogMode, isLogScale ? "Scale: Log10" : "Scale: Linear"); InvalidateRect(hBtnLogMode, NULL, TRUE); InvalidateRect(hwnd, NULL, FALSE); }
else if (id == ID_BTN_CSVLOG) ToggleCsvLog(!isCsvLogging);
else if (id >= ID_TAB_0 && id <= ID_TAB_0 + 9) ShowPresetTab(id - ID_TAB_0);
else if (id == ID_BTN_PRESET && isConnected) { appliedPreset = activeTab; SendUIValues(presets[activeTab].uSet, presets[activeTab].iSet); ShowPresetTab(activeTab); }
else if (id == ID_BTN_PRESAVE) SavePresetTab(activeTab);
else if (id == ID_BTN_RESET_AH && isConnected) { if (curProto == PROTO_ZXY) { char cmd[16]; sprintf(cmd, "%csa0\n", zxyAddr); SendCommand(cmd, false); } actAh = 0.0; actWh = 0.0; hasStats = false; }
else if (id == ID_BTN_TMR_START && isConnected) {
timerRunning = !timerRunning;
if (timerRunning) {
char b1[16], b2[16]; GetWindowTextA(hEditTmrFrom, b1, 16); GetWindowTextA(hEditTmrTo, b2, 16);
tmrFromSec = atoi(b1); tmrToSec = atoi(b2); if (tmrToSec <= tmrFromSec) tmrToSec = tmrFromSec + 10;
tmrStartTick = GetTickCount(); SetWindowTextA(hBtnTmrStart, "Timer Stop"); if (tmrFromSec == 0 && !outputOn) SetOutputState(true);
} else { SetWindowTextA(hBtnTmrStart, "Timer Start"); strcpy(tmrStatus, "Timer: Stopped"); }
InvalidateRect(hBtnTmrStart, NULL, TRUE); InvalidateRect(hwnd, NULL, FALSE);
}
else if (id == ID_BTN_SWP_START && isConnected) {
sweepRunning = !sweepRunning;
if (sweepRunning) {
char b1[16], b2[16], b3[16], b4[16];
GetWindowTextA(hEditSwpU1, b1, 16); GetWindowTextA(hEditSwpU2, b2, 16);
GetWindowTextA(hEditSwpStep, b3, 16); GetWindowTextA(hEditSwpDt, b4, 16);
swpStartU = atof(b1); swpEndU = atof(b2); swpStepU = fabs(atof(b3)); swpDtSec = atoi(b4);
if (swpStepU < 0.01) swpStepU = 0.5; if (swpDtSec < 1) swpDtSec = 1;
swpCurU = swpStartU; swpLastStepTick = GetTickCount();
SendUIValues(swpCurU, curSetI); if (!outputOn) SetOutputState(true);
SetWindowTextA(hBtnSwpStart, "Sweep Stop"); sprintf(swpStatus, "Sweep: %.2f -> %.2fV", swpCurU, swpEndU);
} else { SetWindowTextA(hBtnSwpStart, "Sweep Start"); strcpy(swpStatus, "Sweep: Stopped"); }
InvalidateRect(hBtnSwpStart, NULL, TRUE); InvalidateRect(hwnd, NULL, FALSE);
}
else if ((id == ID_EDIT_USET || id == ID_EDIT_ISET) && code == EN_KILLFOCUS && isConnected) { char bU[32], bI[32]; GetWindowTextA(hEditU, bU, 32); GetWindowTextA(hEditI, bI, 32); SendUIValues(atof(bU), atof(bI)); }
break;
}
case WM_HSCROLL:
if ((HWND)lParam == hTrackU && isConnected) { int pos = (int)SendMessageA(hTrackU, TBM_GETPOS, 0, 0); char buf[16]; sprintf(buf, "%5.2f", pos / 100.0); SetWindowTextA(hEditU, buf); if (LOWORD(wParam) == TB_ENDTRACK) SendUIValues(pos / 100.0, curSetI); }
else if ((HWND)lParam == hTrackI && isConnected) { int pos = (int)SendMessageA(hTrackI, TBM_GETPOS, 0, 0); char buf[16]; sprintf(buf, "%5.3f", pos / 1000.0); SetWindowTextA(hEditI, buf); if (LOWORD(wParam) == TB_ENDTRACK) SendUIValues(curSetU, pos / 1000.0); }
break;
case WM_TIMER:
if (wParam == ID_TIMER_POLL && isConnected) {
char cmd[32];
if (curProto == PROTO_ZXY) { const char* queries[] = { "ru", "ri", "ro", "rc", "ra" }; sprintf(cmd, "%c%s\n", zxyAddr, queries[pollStep]); ParseZxyReply(SendCommand(cmd, true), 'r'); pollStep = (pollStep + 1) % 5; }
else { sprintf(cmd, ":%02dr00=0\n", dpmAddr); ParseDpmReply(SendCommand(cmd, true)); }
if (timerRunning) {
int elapsed = (GetTickCount() - tmrStartTick) / 1000;
if (elapsed < tmrFromSec) sprintf(tmrStatus, "Start in: %d s", tmrFromSec - elapsed);
else if (elapsed < tmrToSec) { if (!outputOn) SetOutputState(true); sprintf(tmrStatus, "Run: %d / %d s", elapsed, tmrToSec); }
else { SetOutputState(false); timerRunning = false; SetWindowTextA(hBtnTmrStart, "Timer Start"); InvalidateRect(hBtnTmrStart, NULL, TRUE); strcpy(tmrStatus, "Timer: Done"); }
}
if (sweepRunning) {
if ((int)((GetTickCount() - swpLastStepTick) / 1000) >= swpDtSec) {
swpLastStepTick = GetTickCount();
bool dirUp = (swpEndU >= swpStartU);
swpCurU += dirUp ? swpStepU : -swpStepU;
if ((dirUp && swpCurU >= swpEndU - 0.001) || (!dirUp && swpCurU <= swpEndU + 0.001)) {
SendUIValues(swpEndU, curSetI);
sweepRunning = false; SetOutputState(false);
SetWindowTextA(hBtnSwpStart, "Sweep Start"); InvalidateRect(hBtnSwpStart, NULL, TRUE);
strcpy(swpStatus, "Sweep: Done");
} else {
SendUIValues(swpCurU, curSetI);
sprintf(swpStatus, "Sweep: %.2f -> %.2fV", swpCurU, swpEndU);
}
}
}
InvalidateRect(hwnd, NULL, FALSE);
}
break;
case WM_PAINT: {
PAINTSTRUCT ps; HDC hdc = BeginPaint(hwnd, &ps); RECT rc; GetClientRect(hwnd, &rc);
HDC memDC = CreateCompatibleDC(hdc); HBITMAP memBmp = CreateCompatibleBitmap(hdc, rc.right, rc.bottom); HBITMAP oldBmp = (HBITMAP)SelectObject(memDC, memBmp);
DrawDashboard(memDC); BitBlt(hdc, 0, 0, rc.right, rc.bottom, memDC, 0, 0, SRCCOPY);
SelectObject(memDC, oldBmp); DeleteObject(memBmp); DeleteDC(memDC); EndPaint(hwnd, &ps); break;
}
case WM_DESTROY: if (isConnected) ToggleConnect(); DeleteObject(hBrMain); DeleteObject(hBrCard); DeleteObject(hBrInput); DeleteObject(hBrInfoBk); PostQuitMessage(0); break;
}
return DefWindowProcA(hwnd, msg, wParam, lParam);
}
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
InitCommonControls(); hInst = hInstance;
WNDCLASSA wc = {}; wc.lpfnWndProc = WndProc; wc.hInstance = hInstance; wc.hbrBackground = NULL;
wc.lpszClassName = "DPS_ZXY_DPM_Class"; wc.hCursor = LoadCursor(NULL, IDC_ARROW); wc.hIcon = LoadIcon(hInstance, MAKEINTRESOURCE(101)); RegisterClassA(&wc);
hMainWnd = CreateWindowA("DPS_ZXY_DPM_Class", "Lab PSU Control (ZXY6005S / DPM8650)", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 1140, 620, NULL, NULL, hInstance, NULL);
ShowWindow(hMainWnd, nCmdShow); UpdateWindow(hMainWnd);
MSG msg;
while (GetMessageA(&msg, NULL, 0, 0)) {
if (msg.message == WM_KEYDOWN && msg.wParam == VK_RETURN) { HWND hFoc = GetFocus(); if (hFoc == hEditU || hFoc == hEditI) { SetFocus(hMainWnd); continue; } }
TranslateMessage(&msg); DispatchMessageA(&msg);
}
return 0;
}