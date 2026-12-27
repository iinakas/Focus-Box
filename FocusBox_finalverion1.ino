//Focusbox

#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>
#include <Fonts/FreeSans9pt7b.h>
#include <SPI.h>
#include <XPT2046_Touchscreen.h>
#include <Wire.h>
#include <RTClib.h>
#include <Preferences.h>

#define TFT_CS   15
#define TFT_DC    2

#define T_CLK 25
#define T_DO  26
#define T_DIN 32
#define T_CS  33

#define BACKLIGHT_PIN 4
#define RTC_SDA 21
#define RTC_SCL 22
#define RTC_POWER_PIN 17
#define BUZZER_PIN 13

Adafruit_ILI9341 tft = Adafruit_ILI9341(TFT_CS, TFT_DC);
SPIClass touchSPI(HSPI);
XPT2046_Touchscreen ts(T_CS);
RTC_DS3231 rtc;
Preferences prefs;

const int HOME_SCREEN = 0;
const int SETTINGS_SCREEN = 1;
const int ADDTASK_SCREEN = 2;
const int CALENDAR_SCREEN = 3;
const int NOTIF_SCREEN = 4;
const int DEVICE_SCREEN = 5;
const int ABOUT_SCREEN = 6;
const int HISTORY_SCREEN = 7;

int currentScreen = HOME_SCREEN;
int historyPage = 0;
const int HISTORY_PAGE_SIZE = 4;
int drawnScreen = -1;
bool wasTouched = false;

bool popupOpen = false;
int popupTask = -1;
bool confirmDelete = false;

bool saveHistoryPopupOpen = false;
int pendingHistoryTask = -1;
bool pendingHistoryDone = false;


const char* monthNames[12] = {"January", "February", "March", "April", "May", "June",
                              "July", "August", "September", "October", "November", "December"};
int calMonth = 1;
int calYear = 2026;
bool calPopupOpen = false;
int calPopupDay = 0;

int calStep = 0;
char calName[17] = "";
int calNameLen = 0;
int calReminder = -1;
int calRemTemp = 540;

int calRemDays = 0;
int calRemDaysTemp = 1;

const bool FORCE_SET_CLOCK = false;
const int CLOCK_OFFSET_SECONDS = 21;
int lastDrawnDay = -1;

const bool CLEAR_SAVED_TASKS = false;

int REMINDER_LEAD_MIN = 10;
bool reminderPopupOpen = false;
int reminderTask = -1;
bool endAlertPopupOpen = false;
int endAlertTask = -1;
bool calReminderPopupOpen = false;
int calAlertIndex = -1;
bool buzzerEnabled = true;
int lastAlertDateKey = 0;
#define PIR_PIN 16
const bool SCREEN_SLEEP_ENABLED = true;
const unsigned long SCREEN_TIMEOUT_MS = 60000UL;   // 1 minute
bool screenOn = true;
unsigned long lastActivityMs = 0;

const bool TEST_SHORT_RING = false;
const int TEST_RING_SECONDS = 20;
bool timerOpen = false;
int timerTask = -1;
int timerPhase = 0;
unsigned long timerStartMs = 0;
unsigned long extraStartMs = 0;
long lastShownSec = -1;
bool timerPaused = false;
unsigned long pauseStartedMs = 0;
unsigned long pausedActiveMs = 0;
unsigned long pausedExtraMs = 0;

void pauseTimer();


bool addOpen = false;
int addStep = 0;
char newName[17] = "";
int newNameLen = 0;
int newStart = 540;
int newEnd = 600;
bool addError = false;
// ===== Saved task names =====
const int MAX_SAVED = 7;
char savedNames[MAX_SAVED][17];
bool savedNamesLoaded = false;
bool newSaveName = false;
int pickMap[MAX_SAVED];
int pickCount = 0;
// ===== Alarm clock =====
const int ALARM_SCREEN = 9;
bool alarmLoaded = false;
bool alarmOn = false;
int alarmTime = 420;            // 7:00 AM
int alarmSnoozeAt = 0;
int alarmFiredDate = 0;
bool alarmRingOpen = false;
unsigned long alarmRingStartMs = 0;
unsigned long alarmLastBeepMs = 0;
// ===== Focus breaks =====
const bool TEST_FAST_BREAKS = false;   // true = a "minute" lasts 2 seconds (testing only!)
const unsigned long MIN_MS = TEST_FAST_BREAKS ? 2000UL : 60000UL;

bool breakSetupOpen = false;
int breakSetupTask = -1;
bool breaksOn = false;
int studyMinutes = 25;
unsigned long breakDueAtMs = 0;      // study time (ms) at which the next break is due
unsigned long breakActiveMs = 0;     // study time so far, frozen while on a break
bool breakChoiceOpen = false;
bool breakRunning = false;
bool breakOverOpen = false;
int breakMinutes = 5;
unsigned long breakStartMs = 0;
long lastBreakShownSec = -1;




const char* kbRows[4] = {"1234567890", "QWERTYUIOP", "ASDFGHJKL", "ZXCVBNM"};
const int kbX[4] = {0, 0, 16, 48};

bool rtcOk = false;
unsigned long lastClockPrint = 0;

const int MAX_TASKS = 5;
int numTasks = 0;
bool taskPaused[MAX_TASKS] = {false};
bool taskStarted[MAX_TASKS] = {false};
int taskElapsedSec[MAX_TASKS] = {0};
char taskNames[MAX_TASKS][17];
bool taskDone[MAX_TASKS];
int taskStart[MAX_TASKS];
int taskEnd[MAX_TASKS];
bool taskReminderShown[MAX_TASKS];
bool taskEndAlertShown[MAX_TASKS];
bool taskStartAlertShown[MAX_TASKS];
int taskSnoozeAt[MAX_TASKS];
bool startAlertPopupOpen = false;
int startAlertTask = -1;
bool startAlertRedraw = false;
bool laterOpen = false;
int laterMinutes = 10;
bool taskImportant[MAX_TASKS];
int taskDate[MAX_TASKS];
bool newImportant = false;
const int MISSED_AFTER_MIN = 960;   // 16 hours; set to 5 to test


void saveTasks() {
  prefs.begin("focusbox", false);
  prefs.putInt("count", numTasks);
  for (int i = 0; i < numTasks; i++) {
    char key[12];
    snprintf(key, sizeof(key), "name%d", i);
    prefs.putString(key, taskNames[i]);
    snprintf(key, sizeof(key), "done%d", i);
    prefs.putBool(key, taskDone[i]);
    snprintf(key, sizeof(key), "start%d", i);
    prefs.putInt(key, taskStart[i]);
    snprintf(key, sizeof(key), "end%d", i);
    prefs.putInt(key, taskEnd[i]);
    snprintf(key, sizeof(key), "imp%d", i);
    prefs.putBool(key, taskImportant[i]);
    snprintf(key, sizeof(key), "dat%d", i);
    prefs.putInt(key, taskDate[i]);
    snprintf(key, sizeof(key), "paused%d", i);
prefs.putBool(key, taskPaused[i]);

snprintf(key, sizeof(key), "elapsed%d", i);
prefs.putInt(key, taskElapsedSec[i]);
snprintf(key, sizeof(key), "started%d", i);
prefs.putBool(key, taskStarted[i]);
  }
  prefs.end();
  Serial.print("Saved ");
  Serial.print(numTasks);
  Serial.println(" tasks");
}

void loadTasks() {
  prefs.begin("focusbox", false);
  if (CLEAR_SAVED_TASKS) {
    prefs.clear();
    Serial.println("Saved tasks cleared");
  }
  numTasks = prefs.getInt("count", 0);
  if (numTasks < 0 || numTasks > MAX_TASKS) {
    numTasks = 0;
  }
  for (int i = 0; i < numTasks; i++) {
    char key[12];
    snprintf(key, sizeof(key), "name%d", i);
    String name = prefs.getString(key, "");
    name.toCharArray(taskNames[i], 17);
    snprintf(key, sizeof(key), "done%d", i);
    taskDone[i] = prefs.getBool(key, false);
    snprintf(key, sizeof(key), "start%d", i);
    taskStart[i] = prefs.getInt(key, 540);
    snprintf(key, sizeof(key), "end%d", i);
    taskEnd[i] = prefs.getInt(key, 600);
    snprintf(key, sizeof(key), "imp%d", i);
    taskImportant[i] = prefs.getBool(key, false);
    snprintf(key, sizeof(key), "dat%d", i);
    taskDate[i] = prefs.getInt(key, 0);
    snprintf(key, sizeof(key), "paused%d", i);
    taskPaused[i] = prefs.getBool(key, false);
    snprintf(key, sizeof(key), "elapsed%d", i);
    taskElapsedSec[i] = prefs.getInt(key, 0);
    snprintf(key, sizeof(key), "started%d", i);
    taskStarted[i] = prefs.getBool(key, false);
    if (taskDate[i] == 0) taskDate[i] = todayKey();
    taskReminderShown[i] = false;
    taskEndAlertShown[i] = false;
  }
  prefs.end();
  Serial.print("Loaded ");
  Serial.print(numTasks);
  Serial.println(" tasks");
}

const int MAX_CAL = 20;
int numCal = 0;
int calDate[MAX_CAL];
char calNames[MAX_CAL][17];
int calRems[MAX_CAL];
int calRemDaysList[MAX_CAL];
bool calFired[MAX_CAL];

int dateKey(int y, int m, int d) {
  return y * 10000 + m * 100 + d;
}

int findCalEntry(int key) {
  for (int i = 0; i < numCal; i++) {
    if (calDate[i] == key) {
      return i;
    }
  }
  return -1;
}


// ===== History reset =====
bool historyResetConfirm = false;
const int MAX_HISTORY = 50;
int historyCount = 0;
char historyNames[MAX_HISTORY][17];
int historyDates[MAX_HISTORY];
int historyStarts[MAX_HISTORY];
int historyEnds[MAX_HISTORY];
bool historyDone[MAX_HISTORY];

bool handleMoreTaps(int x, int y) {
  // Paused screen: Resume / Done / Incomplete
  if (timerOpen && timerPaused) {
    if (x >= 10 && x < 100 && y >= 190 && y < 226) {
      restoreClockAfterPause();
      timerPaused = false;
      showTimerScreen();
    } else if (x >= 108 && x < 178 && y >= 190 && y < 226) {
      restoreClockAfterPause();
      timerPaused = false;
      finishTimer(true);
    } else if (x >= 186 && x < 310 && y >= 190 && y < 226) {
      taskPaused[timerTask] = true;
      taskElapsedSec[timerTask] = packElapsedSec(pausedActiveMs / 1000UL, pausedExtraMs / 1000UL);
      taskEndAlertShown[timerTask] = true;
      timerPaused = false;
      timerOpen = false;
      saveTasks();
      drawnScreen = -1;
    }
    return true;
  }

  // Extra time screen: Pause button
  if (timerOpen && !timerPaused && timerPhase == 2) {
    if (x >= 100 && x < 220 && y >= 150 && y < 182) {
      pauseTimer();
      return true;
    }
    return false;
  }

  // Start-time alert: Start / Snooze / Ignore
  if (startAlertPopupOpen && !laterOpen) {
    if (x >= 40 && x < 104 && y >= 165 && y < 197) {
      startAlertPopupOpen = false;
      int t = startAlertTask;
      startAlertTask = -1;
      startTimer(t);
    } else if (x >= 108 && x < 192 && y >= 165 && y < 197) {
      laterOpen = true;
      showLaterScreen();
    } else if (x >= 196 && x < 280 && y >= 165 && y < 197) {
      startAlertPopupOpen = false;
      startAlertTask = -1;
      drawnScreen = -1;
    }
    return true;
  }

  // Task History: Reset button
  if (!popupBusy() && currentScreen == HISTORY_SCREEN) {
    if (x >= 178 && x < 246 && y < 34) {
      if (!historyResetConfirm) {
        historyResetConfirm = true;
        drawnScreen = -1;
      } else {
        historyCount = 0;
        historyPage = 0;
        saveHistory();
        historyResetConfirm = false;
        drawnScreen = -1;
        beep();
      }
      return true;
    }
    if (historyResetConfirm) {
      historyResetConfirm = false;
      drawnScreen = -1;
    }
    return false;
  }
  return false;
}

// ===== Calendar notes (More info) =====
char calInfos[MAX_CAL][25];
char calInfo[25] = "";
int calInfoLen = 0;
char infoBuf[25] = "";
int infoLen = 0;

void updateInfoField() {
  tft.fillRect(6, 29, 308, 28, ILI9341_BLACK);
  tft.setTextSize(2);
  tft.setTextColor(ILI9341_WHITE);
  tft.setCursor(10, 35);
  tft.print(infoBuf);
}

void showInfoScreen() {
  tft.fillScreen(ILI9341_BLACK);
  tft.setFont();
  tft.setTextSize(2);
  tft.setTextColor(ILI9341_WHITE);

  tft.setCursor(5, 5);
  tft.print("More info");
  tft.setCursor(296, 5);
  tft.print("X");

  tft.drawRect(5, 28, 310, 30, ILI9341_WHITE);
  updateInfoField();

  for (int r = 0; r < 4; r++) {
    for (int i = 0; kbRows[r][i] != 0; i++) {
      char s[2] = {kbRows[r][i], 0};
      drawKey(kbX[r] + i * 32, 62 + r * 34, 30, s);
    }
  }
  drawKey(274, 164, 44, "<");
  drawKey(4, 198, 168, "SPACE");
  drawKey(176, 198, 140, "Save");
}

long secondsSinceTaskDay(int i, DateTime now) {
  int d = taskDate[i];
  if (d == 0) d = todayKey();
  DateTime dayStart(d / 10000, (d / 100) % 100, d % 100, 0, 0, 0);
  return (long)now.unixtime() - (long)dayStart.unixtime();
}

long minutesSinceTaskDay(int i, DateTime now) {
  long s = secondsSinceTaskDay(i, now);
  long m = s / 60;
  if (s < 0 && s % 60 != 0) m--;
  return m;
}



void saveNewTask() {
  if (newEnd <= newStart) {
    addError = true;
    showTimeScreen();
    return;
  }
  if (numTasks >= MAX_TASKS) {
    beep();
    return;
  }

  int dateK = todayKey();
  if (rtcOk) {
    DateTime now = rtc.now();
    int nowMin = now.hour() * 60 + now.minute();
    if (newEnd <= nowMin) {
      DateTime tomorrow = now + TimeSpan(1, 0, 0, 0);
      dateK = dateKey(tomorrow.year(), tomorrow.month(), tomorrow.day());
      Serial.println("Task window already passed - scheduled for tomorrow");
    }
  }

  strncpy(taskNames[numTasks], newName, 16);
  taskNames[numTasks][16] = 0;
  taskDone[numTasks] = false;
  taskStart[numTasks] = newStart;
  taskEnd[numTasks] = newEnd;
  taskReminderShown[numTasks] = false;
  taskEndAlertShown[numTasks] = false;
  taskStartAlertShown[numTasks] = false;
  taskSnoozeAt[numTasks] = 0;
  taskImportant[numTasks] = newImportant;
  taskDate[numTasks] = dateK;
  taskPaused[numTasks] = false;
  taskElapsedSec[numTasks] = 0;
  taskStarted[numTasks] = false;
  numTasks++;
  saveTasks();
  if (newSaveName) addSavedName(newName);
  beep();
  addOpen = false;
  drawnScreen = -1;
}







