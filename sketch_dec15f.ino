#include <Adafruit_Fingerprint.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>
#include <SPI.h>
#include <LittleFS.h>

#define TFT_CS   5
#define TFT_RST  4
#define TFT_DC   2

Adafruit_ST7735 tft = Adafruit_ST7735(TFT_CS, TFT_DC, TFT_RST);
HardwareSerial mySerial(2);
Adafruit_Fingerprint finger(&mySerial);

const char* names[] = {
  "",
  "Aravind", "Name2", "Name3", "Name4", "Name5",
  "Name6", "Name7", "Name8", "Name9", "Name10",
  "Name11", "Name12", "Name13", "Aravind", "Name15",
  "Name16", "Name17", "Name18", "Name19", "Name20",
  "Name21", "Name22", "Name23", "Name24", "Name25",
  "Name26", "Name27", "Name28", "Name29", "Name30",
  "Name31", "Name32", "Name33", "Name34", "Name35",
  "Name36", "Name37", "Name38", "Name39", "Name40",
  "Name41", "Name42", "Name43", "Name44", "Name45",
  "Name46"
};
const int NAMES_COUNT = sizeof(names) / sizeof(names[0]);

void showMsg(const char* line1, const char* line2, uint16_t color) {
  tft.fillScreen(ST77XX_BLACK);
  tft.setTextColor(color);
  tft.setTextSize(2);
  tft.setCursor(5, 30);
  tft.println(line1);
  tft.setCursor(5, 60);
  tft.println(line2);
}

void showWelcome(int id) {
  tft.fillScreen(ST77XX_BLACK);
  tft.setTextColor(ST77XX_GREEN);
  tft.setTextSize(2);
  tft.setCursor(5, 20);
  tft.println("WELCOME");
  tft.setCursor(5, 50);
  if (id > 0 && id < NAMES_COUNT) tft.println(names[id]);
  else tft.println("Unknown");
  tft.setTextSize(1);
  tft.setTextColor(ST77XX_WHITE);
  tft.setCursor(5, 90);
  tft.print("ID: ");
  tft.println(id);
}

void saveLog(int id) {
  const char* nm = (id > 0 && id < NAMES_COUNT) ? names[id] : "Unknown";
  File f = LittleFS.open("/log.csv", FILE_APPEND);
  if (f) {
    f.printf("%d,%s,%lu\n", id, nm, millis() / 1000);
    f.close();
  }
}

bool enrollFinger(uint8_t id) {
  showMsg("Enroll", "Place finger", ST77XX_YELLOW);
  while (finger.getImage() != FINGERPRINT_OK);
  if (finger.image2Tz(1) != FINGERPRINT_OK) return false;

  showMsg("Remove", "finger", ST77XX_YELLOW);
  delay(2000);
  while (finger.getImage() != FINGERPRINT_NOFINGER);

  showMsg("Same finger", "again", ST77XX_YELLOW);
  while (finger.getImage() != FINGERPRINT_OK);
  if (finger.image2Tz(2) != FINGERPRINT_OK) return false;

  if (finger.createModel() != FINGERPRINT_OK) return false;
  if (finger.storeModel(id) != FINGERPRINT_OK) return false;
  return true;
}

void setup() {
  Serial.begin(115200);
  tft.initR(INITR_BLACKTAB);
  tft.setRotation(1);

  LittleFS.begin(true);

  mySerial.begin(57600, SERIAL_8N1, 16, 17);
  finger.begin(57600);

  if (finger.verifyPassword()) {
    Serial.println("Sensor found!");
    Serial.println("Commands: ID number = enroll, log = show history, clear = delete history");
    showMsg("Place", "finger", ST77XX_WHITE);
  } else {
    Serial.println("Sensor NOT found");
    showMsg("Sensor", "ERROR", ST77XX_RED);
    while (true) delay(1);
  }
}

void loop() {
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd == "log") {
      File f = LittleFS.open("/log.csv");
      if (!f) {
        Serial.println("No log yet");
      } else {
        Serial.println("ID,Name,SecondsSinceBoot");
        while (f.available()) Serial.write(f.read());
        f.close();
      }
    } else if (cmd == "clear") {
      LittleFS.remove("/log.csv");
      Serial.println("Log cleared");
    } else {
      int id = cmd.toInt();
      if (id > 0 && id < 128) {
        if (enrollFinger(id)) {
          showMsg("Enrolled!", "OK", ST77XX_GREEN);
          Serial.println("Enrolled ID " + String(id));
        } else {
          showMsg("Enroll", "FAILED", ST77XX_RED);
          Serial.println("Enroll failed");
        }
        delay(2000);
        showMsg("Place", "finger", ST77XX_WHITE);
      }
    }
  }

  if (finger.getImage() != FINGERPRINT_OK) return;
  if (finger.image2Tz() != FINGERPRINT_OK) return;

  if (finger.fingerFastSearch() == FINGERPRINT_OK) {
    int id = finger.fingerID;
    showWelcome(id);
    saveLog(id);
    Serial.println("Login OK, ID " + String(id));
  } else {
    showMsg("ACCESS", "DENIED", ST77XX_RED);
    Serial.println("Access denied");
  }
  delay(2000);
  showMsg("Place", "finger", ST77XX_WHITE);
}