// ===== Away tracking + Focus Stats =====
const int STATS_SCREEN = 8;

const bool AWAY_TRACKING = true;
const unsigned long AWAY_AFTER_MS = 120000UL;   // 2 minutes
unsigned long lastPresenceMs = 0;
unsigned long awayStartMs = 0;
unsigned long awayTotalMs = 0;
unsigned long awaySession = 0;
bool awayNow = false;
int awayCount = 0;

int statDate = 0;
int statFocusSec = 0;
int statAwaySec = 0;
int statSessions = 0;
bool statsLoaded = false;

void saveStats() {
  prefs.begin("fbstat", false);
  prefs.putInt("date", statDate);
  prefs.putInt("focus", statFocusSec);
  prefs.putInt("away", statAwaySec);
  prefs.putInt("n", statSessions);
  prefs.end();
}

void ensureStatsLoaded() {
  if (!statsLoaded) {
    prefs.begin("fbstat", false);
    statDate = prefs.getInt("date", 0);
    statFocusSec = prefs.getInt("focus", 0);
    statAwaySec = prefs.getInt("away", 0);
    statSessions = prefs.getInt("n", 0);
    prefs.end();
    statsLoaded = true;
  }
  int t = todayKey();
  if (statDate != t) {
    statDate = t;
    statFocusSec = 0;
    statAwaySec = 0;
    statSessions = 0;
    saveStats();
  }
}

long awayTotalSec() {
  unsigned long total = awayTotalMs;
  if (awayNow) total += millis() - awayStartMs;
  return total / 1000UL;
}

void updateAway() {
  if (!AWAY_TRACKING) return;
  unsigned long now = millis();

  if (awaySession != timerStartMs) {   // a new timer session started
    awaySession = timerStartMs;
    lastPresenceMs = now;
    awayNow = false;
    awayTotalMs = 0;
    awayCount = 0;
  }

  if (digitalRead(PIR_PIN) == HIGH || wasTouched) {
    lastPresenceMs = now;
    if (awayNow) {
      awayTotalMs += now - awayStartMs;
      awayNow = false;
    }
  } else if (!awayNow && now - lastPresenceMs >= AWAY_AFTER_MS) {
    awayNow = true;
    awayStartMs = lastPresenceMs;
    awayCount++;
  }
}

void endFocusSession() {
  ensureStatsLoaded();
  long focusSec = (millis() - timerStartMs) / 1000UL;
  long awaySec = awayTotalSec();
  if (focusSec < 5) return;
  if (awaySec > focusSec) awaySec = focusSec;
  statFocusSec += focusSec;
  statAwaySec += awaySec;
  statSessions++;
  saveStats();
}

void printDuration(long sec) {
  int h = sec / 3600;
  int m = (sec % 3600) / 60;
  int s = sec % 60;
  if (h > 0) {
    tft.print(h);
    tft.print("h ");
    tft.print(m);
    tft.print("m");
  } else {
    tft.print(m);
    tft.print("m ");
    tft.print(s);
    tft.print("s");
  }
}

void showStatsScreen() {
  ensureStatsLoaded();
  tft.fillScreen(ILI9341_BLACK);
  tft.setFont();
  tft.setTextColor(ILI9341_WHITE);
  tft.setTextSize(2);
  tft.setCursor(5, 5);
  tft.print("Focus Stats");
  tft.setCursor(266, 5);
  tft.print("Back");

  int doneToday = 0;
  for (int i = 0; i < numTasks; i++) {
    if (taskDone[i]) doneToday++;
  }

  tft.setCursor(10, 45);
  tft.print("Sessions: ");
  tft.print(statSessions);
  tft.setCursor(10, 80);
  tft.print("Focus: ");
  printDuration(statFocusSec);
  tft.setCursor(10, 115);
  tft.print("Away: ");
  printDuration(statAwaySec);
  tft.setCursor(10, 150);
  tft.print("Tasks done: ");
  tft.print(doneToday);

  tft.setTextSize(1);
  tft.setCursor(10, 200);
  tft.print("Today only. Resets at midnight.");
  tft.setTextSize(2);
}

bool handleExtraTaps(int x, int y) {
    if (handleMoreTaps(x, y)) return true;
  if (addOpen && addStep == 1 && !timerOpen && !popupOpen) {
    if (x >= 205 && x < 275 && y >= 3 && y < 27) {
      newImportant = !newImportant;
      showTimeScreen();
      return true;
    }
    int dStart = timeRowTapDelta(x, y, 40);
    if (dStart != 0) {
      newStart = constrain(newStart + dStart, 0, 1435);
      addError = false;
      showTimeScreen();
      return true;
    }
    int dEnd = timeRowTapDelta(x, y, 106);
    if (dEnd != 0) {
      newEnd = constrain(newEnd + dEnd, 0, 2875);
      addError = false;
      showTimeScreen();
      return true;
    }
    if (x >= 14 && x < 134 && y >= 190 && y < 226) {
      addStep = 0;
      showNameScreen();
      return true;
    }
    if (x >= 186 && x < 306 && y >= 190 && y < 226) {
      saveNewTask();
      return true;
    }
    return false;
  }

  if (calPopupOpen && calStep == 0 && !timerOpen && !popupOpen && !addOpen) {
    if (x >= 30 && x < 155 && y >= 162 && y < 194) {
      strcpy(infoBuf, calInfo);
      infoLen = strlen(infoBuf);
      calStep = 3;
      showInfoScreen();
      return true;
    }
    if (x >= 165 && x < 290 && y >= 162 && y < 194) {
      calInfo[0] = 0;
      calInfoLen = 0;
      return false;
    }
    return false;
  }

  if (calPopupOpen && calStep == 3) {
    if (x >= 280 && y < 28) {
      returnToDayPopup();
      return true;
    }
    if (y >= 62 && y < 62 + 4 * 34) {
      int r = (y - 62) / 34;
      int inRow = (y - 62) % 34;
      if (inRow < 30 && x >= kbX[r]) {
        int i = (x - kbX[r]) / 32;
        int inKey = (x - kbX[r]) % 32;
        if (inKey < 30 && i < (int)strlen(kbRows[r]) && infoLen < 24) {
          infoBuf[infoLen] = kbRows[r][i];
          infoLen++;
          infoBuf[infoLen] = 0;
          updateInfoField();
        }
      }
    }
    if (x >= 274 && x < 318 && y >= 164 && y < 194) {
      if (infoLen > 0) {
        infoLen--;
        infoBuf[infoLen] = 0;
        updateInfoField();
      }
    }
    if (x >= 4 && x < 172 && y >= 198 && y < 228) {
      if (infoLen > 0 && infoLen < 24) {
        infoBuf[infoLen] = ' ';
        infoLen++;
        infoBuf[infoLen] = 0;
        updateInfoField();
      }
    }
    if (x >= 176 && x < 316 && y >= 198 && y < 228) {
      strcpy(calInfo, infoBuf);
      calInfoLen = infoLen;
      storeCurrentCalEntry();
      returnToDayPopup();
    }
    return true;
  }

  if (timerOpen && !timerPaused && timerPhase == 0) {
  if (x >= 100 && x < 220 && y >= 190 && y < 226) {
    pauseTimer();
    return true;
  }
  return false;
}

  if (popupBusy()) return false;

  if (currentScreen == SETTINGS_SCREEN) {
    if (x > 240 && y < 32) {
      changeScreen(HOME_SCREEN);
    } else if (x >= 10 && x < 310) {
      if (y >= 34 && y < 64) {
        openCalendar();
      } else if (y >= 68 && y < 98) {
        changeScreen(NOTIF_SCREEN);
      } else if (y >= 102 && y < 132) {
        changeScreen(DEVICE_SCREEN);
      } else if (y >= 136 && y < 166) {
        changeScreen(ABOUT_SCREEN);
      } else if (y >= 170 && y < 200) {
        historyPage = 0;
        changeScreen(HISTORY_SCREEN);
      } else if (y >= 204 && y < 234) {
        changeScreen(STATS_SCREEN);
      }
    }
    return true;
  }

  if (currentScreen == STATS_SCREEN) {
    if (x >= 248 && y < 40) {
      changeScreen(SETTINGS_SCREEN);
    }
    return true;
  }

  return false;
}

// Task history: keeps a separate record even after today's task list changes.


void saveHistory() {
  prefs.begin("fbhist", false);
  prefs.putInt("count", historyCount);
  for (int i = 0; i < historyCount; i++) {
    char key[12];
    snprintf(key, sizeof(key), "nm%d", i);
    prefs.putString(key, historyNames[i]);
    snprintf(key, sizeof(key), "dt%d", i);
    prefs.putInt(key, historyDates[i]);
    snprintf(key, sizeof(key), "st%d", i);
    prefs.putInt(key, historyStarts[i]);
    snprintf(key, sizeof(key), "en%d", i);
    prefs.putInt(key, historyEnds[i]);
    snprintf(key, sizeof(key), "dn%d", i);
    prefs.putBool(key, historyDone[i]);
  }
  prefs.end();
}

void loadHistory() {
  prefs.begin("fbhist", true);
  historyCount = prefs.getInt("count", 0);
  if (historyCount < 0 || historyCount > MAX_HISTORY) {
    historyCount = 0;
  }
  for (int i = 0; i < historyCount; i++) {
    char key[12];
    snprintf(key, sizeof(key), "nm%d", i);
    String name = prefs.getString(key, "");
    name.toCharArray(historyNames[i], 17);
    snprintf(key, sizeof(key), "dt%d", i);
    historyDates[i] = prefs.getInt(key, 0);
    snprintf(key, sizeof(key), "st%d", i);
    historyStarts[i] = prefs.getInt(key, 540);
    snprintf(key, sizeof(key), "en%d", i);
    historyEnds[i] = prefs.getInt(key, 600);
    snprintf(key, sizeof(key), "dn%d", i);
    historyDone[i] = prefs.getBool(key, false);
  }
  prefs.end();
  Serial.print("Loaded ");
  Serial.print(historyCount);
  Serial.println(" task history records");
}

void recordTaskHistory(int taskIndex, bool done) {
  int today = taskDate[taskIndex];
  if (today == 0) {
    today = todayKey();
  }

  // Update an existing record for this same task on this same date.
  for (int i = 0; i < historyCount; i++) {
    if (historyDates[i] == today &&
        strcmp(historyNames[i], taskNames[taskIndex]) == 0 &&
        historyStarts[i] == taskStart[taskIndex] &&
        historyEnds[i] == taskEnd[taskIndex]) {
      historyDone[i] = done;
      saveHistory();
      Serial.println("Updated task history record");
      return;
    }
  }

  // Keep the newest 50 records. Remove the oldest when the history is full.
  if (historyCount >= MAX_HISTORY) {
    for (int i = 1; i < MAX_HISTORY; i++) {
      strcpy(historyNames[i - 1], historyNames[i]);
      historyDates[i - 1] = historyDates[i];
      historyStarts[i - 1] = historyStarts[i];
      historyEnds[i - 1] = historyEnds[i];
      historyDone[i - 1] = historyDone[i];
    }
    historyCount = MAX_HISTORY - 1;
  }

  strcpy(historyNames[historyCount], taskNames[taskIndex]);
  historyDates[historyCount] = today;
  historyStarts[historyCount] = taskStart[taskIndex];
  historyEnds[historyCount] = taskEnd[taskIndex];
  historyDone[historyCount] = done;
  historyCount++;

  saveHistory();
  Serial.println(done ? "Saved task history: Done" : "Saved task history: Not done");
}


void saveCalEntries() {
  prefs.begin("fbcal", false);
  prefs.putInt("n", numCal);
  for (int i = 0; i < numCal; i++) {
    char key[12];
    snprintf(key, sizeof(key), "d%d", i);
    prefs.putInt(key, calDate[i]);
    snprintf(key, sizeof(key), "nm%d", i);
    prefs.putString(key, calNames[i]);
    snprintf(key, sizeof(key), "r%d", i);
    prefs.putInt(key, calRems[i]);
    snprintf(key, sizeof(key), "rd%d", i);
    prefs.putInt(key, calRemDaysList[i]);
    snprintf(key, sizeof(key), "f%d", i);
    prefs.putBool(key, calFired[i]);
    snprintf(key, sizeof(key), "in%d", i);
    prefs.putString(key, calInfos[i]);
  }
  prefs.end();
  Serial.print("Saved ");
  Serial.print(numCal);
  Serial.println(" calendar entries");
}

void loadCalEntries() {
  prefs.begin("fbcal", false);
  numCal = prefs.getInt("n", 0);
  if (numCal < 0 || numCal > MAX_CAL) {
    numCal = 0;
  }
  for (int i = 0; i < numCal; i++) {
    char key[12];
    snprintf(key, sizeof(key), "d%d", i);
    calDate[i] = prefs.getInt(key, 0);
    snprintf(key, sizeof(key), "nm%d", i);
    String name = prefs.getString(key, "");
    name.toCharArray(calNames[i], 17);
    snprintf(key, sizeof(key), "r%d", i);
    calRems[i] = prefs.getInt(key, -1);
    snprintf(key, sizeof(key), "rd%d", i);
    calRemDaysList[i] = prefs.getInt(key, 0);
    snprintf(key, sizeof(key), "f%d", i);
    calFired[i] = prefs.getBool(key, false);
    snprintf(key, sizeof(key), "in%d", i);
    String info = prefs.getString(key, "");
    info.toCharArray(calInfos[i], 25);
  }
  prefs.end();
  Serial.print("Loaded ");
  Serial.print(numCal);
  Serial.println(" calendar entries");
}

void loadBuzzerSetting() {
  prefs.begin("fbset", true);
  buzzerEnabled = prefs.getBool("buzz", true);
  int lead = prefs.getInt("lead", 10);
  prefs.end();
  if (lead == 5 || lead == 10 || lead == 15) {
    REMINDER_LEAD_MIN = lead;
  }
}

void saveBuzzerSetting() {
  prefs.begin("fbset", false);
  prefs.putBool("buzz", buzzerEnabled);
  prefs.putInt("lead", REMINDER_LEAD_MIN);
  prefs.end();
}

void storeCurrentCalEntry() {
  int key = dateKey(calYear, calMonth, calPopupDay);
  int idx = findCalEntry(key);

  if (calNameLen == 0 && calReminder < 0 && calInfoLen == 0) {
    if (idx >= 0) {
      for (int j = idx; j < numCal - 1; j++) {
        calDate[j] = calDate[j + 1];
        strcpy(calNames[j], calNames[j + 1]);
        strcpy(calInfos[j], calInfos[j + 1]);
        calRems[j] = calRems[j + 1];
        calRemDaysList[j] = calRemDaysList[j + 1];
        calFired[j] = calFired[j + 1];
      }
      numCal--;
      saveCalEntries();
    }
    return;
  }

  if (idx < 0) {
    if (numCal >= MAX_CAL) {
      beep();
      return;
    }
    idx = numCal;
    numCal++;
  }
  calDate[idx] = key;
  strcpy(calNames[idx], calName);
  strcpy(calInfos[idx], calInfo);
  calRems[idx] = calReminder;
  calRemDaysList[idx] = calRemDays;
  calFired[idx] = false;
  saveCalEntries();
}

void loadEntryIntoPopup(int day) {
  int idx = findCalEntry(dateKey(calYear, calMonth, day));
  if (idx >= 0) {
    strcpy(calName, calNames[idx]);
    calNameLen = strlen(calName);
    strcpy(calInfo, calInfos[idx]);
    calInfoLen = strlen(calInfo);
    calReminder = calRems[idx];
    calRemDays = calRemDaysList[idx];
  } else {
    calName[0] = 0;
    calNameLen = 0;
    calInfo[0] = 0;
    calInfoLen = 0;
    calReminder = -1;
    calRemDays = 0;
  }
}

void setup() {
  Serial.begin(115200);

  pinMode(BACKLIGHT_PIN, OUTPUT);
  digitalWrite(BACKLIGHT_PIN, HIGH);

  pinMode(BUZZER_PIN, OUTPUT);
    pinMode(PIR_PIN, INPUT);
  lastActivityMs = millis();
  digitalWrite(BUZZER_PIN, LOW);

  pinMode(RTC_POWER_PIN, OUTPUT);
  digitalWrite(RTC_POWER_PIN, HIGH);
  delay(100);

  Wire.begin(RTC_SDA, RTC_SCL);
  rtcOk = rtc.begin();
  if (!rtcOk) {
    Serial.println("Clock chip not found");
  } else {
    DateTime compileTime(F(__DATE__), F(__TIME__));
    if (FORCE_SET_CLOCK || rtc.lostPower() || rtc.now() < compileTime) {
      rtc.adjust(compileTime + TimeSpan(CLOCK_OFFSET_SECONDS));
      Serial.println("Clock was set from the compile time");
    } else {
      Serial.println("Clock kept its own time");
    }
  }

  tft.begin();
  tft.setRotation(1);

  touchSPI.begin(T_CLK, T_DO, T_DIN, T_CS);
  ts.begin(touchSPI);
  ts.setRotation(1);

  loadTasks();
  loadHistory();
  loadCalEntries();
  loadBuzzerSetting();

  if (rtcOk) {
    DateTime now = rtc.now();
    lastAlertDateKey = dateKey(now.year(), now.month(), now.day());
    int nowMin = now.hour() * 60 + now.minute();
    for (int i = 0; i < numTasks; i++) {
      if (nowMin >= taskStart[i]) taskReminderShown[i] = true;
            if (nowMin > taskStart[i]) taskStartAlertShown[i] = true;
      if (nowMin >= taskEnd[i]) taskEndAlertShown[i] = true;
    }
  }
}

int todayKey() {
  DateTime n = rtcOk ? rtc.now() : DateTime(F(__DATE__), F(__TIME__));
  return dateKey(n.year(), n.month(), n.day());
}

bool taskMissedByNow(int i, DateTime now) {
  int d = taskDate[i];
  if (d == 0) return false;
  DateTime startTime(d / 10000, (d / 100) % 100, d % 100,
                     taskStart[i] / 60, taskStart[i] % 60, 0);
  DateTime deadline = startTime + TimeSpan((int32_t)MISSED_AFTER_MIN * 60);
  return now.unixtime() >= deadline.unixtime();
}

void afterTaskMarked(int taskIndex, bool done) {
  if (taskImportant[taskIndex]) {
    recordTaskHistory(taskIndex, done);
  }
  drawnScreen = -1;
}



void checkMissedTasks(DateTime now) {
  if (popupBusy()) return;

  int todayK = dateKey(now.year(), now.month(), now.day());
  bool changed = false;

  for (int i = numTasks - 1; i >= 0; i--) {
    bool removeIt = false;
    if (taskDone[i]) {
      if (taskDate[i] != 0 && taskDate[i] < todayK) removeIt = true;
    } else if (taskMissedByNow(i, now)) {
      if (taskImportant[i]) {
        recordTaskHistory(i, false);
      }
      removeIt = true;
    }
    if (removeIt) {
      deleteTask(i);
      changed = true;
    }
  }

  if (changed) {
    saveTasks();
    drawnScreen = -1;
  }
}


bool popupBusy() {
  return timerOpen || popupOpen || addOpen || reminderPopupOpen ||
         endAlertPopupOpen || calReminderPopupOpen || calPopupOpen ||
         saveHistoryPopupOpen || startAlertPopupOpen || laterOpen ||
         alarmRingOpen || breakSetupOpen || breakChoiceOpen ||
         breakRunning || breakOverOpen;
}




void wakeScreen() {
  lastActivityMs = millis();
  if (!screenOn) {
    screenOn = true;
    digitalWrite(BACKLIGHT_PIN, HIGH);
  }
}

void updateScreenSleep() {
  if (!SCREEN_SLEEP_ENABLED) return;

  if (digitalRead(PIR_PIN) == HIGH) {
    wakeScreen();
    return;
  }

  if (popupBusy()) {
    lastActivityMs = millis();
    return;
  }

  if (screenOn && millis() - lastActivityMs >= SCREEN_TIMEOUT_MS) {
    screenOn = false;
    digitalWrite(BACKLIGHT_PIN, LOW);
  }
}

void showStartAlertPopup(int i) {
  tft.fillRect(35, 60, 250, 150, ILI9341_BLACK);
  tft.drawRect(35, 60, 250, 150, ILI9341_WHITE);
  tft.setFont();
  tft.setTextColor(ILI9341_WHITE);
  tft.setTextSize(2);
  tft.setCursor(45, 70);
  tft.print("Time to start");
  tft.setCursor(45, 100);
  tft.print(taskNames[i]);
  tft.setTextSize(1);
  tft.setCursor(45, 130);
  tft.print("Scheduled: ");
  printTime(taskStart[i]);

  drawButton(42, 165, 70, 32, "Start");
  drawButton(121, 165, 78, 32, "Snooze");
  drawButton(208, 165, 70, 32, "Ignore");
}

void showLaterScreen() {
  tft.fillScreen(ILI9341_BLACK);
  tft.setFont();
  tft.setTextColor(ILI9341_WHITE);
  tft.setTextSize(2);
  tft.setCursor(5, 5);
  tft.print("Remind me in");

  tft.setTextSize(1);
  tft.setCursor(5, 30);
  if (startAlertTask >= 0) tft.print(taskNames[startAlertTask]);

  char buf[16];
  if (laterMinutes < 60) {
    snprintf(buf, sizeof(buf), "%d min", laterMinutes);
  } else if (laterMinutes % 60 == 0) {
    snprintf(buf, sizeof(buf), "%d h", laterMinutes / 60);
  } else {
    snprintf(buf, sizeof(buf), "%dh %dm", laterMinutes / 60, laterMinutes % 60);
  }
  tft.setTextSize(3);
  int w = strlen(buf) * 18;
  tft.setCursor((320 - w) / 2, 52);
  tft.print(buf);

  const char* labels[6] = {"-1h", "-15", "-5", "+5", "+15", "+1h"};
  for (int i = 0; i < 6; i++) {
    drawButton(11 + i * 50, 100, 46, 40, labels[i]);
  }

  if (rtcOk) {
    DateTime now = rtc.now();
    int at = now.hour() * 60 + now.minute() + laterMinutes;
    if (at > 1439) at = 1439;
    tft.setTextSize(1);
    tft.setTextColor(ILI9341_WHITE);
    tft.setCursor(8, 155);
    tft.print("Reminds at ");
    printTime(at);
  }

  drawButton(14, 190, 120, 36, "Back");
  drawButton(186, 190, 120, 36, "Save");
}

void openStartAlert(int i) {
  startAlertTask = i;
  startAlertPopupOpen = true;
  wakeScreen();
  for (int ring = 0; ring < 3; ring++) {
    beep();
    delay(250);
  }
  showStartAlertPopup(i);
}






void changeScreen(int newScreen) {
  currentScreen = newScreen;
}

void beep() {
  if (!buzzerEnabled) return;
  for (int i = 0; i < 300; i++) {
    digitalWrite(BUZZER_PIN, HIGH);
    delayMicroseconds(250);
    digitalWrite(BUZZER_PIN, LOW);
    delayMicroseconds(250);
  }
}

void printTime(int minutes) {
  int h = (minutes / 60) % 24;
  int m = minutes % 60;
  int h12 = h % 12;
  if (h12 == 0) {
    h12 = 12;
  }
  tft.print(h12);
  tft.print(":");
  if (m < 10) {
    tft.print("0");
  }
  tft.print(m);
  tft.print(h < 12 ? " AM" : " PM");
}

void drawButton(int x, int y, int w, int h, const char* label) {
  tft.drawRect(x, y, w, h, ILI9341_WHITE);
  int textW = strlen(label) * 12;
  tft.setTextSize(2);
  tft.setTextColor(ILI9341_WHITE);
  tft.setCursor(x + (w - textW) / 2, y + (h - 16) / 2);
  tft.print(label);
}

int lastSoonMask = 0;

int soonMask() {
  if (!rtcOk) return 0;
  DateTime now = rtc.now();
  int nowMin = now.hour() * 60 + now.minute();
  int mask = 0;
  for (int i = 0; i < numTasks; i++) {
    if (!taskDone[i] && nowMin >= taskStart[i] - REMINDER_LEAD_MIN && nowMin < taskStart[i]) {
      mask |= (1 << i);
    }
    if (!taskDone[i] && !taskPaused[i] && !taskStarted[i] &&
        minutesSinceTaskDay(i, now) >= taskEnd[i]) {
      mask |= (1 << (i + 8));
    }
  }
  return mask;
}




void showHomeScreen() {
  tft.fillScreen(ILI9341_BLACK);
  tft.setTextColor(ILI9341_WHITE);

  tft.setTextSize(1);
  tft.setFont(&FreeSans9pt7b);
  tft.setCursor(5, 18);
  tft.print("Settings");
  tft.setFont();
  tft.setTextSize(2);
  tft.setCursor(136, 5);
  tft.print("Home");

  tft.setTextSize(1);
  tft.setFont(&FreeSans9pt7b);
  tft.setCursor(222, 18);
  int tomorrowK = 0;
  if (rtcOk) {
    DateTime now = rtc.now();
    lastDrawnDay = now.day();
    tft.print(now.month());
    tft.print("-");
    tft.print(now.day());
    tft.print("-");
    tft.print(now.year());
    DateTime tmr = now + TimeSpan(1, 0, 0, 0);
    tomorrowK = dateKey(tmr.year(), tmr.month(), tmr.day());
  } else {
    tft.print("no clock");
  }
  tft.setFont();
  tft.setTextSize(2);

  tft.setCursor(5, 45);
  tft.print("Today's Tasks");
  tft.setCursor(220, 45);
  tft.print("Progress");

  if (numTasks == 0) {
    tft.setTextSize(1);
    tft.setCursor(5, 80);
    tft.print("No tasks yet - tap + to add one");
    tft.setTextSize(2);
  }

  int mask = soonMask();
  lastSoonMask = mask;

  for (int i = 0; i < numTasks; i++) {
    int y = 75 + i * 28;
    bool soon = (mask & (1 << i)) != 0;
    bool missed = (mask & (1 << (i + 8))) != 0;
    tft.setTextColor(soon ? ILI9341_YELLOW : ILI9341_WHITE);
    tft.setCursor(5, y);
    tft.print(taskNames[i]);
    if (soon) {
      tft.setCursor(5 + strlen(taskNames[i]) * 12 + 8, y);
      tft.print("!");
    }

    const char* tagFull = "";
    const char* tagShort = "";
    uint16_t tagColor = ILI9341_WHITE;
    if (taskDone[i]) {
      tagFull = "DONE";
      tagShort = "DONE";
      tagColor = ILI9341_GREEN;
    } else if (taskPaused[i] || taskStarted[i]) {
      tagFull = "INCOMPLETE";
      tagShort = "INCOMP";
      tagColor = ILI9341_YELLOW;
    } else if (tomorrowK != 0 && taskDate[i] == tomorrowK) {
      tagFull = "tomorrow";
      tagShort = "tmrw";
      tagColor = ILI9341_CYAN;
    } else if (missed) {
      tagFull = "MISSED";
      tagShort = "MISSED";
      tagColor = ILI9341_RED;
    }
    if (tagFull[0] != 0) {
      int nameEnd = 5 + strlen(taskNames[i]) * 12 + 8;
      const char* tag = tagFull;
      if (nameEnd + (int)strlen(tagFull) * 6 > 232) tag = tagShort;
      int tx = nameEnd;
      if (tx + (int)strlen(tag) * 6 > 232) tx = 232 - (int)strlen(tag) * 6;
      tft.setTextSize(1);
      tft.setTextColor(tagColor);
      tft.setCursor(tx, y + 4);
      tft.print(tag);
      tft.setTextSize(2);
    }

    if (taskImportant[i]) {
      tft.setTextColor(ILI9341_ORANGE);
      tft.setCursor(236, y);
      tft.print("*");
    }
    tft.setTextColor(ILI9341_WHITE);
    if (taskDone[i]) {
      int w = strlen(taskNames[i]) * 12;
      tft.drawFastHLine(5, y + 7, w, ILI9341_WHITE);
      tft.drawFastHLine(5, y + 8, w, ILI9341_WHITE);
    }
  }

  int segH = 28;
  for (int i = 0; i < numTasks; i++) {
    int y = 70 + i * segH;
    if (taskDone[i]) {
      tft.fillRect(254, y, segH, segH, ILI9341_LIGHTGREY);
    }
    tft.drawRect(254, y, segH, segH, ILI9341_WHITE);
  }

  tft.drawRect(5, 210, 36, 28, ILI9341_WHITE);
  tft.setCursor(17, 216);
  tft.print("+");

  ensureStatsLoaded();
  tft.setTextSize(1);
  tft.setTextColor(ILI9341_WHITE);
  tft.setCursor(60, 222);
  tft.print("Focus today: ");
  tft.print(statFocusSec / 60);
  tft.print("m");
  tft.setTextSize(2);

  tft.setFont(&FreeSans9pt7b);
  tft.setTextSize(1);
  tft.setCursor(256, 234);
  tft.print("Battery");
  tft.setFont();
}







void showNotificationsScreen() {
  tft.fillScreen(ILI9341_BLACK);
  tft.setFont();
  tft.setTextColor(ILI9341_WHITE);
  tft.setTextSize(2);

  tft.setCursor(5, 5);
  tft.print("Notifications");
  tft.setCursor(266, 5);
  tft.print("Back");

  tft.setTextSize(1);
  tft.setCursor(25, 55);
  tft.print("Notification sound");
  tft.setTextSize(2);
  drawButton(25, 85, 270, 48, buzzerEnabled ? "Sound: ON" : "Sound: OFF");

  tft.setTextSize(1);
  tft.setCursor(25, 143);
  tft.print("Remind me before a task starts");

  const int leads[3] = {5, 10, 15};
  for (int i = 0; i < 3; i++) {
    int bx = 25 + i * 93;
    char label[8];
    snprintf(label, sizeof(label), "%d min", leads[i]);
    tft.drawRect(bx, 160, 84, 40,
                 REMINDER_LEAD_MIN == leads[i] ? ILI9341_YELLOW : ILI9341_WHITE);
    tft.setTextColor(REMINDER_LEAD_MIN == leads[i] ? ILI9341_YELLOW : ILI9341_WHITE);
    tft.setTextSize(1);
    int textW = strlen(label) * 6;
    tft.setCursor(bx + (84 - textW) / 2, 176);
    tft.print(label);
  }

  tft.setTextColor(ILI9341_WHITE);
  tft.setTextSize(1);
  tft.setCursor(25, 215);
  tft.print("Choose how early FocusBox should remind you.");
  tft.setTextSize(2);
}

void showSettingsScreen() {
  tft.fillScreen(ILI9341_BLACK);
  tft.setFont();
  tft.setTextColor(ILI9341_WHITE);
  tft.setTextSize(2);
  tft.setCursor(5, 5);
  tft.print("Settings");
  tft.setCursor(266, 5);
  tft.print("Back");

  const char* items[7] = {"Calendar", "Alarm", "Notifications", "Device",
                          "About", "Task History", "Focus Stats"};
  for (int i = 0; i < 7; i++) {
    drawButton(10, 32 + i * 28, 300, 26, items[i]);
  }
}

void showHistoryScreen() {
  tft.fillScreen(ILI9341_BLACK);
  tft.setFont();
  tft.setTextColor(ILI9341_WHITE);
  tft.setTextSize(2);
  tft.setCursor(5, 5);
  tft.print("Task History");
  tft.setCursor(266, 5);
  tft.print("Back");

  tft.drawRect(178, 2, 68, 28, historyResetConfirm ? ILI9341_RED : ILI9341_WHITE);
  tft.setTextColor(historyResetConfirm ? ILI9341_RED : ILI9341_WHITE);
  tft.setCursor(182, 8);
  tft.print(historyResetConfirm ? "Sure?" : "Reset");
  tft.setTextColor(ILI9341_WHITE);

  if (historyCount == 0) {
    tft.setTextSize(1);
    tft.setCursor(12, 65);
    tft.print("No history yet.");
    tft.setCursor(12, 82);
    tft.print("Only Important tasks are saved here.");
    tft.setTextSize(2);
    return;
  }

  int pageCount = (historyCount + HISTORY_PAGE_SIZE - 1) / HISTORY_PAGE_SIZE;
  if (historyPage >= pageCount) historyPage = pageCount - 1;
  int first = historyCount - 1 - historyPage * HISTORY_PAGE_SIZE;

  for (int row = 0; row < HISTORY_PAGE_SIZE; row++) {
    int index = first - row;
    if (index < 0) break;

    int y = 38 + row * 43;
    tft.drawRect(5, y, 310, 40, ILI9341_WHITE);
    tft.setTextSize(1);
    tft.setTextColor(ILI9341_WHITE);
    tft.setCursor(11, y + 5);
    tft.print(historyNames[index]);

    int date = historyDates[index];
    char dateText[16];
    snprintf(dateText, sizeof(dateText), "%02d/%02d/%04d",
             date % 100, (date / 100) % 100, date / 10000);
    tft.setCursor(11, y + 23);
    tft.print(dateText);
    tft.print("  ");
    printTime(historyStarts[index]);
    tft.print("-");
    printTime(historyEnds[index]);

    tft.setCursor(245, y + 14);
    if (historyDone[index]) {
      tft.setTextColor(ILI9341_GREEN);
      tft.print("DONE");
    } else {
      tft.setTextColor(ILI9341_RED);
      tft.print("MISSED");
    }
  }

  int pageCountNow = (historyCount + HISTORY_PAGE_SIZE - 1) / HISTORY_PAGE_SIZE;
  tft.setTextColor(ILI9341_WHITE);
  tft.setTextSize(1);
  tft.setCursor(135, 222);
  tft.print("Page ");
  tft.print(historyPage + 1);
  tft.print("/");
  tft.print(pageCountNow);
  drawButton(5, 211, 75, 27, "Prev");
  drawButton(240, 211, 75, 27, "Next");
  tft.setTextSize(2);
}
 

void showPlaceholderScreen(const char* title) {
  tft.fillScreen(ILI9341_BLACK);
  tft.setFont();
  tft.setTextColor(ILI9341_WHITE);
  tft.setTextSize(2);
  tft.setCursor(5, 5);
  tft.print(title);
  tft.setCursor(266, 5);
  tft.print("Back");
  tft.setTextSize(1);
  tft.setCursor(5, 45);
  tft.print("Nothing here yet");
  tft.setTextSize(2);
}




void showDeviceScreen() {
  tft.fillScreen(ILI9341_BLACK);
  tft.setFont();
  tft.setTextColor(ILI9341_WHITE);
  tft.setTextSize(2);
  tft.setCursor(5, 5);
  tft.print("Device");
  tft.setCursor(266, 5);
  tft.print("Back");

  char line[32];
  snprintf(line, sizeof(line), "Clock: %s", rtcOk ? "working" : "not found");
  tft.setCursor(10, 40);
  tft.print(line);
  snprintf(line, sizeof(line), "Tasks: %d of %d", numTasks, MAX_TASKS);
  tft.setCursor(10, 70);
  tft.print(line);
  snprintf(line, sizeof(line), "Calendar: %d of %d", numCal, MAX_CAL);
  tft.setCursor(10, 100);
  tft.print(line);
  snprintf(line, sizeof(line), "History: %d of %d", historyCount, MAX_HISTORY);
  tft.setCursor(10, 130);
  tft.print(line);
  snprintf(line, sizeof(line), "Buzzer: %s", buzzerEnabled ? "ON" : "OFF");
  tft.setCursor(10, 160);
  tft.print(line);
  snprintf(line, sizeof(line), "Remind: %d min before", REMINDER_LEAD_MIN);
  tft.setCursor(10, 190);
  tft.print(line);
}

void showAboutScreen() {
  tft.fillScreen(ILI9341_BLACK);
  tft.setFont();
  tft.setTextColor(ILI9341_WHITE);
  tft.setTextSize(2);
  tft.setCursor(5, 5);
  tft.print("About");
  tft.setCursor(266, 5);
  tft.print("Back");

  tft.setTextSize(3);
  tft.setCursor(88, 55);
  tft.print("FocusBox");

  tft.setTextSize(2);
  tft.setCursor(94, 100);
  tft.print("Version 1.0");

  tft.setTextSize(1);
  tft.setCursor(85, 140);
  tft.print("ESP32 productivity device");
  tft.setCursor(58, 160);
  tft.print("Built to reduce phone distractions");

  char buildText[32];
  snprintf(buildText, sizeof(buildText), "Built %s", __DATE__);
  tft.setCursor(109, 190);
  tft.print(buildText);
  tft.setTextSize(2);
}







int daysInMonth(int year, int month) {
  const int d[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  if (month == 2 && ((year % 4 == 0 && year % 100 != 0) || year % 400 == 0)) {
    return 29;
  }
  return d[month - 1];
}

const char* ordinalSuffix(int d) {
  if (d % 100 >= 11 && d % 100 <= 13) return "th";
  if (d % 10 == 1) return "st";
  if (d % 10 == 2) return "nd";
  if (d % 10 == 3) return "rd";
  return "th";
}

void openCalendar() {
  DateTime ref = rtcOk ? rtc.now() : DateTime(F(__DATE__), F(__TIME__));
  calYear = ref.year();
  calMonth = ref.month();
  calPopupOpen = false;
  changeScreen(CALENDAR_SCREEN);
}

void showCalendarScreen() {
  tft.fillScreen(ILI9341_BLACK);
  tft.setFont();
  tft.setTextColor(ILI9341_WHITE);
  tft.setTextSize(2);

  tft.drawRect(5, 2, 28, 28, ILI9341_WHITE);
  tft.setCursor(14, 8);
  tft.print("<");
  tft.drawRect(215, 2, 28, 28, ILI9341_WHITE);
  tft.setCursor(224, 8);
  tft.print(">");

  char title[24];
  snprintf(title, sizeof(title), "%s %d", monthNames[calMonth - 1], calYear);
  int titleW = strlen(title) * 12;
  tft.setCursor(36 + (176 - titleW) / 2, 8);
  tft.print(title);

  tft.setCursor(266, 8);
  tft.print("Back");

  const char* wd = "SMTWTFS";
  tft.setTextSize(1);
  for (int c = 0; c < 7; c++) {
    tft.setCursor(2 + c * 45 + 20, 38);
    tft.print(wd[c]);
  }

  int todayKey = 0;
  if (rtcOk) {
    DateTime now = rtc.now();
    todayKey = dateKey(now.year(), now.month(), now.day());
  }

  int firstDay = DateTime(calYear, calMonth, 1).dayOfTheWeek();
  int dim = daysInMonth(calYear, calMonth);
  tft.setTextSize(2);
  for (int day = 1; day <= dim; day++) {
    int index = firstDay + day - 1;
    int row = index / 7;
    int col = index % 7;
    int x = 2 + col * 45;
    int y = 50 + row * 31;

    int key = dateKey(calYear, calMonth, day);
    if (findCalEntry(key) >= 0) {
      tft.fillRect(x + 1, y + 1, 43, 29, ILI9341_BLUE);
    }
    tft.drawRect(x, y, 45, 31, ILI9341_WHITE);
    if (key == todayKey) {
      tft.drawRect(x + 2, y + 2, 41, 27, ILI9341_YELLOW);
    }

    char num[4];
    snprintf(num, sizeof(num), "%d", day);
    int numW = strlen(num) * 12;
    tft.setTextColor(ILI9341_WHITE);
    tft.setCursor(x + (45 - numW) / 2, y + 8);
    tft.print(num);
  }
}

void drawDaysRow(int y, int days) {
  tft.setFont(&FreeSans9pt7b);
  tft.setTextSize(1);
  tft.setTextColor(ILI9341_WHITE);

  tft.setCursor(8, y + 20);
  tft.print("Days");

  tft.setCursor(52, y + 20);
  if (days == 0) {
    tft.print("same day");
  } else {
    tft.print(days);
    tft.print(" before");
  }

  const char* labels[4] = {"-7", "+7", "-1", "+1"};
  for (int i = 0; i < 4; i++) {
    int bx = 150 + i * 42;
    tft.drawRect(bx, y, 38, 28, ILI9341_WHITE);
    tft.setCursor(bx + 10, y + 19);
    tft.print(labels[i]);
  }

  tft.setFont();
  tft.setTextSize(2);
}

void showCalReminderScreen() {
  tft.fillScreen(ILI9341_BLACK);
  tft.setFont();
  tft.setTextColor(ILI9341_WHITE);
  tft.setTextSize(2);
  tft.setCursor(5, 5);
  tft.print("Reminder");
  tft.setCursor(296, 5);
  tft.print("X");

  char buf[40];
  snprintf(buf, sizeof(buf), "For %s %d%s, %d", monthNames[calMonth - 1], calPopupDay, ordinalSuffix(calPopupDay), calYear);
  tft.setTextSize(1);
  tft.setCursor(5, 38);
  tft.print(buf);

    drawDaysRow(65, calRemDaysTemp);
  drawTimeRow(105, "Time", calRemTemp);

  DateTime remDate = DateTime(calYear, calMonth, calPopupDay) - TimeSpan(calRemDaysTemp, 0, 0, 0);
  snprintf(buf, sizeof(buf), "Reminds on %s %d, %d", monthNames[remDate.month() - 1], remDate.day(), remDate.year());
  tft.setTextSize(1);
  tft.setTextColor(ILI9341_WHITE);
  tft.setCursor(8, 172);
  tft.print(buf);
  tft.setTextSize(2);

  drawButton(14, 190, 120, 36, "Clear");
  drawButton(186, 190, 120, 36, "Save");
}

void showCalendarDayPopup(int day) {
  loadEntryIntoPopup(day);

  tft.fillRect(20, 45, 280, 165, ILI9341_BLACK);
  tft.drawRect(20, 45, 280, 165, ILI9341_WHITE);
  tft.setTextColor(ILI9341_WHITE);

  char buf[32];
  snprintf(buf, sizeof(buf), "%s %d%s, %d", monthNames[calMonth - 1], day, ordinalSuffix(day), calYear);
  tft.setFont(&FreeSans9pt7b);
  tft.setTextSize(1);
  tft.setCursor(30, 68);
  tft.print(buf);
  tft.setFont();

  tft.setTextSize(2);
  tft.setCursor(274, 52);
  tft.print("X");

  drawButton(30, 82, 260, 32, calNameLen > 0 ? calName : "Task name");

  char rem[32];
  if (calReminder >= 0) {
    int h = calReminder / 60;
    int m = calReminder % 60;
    int h12 = h % 12;
    if (h12 == 0) {
      h12 = 12;
    }
    if (calRemDays == 0) {
      snprintf(rem, sizeof(rem), "same day %d:%02d %s", h12, m, h < 12 ? "AM" : "PM");
    } else {
      snprintf(rem, sizeof(rem), "%dd before %d:%02d %s", calRemDays, h12, m, h < 12 ? "AM" : "PM");
    }
  } else {
    snprintf(rem, sizeof(rem), "Reminder");
  }
  drawButton(30, 122, 260, 32, rem);

  drawButton(30, 162, 125, 32, calInfoLen > 0 ? "Edit note" : "More info");
  drawButton(165, 162, 125, 32, "Delete");

  if (calInfoLen > 0) {
    tft.setTextSize(1);
    tft.setCursor(30, 198);
    tft.print("Note: ");
    tft.print(calInfo);
    tft.setTextSize(2);
  }
}

void showAddTaskScreen() {
  // Add task screen code will be here
}

void showTaskPopup(int i) {
  tft.fillRect(35, 60, 250, 170, ILI9341_BLACK);
  tft.drawRect(35, 60, 250, 170, ILI9341_WHITE);

  tft.setFont();
  tft.setTextColor(ILI9341_WHITE);
  tft.setTextSize(2);

  tft.setCursor(45, 70);
  tft.print(taskNames[i]);
  tft.setCursor(262, 70);
  tft.print("X");

  tft.setTextSize(1);
  tft.setCursor(45, 95);
  printTime(taskStart[i]);
  tft.print(" - ");
  printTime(taskEnd[i]);
  if (taskPaused[i]) {
    tft.setTextColor(ILI9341_YELLOW);
    tft.print("  INCOMPLETE ");
    tft.print(unpackMainSec(taskElapsedSec[i]) / 60);
    tft.print("m");
    tft.setTextColor(ILI9341_WHITE);
  }

  drawButton(45, 110, 230, 32, taskPaused[i] ? "Resume" : "Start");
  drawButton(45, 150, 110, 32, "Done");
  drawButton(165, 150, 110, 32, "Not done");

  if (confirmDelete) {
    tft.drawRect(45, 190, 230, 32, ILI9341_RED);
    tft.setTextColor(ILI9341_RED);
    tft.setTextSize(2);
    tft.setCursor(76, 198);
    tft.print("Confirm delete");
    tft.setTextColor(ILI9341_WHITE);
  } else {
    drawButton(45, 190, 230, 32, "Delete");
  }
}




void showSaveHistoryPopup() {
  tft.fillRect(35, 75, 250, 120, ILI9341_BLACK);
  tft.drawRect(35, 75, 250, 120, ILI9341_WHITE);

  tft.setFont();
  tft.setTextColor(ILI9341_WHITE);
  tft.setTextSize(2);

  tft.setCursor(45, 85);
  tft.print("Save to History?");

  tft.setCursor(265, 85);
  tft.print("X");

  tft.setTextSize(1);
  tft.setCursor(48, 115);
  tft.print("Keep a record of this task?");

  drawButton(75, 145, 170, 36, "Save");
}



void showReminderPopup(int i, int nowMin) {
  tft.fillRect(35, 60, 250, 170, ILI9341_BLACK);
  tft.drawRect(35, 60, 250, 170, ILI9341_WHITE);

  tft.setFont();
  tft.setTextColor(ILI9341_WHITE);
  tft.setTextSize(2);
  tft.setCursor(45, 72);
  tft.print("Upcoming task");
  tft.setCursor(45, 100);
  tft.print(taskNames[i]);

  tft.setTextSize(1);
  tft.setCursor(45, 130);
  tft.print("Starts at ");
  printTime(taskStart[i]);

 int minsLeft = taskStart[i] - nowMin;
  tft.setCursor(45, 148);
  tft.print("Starts in ");
  tft.print(minsLeft);
  tft.print(minsLeft == 1 ? " minute" : " minutes");

  drawButton(105, 183, 110, 32, "OK");
}
 

void showTaskEndAlertPopup(int i) {
  tft.fillRect(35, 60, 250, 150, ILI9341_BLACK);
  tft.drawRect(35, 60, 250, 150, ILI9341_WHITE);
  tft.setFont();
  tft.setTextColor(ILI9341_WHITE);
  tft.setTextSize(2);
  tft.setCursor(48, 78);
  tft.print("Task time ended");
  tft.setTextSize(1);
  tft.setCursor(48, 112);
  tft.print(taskNames[i]);
  tft.setCursor(48, 132);
  tft.print("The planned end time has passed.");
  drawButton(105, 160, 110, 32, "OK");
}

void showCalendarAlertPopup(int i) {
  tft.fillRect(35, 60, 250, 150, ILI9341_BLACK);
  tft.drawRect(35, 60, 250, 150, ILI9341_WHITE);
  tft.setFont();
  tft.setTextColor(ILI9341_WHITE);
  tft.setTextSize(2);
  tft.setCursor(48, 78);
  tft.print("Calendar reminder");
  tft.setTextSize(1);
  tft.setCursor(48, 112);
  tft.print(calNames[i]);
  tft.setCursor(48, 132);
  tft.print("Your calendar entry is coming up.");
  drawButton(105, 160, 110, 32, "OK");
}



void checkReminders(DateTime now) {
  int nowMin = now.hour() * 60 + now.minute();
  int todayK = dateKey(now.year(), now.month(), now.day());

  if (todayK != lastAlertDateKey) {
    lastAlertDateKey = todayK;
    for (int i = 0; i < numTasks; i++) {
      taskSnoozeAt[i] = 0;
      if (taskDate[i] == todayK) {
        taskReminderShown[i] = false;
        taskEndAlertShown[i] = false;
        taskStartAlertShown[i] = false;
      }
    }
  }

  if (popupBusy()) {
    return;
  }

  for (int i = 0; i < numTasks; i++) {
    if (taskDone[i] || taskReminderShown[i]) continue;
    long r = minutesSinceTaskDay(i, now);
    if (r >= taskStart[i] - REMINDER_LEAD_MIN && r < taskStart[i]) {
      taskReminderShown[i] = true;
      reminderTask = i;
      reminderPopupOpen = true;
      wakeScreen();
      beep();
      delay(150);
      beep();
      showReminderPopup(i, (int)r);
      return;
    }
  }

  for (int i = 0; i < numTasks; i++) {
    if (taskDone[i] || taskStartAlertShown[i]) continue;
    long r = minutesSinceTaskDay(i, now);
    if (r >= taskStart[i] && r < taskEnd[i]) {
      taskStartAlertShown[i] = true;
      openStartAlert(i);
      return;
    }
  }

  for (int i = 0; i < numTasks; i++) {
    if (taskDone[i] || taskSnoozeAt[i] <= 0) continue;
    if (nowMin >= taskSnoozeAt[i]) {
      taskSnoozeAt[i] = 0;
      openStartAlert(i);
      return;
    }
  }

  for (int i = 0; i < numTasks; i++) {
    if (taskDone[i] || taskEndAlertShown[i]) continue;
    long r = minutesSinceTaskDay(i, now);
    if (r < taskEnd[i]) continue;
    taskEndAlertShown[i] = true;
    if (taskImportant[i] && !taskPaused[i]) {
      recordTaskHistory(i, false);
    }
    
    endAlertTask = i;
    endAlertPopupOpen = true;
    wakeScreen();
    for (int ring = 0; ring < 3; ring++) {
      beep();
      delay(250);
    }
    showTaskEndAlertPopup(i);
    return;
  }

  for (int i = 0; i < numCal; i++) {
    if (calFired[i] || calRems[i] < 0) continue;
    int eventYear = calDate[i] / 10000;
    int eventMonth = (calDate[i] / 100) % 100;
    int eventDay = calDate[i] % 100;
    DateTime eventDate(eventYear, eventMonth, eventDay);
    DateTime reminderDate = eventDate - TimeSpan(calRemDaysList[i], 0, 0, 0);
    if (dateKey(reminderDate.year(), reminderDate.month(), reminderDate.day()) == todayK &&
        nowMin >= calRems[i]) {
      calFired[i] = true;
      saveCalEntries();
      calAlertIndex = i;
      calReminderPopupOpen = true;
      wakeScreen();
      for (int ring = 0; ring < 3; ring++) {
        beep();
        delay(250);
      }
      showCalendarAlertPopup(i);
      return;
    }
  }
}


void drawTimerCounter(long sec) {
  tft.fillRect(0, 70, 320, 44, ILI9341_BLACK);
  int h = sec / 3600;
  int m = (sec % 3600) / 60;
  int s = sec % 60;
  char buf[12];
  if (h > 0) {
    snprintf(buf, sizeof(buf), "%d:%02d:%02d", h, m, s);
  } else {
    snprintf(buf, sizeof(buf), "%02d:%02d", m, s);
  }
  tft.setFont();
  tft.setTextSize(4);
  tft.setTextColor(ILI9341_WHITE);
  int w = strlen(buf) * 24;
  tft.setCursor((320 - w) / 2, 78);
  tft.print(buf);

  tft.fillRect(0, 125, 320, 20, ILI9341_BLACK);
  tft.setTextSize(1);
  tft.setTextColor(awayNow ? ILI9341_ORANGE : ILI9341_WHITE);
  tft.setCursor(10, 130);
  long a = awayTotalSec();
  tft.print("Away: ");
  tft.print(a / 60);
  tft.print("m ");
  tft.print(a % 60);
  tft.print("s");
  if (awayCount > 0) {
    tft.print("  (");
    tft.print(awayCount);
    tft.print("x)");
  }
  if (awayNow) tft.print("  - away now");
  tft.setTextColor(ILI9341_WHITE);
  tft.setTextSize(2);
}


void showTimerScreen() {
  tft.fillScreen(ILI9341_BLACK);
  tft.setFont();
  tft.setTextColor(ILI9341_WHITE);
  tft.setTextSize(2);
  tft.setCursor(5, 5);
  tft.print(taskNames[timerTask]);

  if (timerPhase == 2) {
    tft.setTextColor(ILI9341_RED);
    tft.setCursor(5, 35);
    tft.print("Extra time");
    tft.setTextColor(ILI9341_WHITE);
    drawButton(100, 150, 120, 32, "Pause");
    drawButton(14, 190, 140, 36, "Done");
    drawButton(166, 190, 140, 36, "Not done");
  } else {
    tft.setTextSize(1);
    tft.setCursor(5, 38);
    tft.print("Planned end ");
    printTime(taskEnd[timerTask]);
    if (breaksOn) {
      tft.setCursor(150, 38);
      tft.print("Break every ");
      tft.print(studyMinutes);
      tft.print(" min");
    }
    tft.setTextSize(2);
    drawButton(100, 190, 120, 36, "Pause");
  }
  lastShownSec = -1;
}



void showPausedScreen() {
  tft.fillScreen(ILI9341_BLACK);
  tft.setFont();
  tft.setTextColor(ILI9341_WHITE);
  tft.setTextSize(2);

  tft.setCursor(5, 5);
  tft.print(taskNames[timerTask]);

  tft.setTextColor(ILI9341_YELLOW);
  tft.setCursor(5, 38);
  tft.print("PAUSED");

  tft.setTextColor(ILI9341_WHITE);

 drawButton(10, 190, 90, 36, "Resume");
drawButton(108, 190, 70, 36, "Done");
drawButton(186, 190, 124, 36, "Incomplete");

  lastShownSec = -1;
}


void showEndPrompt() {
  tft.fillScreen(ILI9341_BLACK);
  tft.setFont();
  tft.setTextColor(ILI9341_WHITE);
  tft.setTextSize(2);
  tft.setCursor(5, 5);
  tft.print(taskNames[timerTask]);
  tft.setCursor(5, 35);
  tft.print("Time's up!");
  drawButton(60, 70, 200, 36, "Done");
  drawButton(60, 115, 200, 36, "Not done");
  drawButton(60, 160, 200, 36, "More time");
}

bool plannedEndReached() {
  unsigned long elapsed = (millis() - timerStartMs) / 1000;
  if (TEST_SHORT_RING) {
    return elapsed >= (unsigned long)TEST_RING_SECONDS;
  }
  if (rtcOk) {
    DateTime now = rtc.now();
    return secondsSinceTaskDay(timerTask, now) >= taskEnd[timerTask] * 60L;
  }
  return elapsed >= (unsigned long)(taskEnd[timerTask] - taskStart[timerTask]) * 60UL;
}

const long ELAPSED_PACK = 100000L;

int packElapsedSec(long mainSec, long extraSec) {
  if (mainSec > 99999) mainSec = 99999;
  if (extraSec > 21000) extraSec = 21000;
  return (int)(extraSec * ELAPSED_PACK + mainSec);
}

long unpackMainSec(int v) {
  return v % ELAPSED_PACK;
}

long unpackExtraSec(int v) {
  return v / ELAPSED_PACK;
}

void restoreClockAfterPause() {
  unsigned long now = millis();
  timerStartMs = now - pausedActiveMs;
  if (timerPhase == 2) {
    extraStartMs = now - pausedExtraMs;
  }
  awaySession = timerStartMs;
  lastPresenceMs = now;
}

void pauseTimer() {
  unsigned long now = millis();
  pausedActiveMs = now - timerStartMs;
  pausedExtraMs = (timerPhase == 2) ? (now - extraStartMs) : 0;
  pauseStartedMs = now;
  if (awayNow) {
    awayTotalMs += now - awayStartMs;
    awayNow = false;
  }
  timerPaused = true;
  showPausedScreen();
}


void startTimer(int index) {
  if (taskPaused[index]) {          // resuming a paused task: no setup, no breaks
    startTimerNow(index, false, 0);
    return;
  }
  breakSetupTask = index;
  breakSetupOpen = true;
  showBreakSetupScreen();
}

void startTimerNow(int index, bool withBreaks, int studyMin) {
  timerTask = index;
  timerOpen = true;
  timerPaused = false;
  timerPhase = 0;

  long savedMain = 0;
  long savedExtra = 0;
  if (taskPaused[index]) {
    savedMain = unpackMainSec(taskElapsedSec[index]);
    savedExtra = unpackExtraSec(taskElapsedSec[index]);
  }

  timerStartMs = millis() - (unsigned long)savedMain * 1000UL;

  taskPaused[index] = false;
  taskStarted[index] = true;
  taskElapsedSec[index] = 0;
  saveTasks();

  taskReminderShown[index] = true;
  taskStartAlertShown[index] = true;
  taskSnoozeAt[index] = 0;

  if (rtcOk) {
    DateTime now = rtc.now();
    Serial.print("RTC time: ");
    Serial.print(now.hour());
    Serial.print(":");
    Serial.println(now.minute());
    Serial.print("Task end (minutes): ");
    Serial.println(taskEnd[index]);
  } else {
    Serial.println("RTC not detected");
  }

  if (!TEST_SHORT_RING && plannedEndReached()) {
    timerPhase = 2;
    extraStartMs = millis() - (unsigned long)savedExtra * 1000UL;
  }

  breaksOn = withBreaks && timerPhase == 0;
  studyMinutes = studyMin;
  breakDueAtMs = (unsigned long)studyMin * MIN_MS;
  breakChoiceOpen = false;
  breakRunning = false;
  breakOverOpen = false;

  showTimerScreen();
}




void ringEnd() {
  for (int i = 0; i < 3; i++) {
    beep();
    delay(250);
  }
  timerPhase = 1;
  showEndPrompt();
}

void finishTimer(bool done) {
  endFocusSession();
  taskDone[timerTask] = done;
  taskPaused[timerTask] = false;
  taskElapsedSec[timerTask] = 0;
  taskEndAlertShown[timerTask] = true;
  saveTasks();

  if (done) {
    beep();
  }

  int t = timerTask;
  timerOpen = false;
  afterTaskMarked(t, done);
}

void runTimer() {
  if (timerPaused) {
    long sec = (millis() - pauseStartedMs) / 1000UL;

    if (sec != lastShownSec) {
      lastShownSec = sec;
      drawTimerCounter(sec);
    }
    return;
  }

  if (timerPhase == 1) {
    return;
  }

  if (breakChoiceOpen || breakRunning || breakOverOpen) {
    return;   // the break screens are handled by runBreaks()
  }

  unsigned long startMs = (timerPhase == 2) ? extraStartMs : timerStartMs;
  long sec = (millis() - startMs) / 1000;

  if (sec != lastShownSec) {
    lastShownSec = sec;
    drawTimerCounter(sec);

    if (timerPhase == 0 && plannedEndReached()) {
      ringEnd();
    } else if (timerPhase == 0 && breaksOn &&
               millis() - timerStartMs >= breakDueAtMs) {
      startBreakChoice();
    }
  }
}


void drawKey(int x, int y, int w, const char* label) {
  tft.drawRect(x, y, w, 30, ILI9341_WHITE);
  int textW = strlen(label) * 12;
  tft.setCursor(x + (w - textW) / 2, y + 7);
  tft.print(label);
}

void updateNameField() {
  tft.fillRect(6, 29, 308, 28, ILI9341_BLACK);
  tft.setTextSize(2);
  tft.setTextColor(ILI9341_WHITE);
  tft.setCursor(10, 35);
  tft.print(newName);
}



void showNameScreen() {
  tft.fillScreen(ILI9341_BLACK);
  tft.setFont();
  tft.setTextSize(2);
  tft.setTextColor(ILI9341_WHITE);

  tft.setCursor(5, 5);
  tft.print("Task name");
  tft.setCursor(296, 5);
  tft.print("X");

  if (addOpen) drawSaveNameBox();

  tft.drawRect(5, 28, 310, 30, ILI9341_WHITE);
  updateNameField();

  for (int r = 0; r < 4; r++) {
    for (int i = 0; kbRows[r][i] != 0; i++) {
      char s[2] = {kbRows[r][i], 0};
      drawKey(kbX[r] + i * 32, 62 + r * 34, 30, s);
    }
  }
  drawKey(274, 164, 44, "<");

  drawKey(4, 198, 168, "SPACE");
  drawKey(176, 198, 140, "Save");
}





void drawTimeRow(int y, const char* label, int value) {
  tft.setFont(&FreeSans9pt7b);
  tft.setTextSize(1);
  tft.setTextColor(ILI9341_WHITE);

  tft.setCursor(8, y + 20);
  tft.print(label);

  int h = (value / 60) % 24;
  int m = value % 60;
  int h12 = h % 12;

  if (h12 == 0) {
    h12 = 12;
  }

  tft.setCursor(52, y + 20);
  tft.print(h12);
  tft.print(":");

  if (m < 10) {
    tft.print("0");
  }

  tft.print(m);
  tft.print(h < 12 ? " AM" : " PM");

  const char* labels[4] = {"-1h", "+1h", "-15", "+15"};

  for (int i = 0; i < 4; i++) {
    int bx = 150 + i * 42;

    tft.drawRect(bx, y, 38, 28, ILI9341_WHITE);
    int textX = bx + 10;

    if (i == 1 || i == 3) {
      textX -= 4;
    }

    tft.setCursor(textX, y + 19);
    tft.print(labels[i]);
  }

  tft.drawRect(234, y + 32, 38, 28, ILI9341_WHITE);
  tft.setCursor(246, y + 51);
  tft.print("-5");
  tft.drawRect(276, y + 32, 38, 28, ILI9341_WHITE);
  tft.setCursor(286, y + 51);
  tft.print("+5");

  tft.setFont();
  if (value >= 1440) {
    tft.setTextSize(1);
    tft.setCursor(52, y + 36);
    tft.print("next day");
  }
  tft.setTextSize(2);
}




void showTimeScreen() {
  tft.fillScreen(ILI9341_BLACK);
  tft.setFont();
  tft.setTextColor(ILI9341_WHITE);
  tft.setTextSize(2);

  tft.setCursor(5, 5);
  tft.print(newName);
  tft.setCursor(296, 5);
  tft.print("X");

  if (newImportant) {
    tft.fillRect(205, 3, 70, 24, ILI9341_WHITE);
    tft.setTextColor(ILI9341_BLACK);
  } else {
    tft.drawRect(205, 3, 70, 24, ILI9341_WHITE);
    tft.setTextColor(ILI9341_WHITE);
  }
  tft.setTextSize(1);
  tft.setCursor(214, 11);
  tft.print("Important");
  tft.setTextColor(ILI9341_WHITE);
  tft.setTextSize(2);

  drawTimeRow(40, "Start", newStart);
  drawTimeRow(106, "End", newEnd);

  if (addError) {
    tft.setTextSize(1);
    tft.setTextColor(ILI9341_RED);
    tft.setCursor(8, 172);
    tft.print("End must be after start");
    tft.setTextColor(ILI9341_WHITE);
    tft.setTextSize(2);
  }

  tft.drawRect(14, 190, 120, 36, ILI9341_WHITE);
  tft.setCursor(50, 200);
  tft.print("Back");
  tft.drawRect(186, 190, 120, 36, ILI9341_WHITE);
  tft.setCursor(222, 200);
  tft.print("Save");
}



// ===== Saved task names: storage =====
uint16_t bubbleColor(int slot) {
  switch (slot) {
    case 0: return tft.color565(255, 150, 200);  // pink
    case 1: return tft.color565(180, 130, 255);  // purple
    case 2: return tft.color565(110, 220, 120);  // green
    case 3: return tft.color565(110, 170, 255);  // blue
    case 4: return tft.color565(255, 230, 80);   // yellow
    case 5: return tft.color565(255, 100, 100);  // red
    default: return tft.color565(255, 170, 60);  // orange
  }
}

void ensureSavedNamesLoaded() {
  if (savedNamesLoaded) return;
  for (int s = 0; s < MAX_SAVED; s++) savedNames[s][0] = 0;
  prefs.begin("fbnames", false);
  for (int s = 0; s < MAX_SAVED; s++) {
    char key[8];
    snprintf(key, sizeof(key), "s%d", s);
    String n = prefs.getString(key, "");
    n.toCharArray(savedNames[s], 17);
  }
  prefs.end();
  savedNamesLoaded = true;
}

void saveSavedNames() {
  prefs.begin("fbnames", false);
  for (int s = 0; s < MAX_SAVED; s++) {
    char key[8];
    snprintf(key, sizeof(key), "s%d", s);
    prefs.putString(key, savedNames[s]);
  }
  prefs.end();
}

int savedCount() {
  int c = 0;
  for (int s = 0; s < MAX_SAVED; s++) {
    if (savedNames[s][0] != 0) c++;
  }
  return c;
}

bool addSavedName(const char* name) {
  ensureSavedNamesLoaded();
  if (name[0] == 0) return false;
  for (int s = 0; s < MAX_SAVED; s++) {
    if (strcmp(savedNames[s], name) == 0) return false;   // already saved
  }
  for (int s = 0; s < MAX_SAVED; s++) {
    if (savedNames[s][0] == 0) {                          // first free slot
      strncpy(savedNames[s], name, 16);
      savedNames[s][16] = 0;
      saveSavedNames();
      return true;
    }
  }
  return false;                                           // all 7 slots used
}

// ===== Saved task names: drawing =====
void drawSaveNameBox() {
  tft.fillRect(146, 2, 100, 26, ILI9341_BLACK);
  tft.setFont();
  tft.setTextSize(1);
  if (newSaveName) {
    tft.fillRect(150, 3, 90, 24, ILI9341_WHITE);
    tft.setTextColor(ILI9341_BLACK);
  } else {
    tft.drawRect(150, 3, 90, 24, ILI9341_WHITE);
    tft.setTextColor(ILI9341_WHITE);
  }
  tft.setCursor(168, 11);
  tft.print("Save name");
  tft.setTextColor(ILI9341_WHITE);
  tft.setTextSize(2);
}

void drawBubble(int x, int y, int slot) {
  uint16_t c = bubbleColor(slot);
  tft.fillRoundRect(x, y, 124, 30, 12, c);

  int len = strlen(savedNames[slot]);
  tft.setFont();
  tft.setTextColor(ILI9341_BLACK);
  if (len <= 9) {
    tft.setTextSize(2);
    tft.setCursor(x + (124 - len * 12) / 2, y + 8);
  } else {
    tft.setTextSize(1);
    tft.setCursor(x + (124 - len * 6) / 2, y + 11);
  }
  tft.print(savedNames[slot]);

  tft.drawRoundRect(x + 128, y, 24, 30, 8, c);
  tft.setTextColor(c);
  tft.setTextSize(2);
  tft.setCursor(x + 134, y + 8);
  tft.print("X");
  tft.setTextColor(ILI9341_WHITE);
}

void showSavedNamesScreen() {
  tft.fillScreen(ILI9341_BLACK);
  tft.setFont();
  tft.setTextColor(ILI9341_WHITE);
  tft.setTextSize(2);
  tft.setCursor(5, 5);
  tft.print("Pick a name");
  tft.setCursor(296, 5);
  tft.print("X");

  pickCount = 0;
  for (int s = 0; s < MAX_SAVED; s++) {
    if (savedNames[s][0] == 0) continue;
    pickMap[pickCount] = s;
    int x = 6 + (pickCount % 2) * 156;
    int y = 38 + (pickCount / 2) * 36;
    drawBubble(x, y, s);
    pickCount++;
  }

  drawButton(60, 192, 200, 36, "New name");
}

// ===== Saved task names: taps =====
bool handleSavedNameTaps(int x, int y) {
  if (!addOpen) return false;

  // Keyboard screen: the "Save name" box
  if (addStep == 0) {
    if (x >= 150 && x < 240 && y < 28) {
      newSaveName = !newSaveName;
      drawSaveNameBox();
      return true;
    }
    return false;
  }

  // Pick-a-name screen
  if (addStep == 2) {
    if (x >= 280 && y < 28) {            // X closes Add Task
      addOpen = false;
      drawnScreen = -1;
      return true;
    }

    for (int k = 0; k < pickCount; k++) {
      int bx = 6 + (k % 2) * 156;
      int by = 38 + (k / 2) * 36;
      if (y < by || y >= by + 30) continue;

      if (x >= bx && x < bx + 124) {     // use this name
        strncpy(newName, savedNames[pickMap[k]], 16);
        newName[16] = 0;
        newNameLen = strlen(newName);
        newSaveName = false;
        addStep = 1;
        showTimeScreen();
        return true;
      }
      if (x >= bx + 128 && x < bx + 152) {   // remove this name
        savedNames[pickMap[k]][0] = 0;
        saveSavedNames();
        if (savedCount() == 0) {
          addStep = 0;
          showNameScreen();
        } else {
          showSavedNamesScreen();
        }
        return true;
      }
    }

    if (x >= 60 && x < 260 && y >= 192 && y < 228) {   // New name
      newName[0] = 0;
      newNameLen = 0;
      addStep = 0;
      showNameScreen();
    }
    return true;
  }

  return false;
}



// ===== Alarm clock =====
void saveAlarm() {
  prefs.begin("fbalarm", false);
  prefs.putBool("on", alarmOn);
  prefs.putInt("time", alarmTime);
  prefs.end();
}

// If the alarm time already passed today, don't ring for today.
void armAlarmForToday() {
  alarmFiredDate = 0;
  if (!rtcOk) return;
  DateTime now = rtc.now();
  int nowMin = now.hour() * 60 + now.minute();
  if (nowMin >= alarmTime) {
    alarmFiredDate = dateKey(now.year(), now.month(), now.day());
  }
}

void ensureAlarmLoaded() {
  if (alarmLoaded) return;
  prefs.begin("fbalarm", false);
  alarmOn = prefs.getBool("on", false);
  alarmTime = prefs.getInt("time", 420);
  prefs.end();
  if (alarmTime < 0 || alarmTime > 1439) alarmTime = 420;
  alarmLoaded = true;
  armAlarmForToday();
}

// Same sound as beep(), but ignores the Notification sound switch.
void alarmBeep() {
  for (int i = 0; i < 500; i++) {
    digitalWrite(BUZZER_PIN, HIGH);
    delayMicroseconds(250);
    digitalWrite(BUZZER_PIN, LOW);
    delayMicroseconds(250);
  }
}

void showAlarmScreen() {
  ensureAlarmLoaded();
  tft.fillScreen(ILI9341_BLACK);
  tft.setFont();
  tft.setTextColor(ILI9341_WHITE);
  tft.setTextSize(2);
  tft.setCursor(5, 5);
  tft.print("Alarm");
  tft.setCursor(266, 5);
  tft.print("Back");

  drawTimeRow(40, "Time", alarmTime);
  drawButton(25, 115, 270, 48, alarmOn ? "Alarm: ON" : "Alarm: OFF");

  tft.setFont();
  tft.setTextColor(ILI9341_WHITE);
  tft.setTextSize(1);
  tft.setCursor(25, 180);
  tft.print("Rings every day at this time while ON.");
  tft.setCursor(25, 195);
  tft.print("Rings even if Notification sound is OFF.");
  tft.setCursor(25, 210);
  tft.print("Stop it, or snooze for 5 minutes.");
  tft.setTextSize(2);
}

void showAlarmRingPopup() {
  tft.fillScreen(ILI9341_BLACK);
  tft.setFont();
  tft.setTextColor(ILI9341_YELLOW);
  tft.setTextSize(3);
  tft.setCursor(115, 20);
  tft.print("ALARM");

  int h = (alarmTime / 60) % 24;
  int m = alarmTime % 60;
  int h12 = h % 12;
  if (h12 == 0) h12 = 12;
  char buf[12];
  snprintf(buf, sizeof(buf), "%d:%02d %s", h12, m, h < 12 ? "AM" : "PM");
  tft.setTextColor(ILI9341_WHITE);
  tft.setTextSize(4);
  int w = strlen(buf) * 24;
  tft.setCursor((320 - w) / 2, 75);
  tft.print(buf);

  drawButton(20, 160, 130, 50, "Snooze");
  drawButton(170, 160, 130, 50, "Stop");
  tft.setTextSize(1);
  tft.setCursor(20, 220);
  tft.print("Snooze rings again in 5 minutes");
  tft.setTextSize(2);
}

void startAlarmRing() {
  alarmRingOpen = true;
  alarmRingStartMs = millis();
  alarmLastBeepMs = 0;
  wakeScreen();
  showAlarmRingPopup();
}

void stopAlarm() {
  alarmRingOpen = false;
  alarmSnoozeAt = 0;
  alarmFiredDate = todayKey();
  drawnScreen = -1;
}

void snoozeAlarm() {
  int at = 0;
  if (rtcOk) {
    DateTime now = rtc.now();
    at = now.hour() * 60 + now.minute() + 5;
    if (at > 1439) at = 1439;
  }
  alarmRingOpen = false;
  alarmSnoozeAt = at;
  alarmFiredDate = todayKey();
  drawnScreen = -1;
}

void runAlarmRing() {
  if (!alarmRingOpen) return;
  unsigned long now = millis();
  if (now - alarmRingStartMs >= 120000UL) {   // nobody answered for 2 minutes
    stopAlarm();
    return;
  }
  if (now - alarmLastBeepMs >= 1200) {
    alarmLastBeepMs = now;
    alarmBeep();
    delay(120);
    alarmBeep();
  }
}

void checkAlarm(DateTime now) {
  ensureAlarmLoaded();
  if (!alarmOn || alarmRingOpen || popupBusy()) return;

  int nowMin = now.hour() * 60 + now.minute();
  int todayK = dateKey(now.year(), now.month(), now.day());

  if (alarmSnoozeAt > 0) {
    if (nowMin >= alarmSnoozeAt) {
      alarmSnoozeAt = 0;
      startAlarmRing();
    }
    return;
  }

  if (alarmFiredDate != todayK && nowMin >= alarmTime && nowMin < alarmTime + 30) {
    startAlarmRing();
  }
}

// Taps for: the ringing alarm, the Settings menu, and the Alarm screen
bool handleAlarmTaps(int x, int y) {
  if (alarmRingOpen) {
    if (x >= 20 && x < 150 && y >= 160 && y < 210) {
      snoozeAlarm();
    } else if (x >= 170 && x < 300 && y >= 160 && y < 210) {
      stopAlarm();
    }
    return true;
  }

  if (popupBusy()) return false;

  if (currentScreen == SETTINGS_SCREEN) {
    if (x > 240 && y < 30) {
      changeScreen(HOME_SCREEN);
      return true;
    }
    if (x >= 10 && x < 310 && y >= 32 && y < 32 + 7 * 28) {
      int slot = (y - 32) / 28;
      if ((y - 32) % 28 < 26) {
        if (slot == 0) openCalendar();
        else if (slot == 1) changeScreen(ALARM_SCREEN);
        else if (slot == 2) changeScreen(NOTIF_SCREEN);
        else if (slot == 3) changeScreen(DEVICE_SCREEN);
        else if (slot == 4) changeScreen(ABOUT_SCREEN);
        else if (slot == 5) {
          historyPage = 0;
          changeScreen(HISTORY_SCREEN);
        } else if (slot == 6) changeScreen(STATS_SCREEN);
      }
    }
    return true;
  }

  if (currentScreen == ALARM_SCREEN) {
    ensureAlarmLoaded();
    if (x >= 248 && y < 40) {
      changeScreen(SETTINGS_SCREEN);
      return true;
    }
    bool changed = false;
    int d = timeRowTapDelta(x, y, 40);
    if (d != 0) {
      alarmTime = constrain(alarmTime + d, 0, 1435);
      changed = true;
    } else if (x >= 25 && x < 295 && y >= 115 && y < 163) {
      alarmOn = !alarmOn;
      changed = true;
      if (alarmOn) alarmBeep();
    }
    if (changed) {
      alarmSnoozeAt = 0;
      armAlarmForToday();
      saveAlarm();
      showAlarmScreen();
    }
    return true;
  }

  return false;
}


// ===== Focus breaks =====
void showBreakSetupScreen() {
  tft.fillScreen(ILI9341_BLACK);
  tft.setFont();
  tft.setTextColor(ILI9341_WHITE);
  tft.setTextSize(2);
  tft.setCursor(5, 5);
  tft.print("Focus setup");
  tft.setCursor(296, 5);
  tft.print("X");

  tft.setTextSize(1);
  tft.setCursor(5, 32);
  tft.print(taskNames[breakSetupTask]);

  tft.setTextSize(2);
  tft.setCursor(5, 55);
  tft.print("Focus for:");

  const int lens[4] = {25, 30, 45, 60};
  for (int i = 0; i < 4; i++) {
    char label[8];
    snprintf(label, sizeof(label), "%dm", lens[i]);
    drawButton(8 + i * 78, 85, 72, 50, label);
  }

  tft.setTextSize(1);
  tft.setTextColor(ILI9341_WHITE);
  tft.setCursor(8, 145);
  drawButton(60, 170, 200, 44, "No breaks");
  tft.setTextSize(2);
}

void showBreakChoiceScreen() {
  tft.fillScreen(ILI9341_BLACK);
  tft.setFont();
  tft.setTextColor(ILI9341_WHITE);
  tft.setTextSize(2);
  tft.setCursor(5, 5);
  tft.print("Break time!");

  tft.setTextSize(1);
  tft.setCursor(5, 35);
  tft.print(taskNames[timerTask]);
  tft.setCursor(5, 50);
  tft.print("You focused for ");
  tft.print(breakActiveMs / MIN_MS);
  tft.print(" min. How long a break?");

  drawButton(10, 80, 96, 50, "5 min");
  drawButton(112, 80, 96, 50, "10 min");
  drawButton(214, 80, 96, 50, "15 min");
  drawButton(60, 150, 200, 44, "Skip break");

  tft.setTextSize(1);
  tft.setTextColor(ILI9341_WHITE);
  tft.setCursor(5, 210);
  tft.print("Intense session? Take more. Easy one? Take less or skip.");
  tft.setTextSize(2);
}

void drawBreakCountdown(long remainingSec) {
  tft.fillRect(0, 70, 320, 44, ILI9341_BLACK);
  char buf[8];
  snprintf(buf, sizeof(buf), "%02d:%02d", (int)(remainingSec / 60), (int)(remainingSec % 60));
  tft.setFont();
  tft.setTextSize(4);
  tft.setTextColor(ILI9341_WHITE);
  tft.setCursor((320 - strlen(buf) * 24) / 2, 78);
  tft.print(buf);
  tft.setTextSize(2);
}

void showBreakScreen() {
  tft.fillScreen(ILI9341_BLACK);
  tft.setFont();
  tft.setTextSize(2);
  tft.setTextColor(ILI9341_GREEN);
  tft.setCursor(5, 5);
  tft.print("Break");
  tft.setTextColor(ILI9341_WHITE);
  tft.setTextSize(1);
  tft.setCursor(5, 35);
  tft.print("Rest your eyes, stretch, get some water.");
  drawButton(60, 170, 200, 40, "End break");
  lastBreakShownSec = -1;
}

void showBreakOverScreen() {
  tft.fillScreen(ILI9341_BLACK);
  tft.setFont();
  tft.setTextColor(ILI9341_GREEN);
  tft.setTextSize(3);
  tft.setCursor(61, 40);
  tft.print("Break over!");
  tft.setTextColor(ILI9341_WHITE);
  tft.setTextSize(2);
  tft.setCursor(40, 95);
  tft.print("Time to get back");
  tft.setCursor(40, 115);
  tft.print("to work.");
  drawButton(60, 150, 200, 44, "Back to work");
}

void startBreakChoice() {
  unsigned long now = millis();
  breakActiveMs = now - timerStartMs;
  if (awayNow) {
    awayTotalMs += now - awayStartMs;
    awayNow = false;
  }
  breakChoiceOpen = true;
  wakeScreen();
  beep();
  delay(150);
  beep();
  showBreakChoiceScreen();
}

void endBreakAndResume() {
  unsigned long now = millis();
  timerStartMs = now - breakActiveMs;
  breakDueAtMs = breakActiveMs + (unsigned long)studyMinutes * MIN_MS;
  awaySession = timerStartMs;
  lastPresenceMs = now;
  breakChoiceOpen = false;
  breakRunning = false;
  breakOverOpen = false;
  showTimerScreen();
}

void runBreaks() {
  if (!breakChoiceOpen && !breakRunning && !breakOverOpen) return;

  // If the task's planned end arrives, hand over to the normal "Time's up" screen
  static unsigned long lastEndCheckMs = 0;
  if (millis() - lastEndCheckMs >= 1000) {
    lastEndCheckMs = millis();
    if (plannedEndReached()) {
      unsigned long now = millis();
      timerStartMs = now - breakActiveMs;
      awaySession = timerStartMs;
      lastPresenceMs = now;
      breakChoiceOpen = false;
      breakRunning = false;
      breakOverOpen = false;
      ringEnd();
      return;
    }
  }

  if (breakRunning) {
    long totalMs = (long)breakMinutes * (long)MIN_MS;
    long elapsedMs = (long)(millis() - breakStartMs);
    long leftMs = totalMs - elapsedMs;
    if (leftMs <= 0) {
      breakRunning = false;
      breakOverOpen = true;
      wakeScreen();
      for (int i = 0; i < 3; i++) {
        beep();
        delay(250);
      }
      showBreakOverScreen();
      return;
    }
    long leftSec = (leftMs + 999) / 1000;
    if (leftSec != lastBreakShownSec) {
      lastBreakShownSec = leftSec;
      drawBreakCountdown(leftSec);
    }
  }
}

// Taps for: Focus setup, break choice, break countdown, break over
bool handleBreakTaps(int x, int y) {
  if (breakSetupOpen) {
    if (x >= 280 && y < 28) {            // X: cancel, task is not started
      breakSetupOpen = false;
      breakSetupTask = -1;
      drawnScreen = -1;
      return true;
    }
    int t = breakSetupTask;
    if (y >= 85 && y < 135) {
      const int lens[4] = {25, 30, 45, 60};
      for (int i = 0; i < 4; i++) {
        int bx = 8 + i * 78;
        if (x >= bx && x < bx + 72) {
          breakSetupOpen = false;
          breakSetupTask = -1;
          startTimerNow(t, true, lens[i]);
          return true;
        }
      }
    }
    if (x >= 60 && x < 260 && y >= 170 && y < 214) {
      breakSetupOpen = false;
      breakSetupTask = -1;
      startTimerNow(t, false, 0);
    }
    return true;
  }

  if (breakChoiceOpen) {
    int mins = 0;
    if (y >= 80 && y < 130) {
      if (x >= 10 && x < 106) mins = 5;
      else if (x >= 112 && x < 208) mins = 10;
      else if (x >= 214 && x < 310) mins = 15;
    }
    if (mins > 0) {
      breakChoiceOpen = false;
      breakRunning = true;
      breakMinutes = mins;
      breakStartMs = millis();
      showBreakScreen();
    } else if (x >= 60 && x < 260 && y >= 150 && y < 194) {
      endBreakAndResume();                // skip the break
    }
    return true;
  }

  if (breakRunning) {
    if (x >= 60 && x < 260 && y >= 170 && y < 210) {
      endBreakAndResume();                // end the break early
    }
    return true;
  }

  if (breakOverOpen) {
    if (x >= 60 && x < 260 && y >= 150 && y < 194) {
      endBreakAndResume();
    }
    return true;
  }

  return false;
}



void startAddTask() {
  addOpen = true;
  addStep = 0;
  addError = false;
  newName[0] = 0;
  newNameLen = 0;
  newImportant = false;
  newSaveName = false;
  int base = 540;
  if (rtcOk) {
    DateTime now = rtc.now();
    base = now.hour() * 60 + now.minute();
    base = ((base + 14) / 15) * 15;
  }
  newStart = constrain(base, 0, 1435);
  newEnd = newStart + 60;

  ensureSavedNamesLoaded();
  if (savedCount() > 0) {
    addStep = 2;
    showSavedNamesScreen();
  } else {
    showNameScreen();
  }
}



void deleteTask(int index) {
  for (int j = index; j < numTasks - 1; j++) {
    strcpy(taskNames[j], taskNames[j + 1]);
    taskDone[j] = taskDone[j + 1];
    taskStart[j] = taskStart[j + 1];
    taskEnd[j] = taskEnd[j + 1];
    taskReminderShown[j] = taskReminderShown[j + 1];
    taskEndAlertShown[j] = taskEndAlertShown[j + 1];
    taskStartAlertShown[j] = taskStartAlertShown[j + 1];
    taskSnoozeAt[j] = taskSnoozeAt[j + 1];
    taskImportant[j] = taskImportant[j + 1];
    taskDate[j] = taskDate[j + 1];
    taskPaused[j] = taskPaused[j + 1];
    taskElapsedSec[j] = taskElapsedSec[j + 1];
    taskStarted[j] = taskStarted[j + 1];
  }
  numTasks--;
}



int timeRowTapDelta(int x, int y, int rowY) {
  const int deltas[4] = {-60, 60, -15, 15};
  if (y >= rowY && y < rowY + 28) {
    for (int i = 0; i < 4; i++) {
      int bx = 150 + i * 42;
      if (x >= bx && x < bx + 38) return deltas[i];
    }
  }
  if (y >= rowY + 32 && y < rowY + 60) {
    if (x >= 234 && x < 272) return -5;
    if (x >= 276 && x < 314) return 5;
  }
  return 0;
}





void returnToDayPopup() {
  calStep = 0;
  showCalendarScreen();
  showCalendarDayPopup(calPopupDay);
}

void handleCalendarPopupTap(int x, int y) {
  if (calStep == 0) {
    if (x >= 262 && x < 300 && y >= 45 && y < 75) {
      calPopupOpen = false;
      calName[0] = 0;
      calNameLen = 0;
      calReminder = -1;
      calRemDays = 0;
      drawnScreen = -1;
      return;
    }
    if (x >= 30 && x < 290) {
      if (y >= 82 && y < 114) {
        strcpy(newName, calName);
        newNameLen = calNameLen;
        calStep = 1;
        showNameScreen();
      } else if (y >= 122 && y < 154) {
        int base = 540;
        if (rtcOk) {
          DateTime now = rtc.now();
          base = now.hour() * 60 + now.minute();
          base = ((base + 14) / 15) * 15;
        }
        if (calReminder >= 0) {
          calRemTemp = calReminder;
          calRemDaysTemp = calRemDays;
        } else {
          calRemTemp = constrain(base, 0, 1425);
          calRemDaysTemp = 1;
        }
        calStep = 2;
        showCalReminderScreen();
      } else if (y >= 162 && y < 194) {
        if (x >= 165) {
          calName[0] = 0;
          calNameLen = 0;
          calReminder = -1;
          calRemDays = 0;
          storeCurrentCalEntry();
          beep();
          calPopupOpen = false;
          drawnScreen = -1;
        }
      }
    }
    return;
  }

  if (calStep == 1) {
    if (x >= 280 && y < 28) {
      returnToDayPopup();
      return;
    }
    if (y >= 62 && y < 62 + 4 * 34) {
      int r = (y - 62) / 34;
      int inRow = (y - 62) % 34;
      if (inRow < 30 && x >= kbX[r]) {
        int i = (x - kbX[r]) / 32;
        int inKey = (x - kbX[r]) % 32;
        if (inKey < 30 && i < (int)strlen(kbRows[r]) && newNameLen < 16) {
          newName[newNameLen] = kbRows[r][i];
          newNameLen++;
          newName[newNameLen] = 0;
          updateNameField();
        }
      }
    }
    if (x >= 274 && x < 318 && y >= 164 && y < 194) {
      if (newNameLen > 0) {
        newNameLen--;
        newName[newNameLen] = 0;
        updateNameField();
      }
    }
    if (x >= 4 && x < 172 && y >= 198 && y < 228) {
      if (newNameLen > 0 && newNameLen < 16) {
        newName[newNameLen] = ' ';
        newNameLen++;
        newName[newNameLen] = 0;
        updateNameField();
      }
    }
    if (x >= 176 && x < 316 && y >= 198 && y < 228) {
      if (newNameLen > 0) {
        strcpy(calName, newName);
        calNameLen = newNameLen;
        storeCurrentCalEntry();
        returnToDayPopup();
      }
    }
    return;
  }

  if (calStep == 2) {
    if (x >= 280 && y < 28) {
      returnToDayPopup();
      return;
    }
       int dayDeltas[4] = {-7, 7, -1, 1};
    for (int i = 0; i < 4; i++) {
      int bx = 150 + i * 42;
      if (x >= bx && x < bx + 38 && y >= 65 && y < 93) {
        calRemDaysTemp = constrain(calRemDaysTemp + dayDeltas[i], 0, 90);
        showCalReminderScreen();
      }
    }
    int dRem = timeRowTapDelta(x, y, 105);
    if (dRem != 0) {
      calRemTemp = constrain(calRemTemp + dRem, 0, 1435);
      showCalReminderScreen();
    }
    if (x >= 14 && x < 134 && y >= 190 && y < 226) {
      calReminder = -1;
      calRemDays = 0;
      storeCurrentCalEntry();
      returnToDayPopup();
    } else if (x >= 186 && x < 306 && y >= 190 && y < 226) {
      calReminder = calRemTemp;
      calRemDays = calRemDaysTemp;
      storeCurrentCalEntry();
      returnToDayPopup();
    }
  }
}

void handleTap(int x, int y) {
    if (laterOpen) {
    const int laterDeltas[6] = {-60, -15, -5, 5, 15, 60};
    if (y >= 100 && y < 140) {
      for (int i = 0; i < 6; i++) {
        int bx = 11 + i * 50;
        if (x >= bx && x < bx + 46) {
          laterMinutes = constrain(laterMinutes + laterDeltas[i], 5, 720);
          showLaterScreen();
        }
      }
    }
    if (x >= 14 && x < 134 && y >= 190 && y < 226) {
      laterOpen = false;
      startAlertRedraw = true;
      drawnScreen = -1;
    } else if (x >= 186 && x < 306 && y >= 190 && y < 226) {
      if (startAlertTask >= 0 && rtcOk) {
        DateTime now = rtc.now();
        int at = now.hour() * 60 + now.minute() + laterMinutes;
        if (at > 1439) at = 1439;
        taskSnoozeAt[startAlertTask] = at;
      }
      laterOpen = false;
      startAlertPopupOpen = false;
      startAlertTask = -1;
      beep();
      drawnScreen = -1;
    }
    return;
  }

if (startAlertPopupOpen) {
    // Start the task now
    if (x >= 42 && x < 112 && y >= 165 && y < 197) {
      startAlertPopupOpen = false;
      int t = startAlertTask;
      startAlertTask = -1;
      startTimer(t);
    }
    // Snooze
    else if (x >= 121 && x < 199 && y >= 165 && y < 197) {
      laterOpen = true;
      showLaterScreen();
    }
    // Ignore this reminder
    else if (x >= 208 && x < 278 && y >= 165 && y < 197) {
      startAlertPopupOpen = false;
      startAlertTask = -1;
      drawnScreen = -1;
    }
    return;
  }
    if (saveHistoryPopupOpen) {
    // Save button
    if (x >= 75 && x < 245 && y >= 145 && y < 181) {
      if (pendingHistoryTask >= 0) {
        recordTaskHistory(pendingHistoryTask, pendingHistoryDone);
      }

      saveHistoryPopupOpen = false;
      pendingHistoryTask = -1;
      drawnScreen = -1;
    }
    // X button: close without saving
    else if (x >= 250 && x < 290 && y >= 75 && y < 110) {
      saveHistoryPopupOpen = false;
      pendingHistoryTask = -1;
      drawnScreen = -1;
    }

    return;
  }
  if (calReminderPopupOpen) {
    if (x >= 105 && x < 215 && y >= 160 && y < 192) {
      calReminderPopupOpen = false;
      calAlertIndex = -1;
      drawnScreen = -1;
    }
    return;
  }

  if (endAlertPopupOpen) {
    if (x >= 105 && x < 215 && y >= 160 && y < 192) {
      endAlertPopupOpen = false;
      endAlertTask = -1;
      drawnScreen = -1;
    }
    return;
  }

   if (reminderPopupOpen) {
    if (x >= 105 && x < 215 && y >= 183 && y < 215) {
      reminderPopupOpen = false;
      reminderTask = -1;
      drawnScreen = -1;
    }
    return;
  }


  if (timerOpen) {
    if (timerPaused) {
      // Resume
      if (x >= 10 && x < 100 && y >= 190 && y < 226) {
        timerStartMs = millis() - pausedActiveMs;
        timerPaused = false;
        showTimerScreen();
      }
      // Mark Done while paused
      // Mark Done while paused
      else if (x >= 108 && x < 178 && y >= 190 && y < 226) {
        timerStartMs = millis() - pausedActiveMs;
        timerPaused = false;
        finishTimer(true);
      }
      // Save as Incomplete and return to Home
      // Save as Incomplete and return to Home
      else if (x >= 186 && x < 310 && y >= 190 && y < 226) {
        taskPaused[timerTask] = true;
        taskElapsedSec[timerTask] = pausedActiveMs / 1000UL;
        timerPaused = false;
        timerOpen = false;
        saveTasks();
        drawnScreen = -1;
      }
    } else if (timerPhase == 1) {
      if (x >= 60 && x < 260 && y >= 70 && y < 106) {
        finishTimer(true);
      } else if (x >= 60 && x < 260 && y >= 115 && y < 151) {
        finishTimer(false);
      } else if (x >= 60 && x < 260 && y >= 160 && y < 196) {
        timerPhase = 2;
        extraStartMs = millis();
        showTimerScreen();
      }
    } else if (timerPhase == 2) {
      if (x >= 14 && x < 154 && y >= 190 && y < 226) {
        finishTimer(true);
      } else if (x >= 166 && x < 306 && y >= 190 && y < 226) {
        finishTimer(false);
      }
    }
    return;
  }

  if (popupOpen) {
    if (x >= 250 && x < 285 && y >= 60 && y < 95) {
      popupOpen = false;
      confirmDelete = false;
      drawnScreen = -1;
    } else if (x >= 45 && x < 275 && y >= 110 && y < 142) {
      popupOpen = false;
      confirmDelete = false;
      startTimer(popupTask);
           } else if (x >= 45 && x < 155 && y >= 150 && y < 182) {
      taskDone[popupTask] = true;
      saveTasks();
      beep();
      popupOpen = false;
      confirmDelete = false;
      afterTaskMarked(popupTask, true);
    } else if (x >= 165 && x < 275 && y >= 150 && y < 182) {
      taskDone[popupTask] = false;
      saveTasks();
      popupOpen = false;
      confirmDelete = false;
      afterTaskMarked(popupTask, false);
    } else if (x >= 45 && x < 275 && y >= 190 && y < 222) {
      if (!confirmDelete) {
        confirmDelete = true;
        showTaskPopup(popupTask);
      } else {
        deleteTask(popupTask);
        saveTasks();
        beep();
        popupOpen = false;
        confirmDelete = false;
        drawnScreen = -1;
      }
    }
    return;
  }

  if (addOpen) {
    if (x >= 280 && y < 28) {
      addOpen = false;
      drawnScreen = -1;
      return;
    }

    if (addStep == 0) {
      if (y >= 62 && y < 62 + 4 * 34) {
        int r = (y - 62) / 34;
        int inRow = (y - 62) % 34;
        if (inRow < 30 && x >= kbX[r]) {
          int i = (x - kbX[r]) / 32;
          int inKey = (x - kbX[r]) % 32;
          if (inKey < 30 && i < (int)strlen(kbRows[r]) && newNameLen < 16) {
            newName[newNameLen] = kbRows[r][i];
            newNameLen++;
            newName[newNameLen] = 0;
            updateNameField();
          }
        }
      }
      if (x >= 274 && x < 318 && y >= 164 && y < 194) {
        if (newNameLen > 0) {
          newNameLen--;
          newName[newNameLen] = 0;
          updateNameField();
        }
      }
      if (x >= 4 && x < 172 && y >= 198 && y < 228) {
        if (newNameLen > 0 && newNameLen < 16) {
          newName[newNameLen] = ' ';
          newNameLen++;
          newName[newNameLen] = 0;
          updateNameField();
        }
      }
      if (x >= 176 && x < 316 && y >= 198 && y < 228) {
        if (newNameLen > 0) {
          addStep = 1;
          showTimeScreen();
        }
      }
    } else {
            if (x >= 205 && x < 275 && y >= 3 && y < 27) {
        newImportant = !newImportant;
        showTimeScreen();
      }
           int dStart = timeRowTapDelta(x, y, 40);
      if (dStart != 0) {
        newStart = constrain(newStart + dStart, 0, 1435);
        addError = false;
        showTimeScreen();
      }
      int dEnd = timeRowTapDelta(x, y, 106);
      if (dEnd != 0) {
        newEnd = constrain(newEnd + dEnd, 0, 1435);
        addError = false;
        showTimeScreen();
      }
      if (x >= 14 && x < 134 && y >= 190 && y < 226) {
        addStep = 0;
        showNameScreen();
      }
      if (x >= 186 && x < 306 && y >= 190 && y < 226) {
        if (newEnd <= newStart) {
          addError = true;
          showTimeScreen();
        } else if (numTasks < MAX_TASKS) {
          strncpy(taskNames[numTasks], newName, 16);
          taskNames[numTasks][16] = 0;
          taskDone[numTasks] = false;
          taskStart[numTasks] = newStart;
          taskEnd[numTasks] = newEnd;
          taskReminderShown[numTasks] = false;
          taskEndAlertShown[numTasks] = false;
                    taskStartAlertShown[numTasks] = false;
          taskSnoozeAt[numTasks] = 0;
                    taskImportant[numTasks] = newImportant;
          taskDate[numTasks] = todayKey();
          taskPaused[numTasks] = false;
          taskElapsedSec[numTasks] = 0;
            taskStarted[numTasks] = false;
          numTasks++;
          saveTasks();
          beep();
          addOpen = false;
          drawnScreen = -1;
        }
      }
    }
    return;
  }

  if (calPopupOpen) {
    handleCalendarPopupTap(x, y);
    return;
  }

  if (currentScreen == HOME_SCREEN) {
    if (x < 90 && y < 40) {
      changeScreen(SETTINGS_SCREEN);
    }

    for (int i = 0; i < numTasks; i++) {
      int rowTop = 70 + i * 28;
      if (x < 200 && y >= rowTop && y < rowTop + 28) {
        popupOpen = true;
        confirmDelete = false;
        popupTask = i;
        showTaskPopup(i);
      }
    }

    if (x < 45 && y >= 210) {
      if (numTasks < MAX_TASKS) {
        startAddTask();
      } else {
        beep();
      }
    }
  } else if (currentScreen == SETTINGS_SCREEN) {
    if (x > 240 && y < 40) {
      changeScreen(HOME_SCREEN);
    } else if (x >= 10 && x < 310) {
      if (y >= 42 && y < 76) {
        openCalendar();
      } else if (y >= 81 && y < 115) {
        changeScreen(NOTIF_SCREEN);
      } else if (y >= 120 && y < 154) {
        changeScreen(DEVICE_SCREEN);
      } else if (y >= 159 && y < 193) {
        changeScreen(ABOUT_SCREEN);
      } else if (y >= 198 && y < 232) {
        historyPage = 0;
        changeScreen(HISTORY_SCREEN);
      }
    }
  } else if (currentScreen == CALENDAR_SCREEN) {
    if (x >= 248 && y < 40) {
      changeScreen(SETTINGS_SCREEN);
    } else if (x < 36 && y < 32) {
      calMonth--;
      if (calMonth < 1) {
        calMonth = 12;
        calYear--;
      }
      drawnScreen = -1;
    } else if (x >= 215 && x < 243 && y < 32) {
      calMonth++;
      if (calMonth > 12) {
        calMonth = 1;
        calYear++;
      }
      drawnScreen = -1;
    } else if (y >= 50 && y < 50 + 6 * 31 && x >= 2 && x < 2 + 7 * 45) {
      int row = (y - 50) / 31;
      int col = (x - 2) / 45;
      int firstDay = DateTime(calYear, calMonth, 1).dayOfTheWeek();
      int day = row * 7 + col - firstDay + 1;
      if (day >= 1 && day <= daysInMonth(calYear, calMonth)) {
        calPopupOpen = true;
        calPopupDay = day;
        calStep = 0;
        showCalendarDayPopup(day);
      }
    }
  } else if (currentScreen == NOTIF_SCREEN) {
    if (x >= 248 && y < 40) {
      changeScreen(SETTINGS_SCREEN);
    } else if (x >= 25 && x < 295 && y >= 85 && y < 133) {
      buzzerEnabled = !buzzerEnabled;
      saveBuzzerSetting();
      showNotificationsScreen();
      if (buzzerEnabled) beep();
    } else if (x >= 25 && x < 295 && y >= 160 && y < 200) {
      const int leads[3] = {5, 10, 15};
      for (int i = 0; i < 3; i++) {
        int bx = 25 + i * 93;
        if (x >= bx && x < bx + 84) {
          REMINDER_LEAD_MIN = leads[i];
          saveBuzzerSetting();
          showNotificationsScreen();
        }
      }
    }

  } else if (currentScreen == HISTORY_SCREEN) {
    if (x >= 248 && y < 40) {
      changeScreen(SETTINGS_SCREEN);
    } else if (y >= 211 && y < 239) {
      int pageCount = (historyCount + HISTORY_PAGE_SIZE - 1) / HISTORY_PAGE_SIZE;
      if (x < 90 && historyPage > 0) {
        historyPage--;
        drawnScreen = -1;
      } else if (x >= 230 && historyPage + 1 < pageCount) {
        historyPage++;
        drawnScreen = -1;
      }
    }
  } else if (currentScreen == DEVICE_SCREEN || currentScreen == ABOUT_SCREEN) {
    if (x >= 248 && y < 40) {
      changeScreen(SETTINGS_SCREEN);
    }
  }
}


void loop() {
  bool touchedNow = ts.touched();

  if (touchedNow && !wasTouched) {
    TS_Point p = ts.getPoint();
    int px = map(p.x, 3760, 370, 0, 319);
    int py = map(p.y, 3610, 460, 0, 239);
    px = constrain(px, 0, 319);
    py = constrain(py, 0, 239);
    bool wasAsleep = !screenOn;
    wakeScreen();
    if (!wasAsleep) {
      if (!handleAlarmTaps(px, py) && !handleBreakTaps(px, py) &&
          !handleSavedNameTaps(px, py) && !handleExtraTaps(px, py)) {
        handleTap(px, py);
      }
    }
  }
  wasTouched = touchedNow;

  if (timerOpen) {
    runTimer();
    if (!timerPaused && !breakChoiceOpen && !breakRunning && !breakOverOpen) {
      updateAway();
    }
  }

  runBreaks();
  runAlarmRing();

  if (currentScreen != drawnScreen) {
    if (currentScreen == HOME_SCREEN) {
      showHomeScreen();
    }
    if (currentScreen == ADDTASK_SCREEN) {
      showAddTaskScreen();
    }
    if (currentScreen == SETTINGS_SCREEN) {
      showSettingsScreen();
    }
    if (currentScreen == CALENDAR_SCREEN) {
      showCalendarScreen();
    }
    if (currentScreen == NOTIF_SCREEN) {
      showNotificationsScreen();
    }
    if (currentScreen == DEVICE_SCREEN) {
      showDeviceScreen();
    }
    if (currentScreen == ABOUT_SCREEN) {
      showAboutScreen();
    }
    if (currentScreen == HISTORY_SCREEN) {
      showHistoryScreen();
    }
    if (currentScreen == STATS_SCREEN) {
      showStatsScreen();
    }
    if (currentScreen == ALARM_SCREEN) {
      showAlarmScreen();
    }
    drawnScreen = currentScreen;
  }

  if (startAlertRedraw && drawnScreen == currentScreen) {
    startAlertRedraw = false;
    showStartAlertPopup(startAlertTask);
  }

  if (rtcOk && millis() - lastClockPrint >= 1000) {
    lastClockPrint = millis();
    DateTime now = rtc.now();
    Serial.printf("%04d-%02d-%02d  %02d:%02d:%02d\n",
                  now.year(), now.month(), now.day(),
                  now.hour(), now.minute(), now.second());

    checkReminders(now);
    checkMissedTasks(now);
    checkAlarm(now);

    bool homeFree = currentScreen == HOME_SCREEN && !popupBusy();
    if (homeFree && (now.day() != lastDrawnDay || soonMask() != lastSoonMask)) {
      drawnScreen = -1;
    }
  }

  updateScreenSleep();
}