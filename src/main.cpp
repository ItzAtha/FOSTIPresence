// ==========================[ SIMCOM A7670E ]==========================
// Define the RX buffer size for TinyGSM
#define TINY_GSM_RX_BUFFER 1024

// Import package for SIMCOM A7670E modem
#include <TinyGsmClient.h>

// Import package for Modem Manager to handle modem operations
#include <ModemManager.h>

// Define Serial use for SIMOM A7670E
#define SerialAT Serial1

// Define modem pin and baud
#define MODEM_RX 25
#define MODEM_TX 26
#define MODEM_BAUD 115200

// Initialize APN for SIMCOM A7670E
char APN[] = "internet";

// Create instance of SIMCOM A7670E
TinyGsm modem(SerialAT);

// Create instance of Modem Manager
ModemManager modemManager(modem);

// =====================================================================

// ========================[ NimBLE Bluetooth ]========================
// Import package for NimBLE Bluetooth
#include <BluetoothManager.h>

// Define Serial use for Bluetooth
#define SerialBT Serial2

// Define Bluetooth pin and baud
#define BLUETOOTH_RX 27
#define BLUETOOTH_TX 33
#define BLUETOOTH_BAUD 115200

// Create instance of NimBLE Bluetooth
BluetoothManager btManager;

// ====================================================================

// ==========================[ RFID Reader ]===========================
// Import package for RFID Reader
#include <MFRC522.h>
#include <SPI.h>

// Initial SS and RST pin of MFRC522 (RFID)
#define SS_PIN 5
#define RST_PIN 21

// Create instance of MFRC522 (RFID)
MFRC522 rfid(SS_PIN, RST_PIN);

// ====================================================================

// ======================[ OLED 172x320 1.47 Inch ]=====================
// Import package for TFT Display 172x320
#include <tft_eSPI.h>

// Import the OLED text fonts style
#include <Fonts/GFXFF/FreeSans12pt7b.h>
#include <Fonts/GFXFF/FreeSans9pt7b.h>

// Import the bitmap images for the application
#include <appIconBitmaps.h>
#include <fostiLogoBitmaps.h>
#include <idCardIconBitmaps.h>
#include <userIconBitmaps.h>

// Create instance of TFT_eSPI 172x320
TFT_eSPI display = TFT_eSPI();
// ====================================================================

// ========================[ Databases System ]========================
// Import package for Database Manager to fetch API (External)
#include <DatabaseManager.h>

// Import package for Preferences Database (Local)
#include <Preferences.h>

// Initialize API URL
String apiUrl = "https://fostipresensiapi.vercel.app";

// Create instance of Database Manager
DatabaseManager dbManager(apiUrl, modemManager);

// Create instance of Preferences Database
Preferences pref;
// ====================================================================

// ========================[ Others Settings ]=========================
#include <atomic>
#include <esp_task_wdt.h>

// Enum for System Options
enum MenuOption { MAIN_MENU, REGISTER, ATTENDANCE, RESCAN_CARD };
enum PresenceOption { NONE, PARTICIPANT, COMMITTEE, BPHI, MANUAL };

// ========================[ Task Handlers ]===========================
TaskHandle_t mainTaskHandler = NULL;
TaskHandle_t registerTaskHandler = NULL;
TaskHandle_t attendanceTaskHandler = NULL;
TaskHandle_t rescanCardTaskHandler = NULL;

TaskHandle_t loadingTaskHandler = NULL;
TaskHandle_t simQuotaCheckerTaskHandler = NULL;

// ========================[ Global Variables ]========================
MenuOption menuOption = MenuOption::MAIN_MENU; // Current main menu option
PresenceOption presenceOption =
    PresenceOption::NONE; // Current attendance option

bool showDivision = false; // Flag to show division in attendance
std::atomic<bool>
    stopLoading(false); // Flag to signal the loading task to terminate

// Define ESP32 RTOS task method
void TaskMain(void *pvParameters);
void TaskRegister(void *pvParameters);
void TaskAttendance(void *pvParameters);
void TaskLoadingBar(void *pvParameters);
void TaskRescanMemberCard(void *pvParameters);
void TaskSIMQuotaChecker(void *pvParameters);

SemaphoreHandle_t modemMutex = NULL;

/**
 * @brief Split a string by a given delimiter.
 * This function takes an input string and a delimiter character,
 * and splits the string into an ArrayList of substrings based
 * on the delimiter.
 *
 * @param str The input string to be split.
 * @param delimiter The character used as the delimiter.
 * @return An ArrayList containing the split substrings.
 */
ArrayList<String> splitString(const String &str, char delimiter) {
    ArrayList<String> result;
    String temp = "";
    for (unsigned int i = 0; i < str.length(); i++) {
        if (str[i] == delimiter) {
            result.add(temp);
            temp = "";
        } else {
            temp += str[i];
        }
    }
    if (temp.length() > 0) {
        result.add(temp);
    }
    return result;
}

/**
 * @brief Get the string representation of the presence option.
 * This function takes a PresenceOption enum value and returns
 * the corresponding string representation.
 *
 * @param option The PresenceOption enum value.
 * @return A string representation of the presence option.
 */
String getPresenceOptionName(PresenceOption option) {
    switch (option) {
    case PresenceOption::PARTICIPANT:
        return "PESERTA";
    case PresenceOption::COMMITTEE:
        return "PANITIA";
    case PresenceOption::BPHI:
        return "BPHI";
    default:
        return "UNKNOWN";
    }
}

/**
 * @brief Get the current date (YYYY-MM-DD) directly from the cellular network.
 */
String getNetworkDate() {
    int year = 0, month = 0, day = 0, hour = 0, min = 0, sec = 0;
    float tz = 0;

    bool success = false;
    if (modemMutex != NULL &&
        xSemaphoreTake(modemMutex, pdMS_TO_TICKS(5000)) == pdTRUE) {
        success = modemManager.getModem().getNetworkTime(
            &year, &month, &day, &hour, &min, &sec, &tz);
        xSemaphoreGive(modemMutex);
    }

    if (success) {
        char dateBuf[16];
        snprintf(dateBuf, sizeof(dateBuf), "%04d-%02d-%02d", year, month, day);
        return String(dateBuf);
    }

    return "2026-01-01";
}

/**
 * @brief Setup function for the ESP32 system.
 * This function initializes the system components
 * and starts the main tasks.
 */
void setup() {
    log_i("###################################");
    log_i("#                                 #");
    log_i("#  ESP32 Attendance System Setup  #");
    log_i("#                                 #");
    log_i("###################################");
    log_i();

    log_i("Initializing Serial...");

    // Initialize Serial for debugging
    Serial.begin(115200);
    SerialAT.setRxBufferSize(2048);

    log_i("Serial initialized!");
    log_i("Initializing Serial for SIMCOM A7670E Modem and Bluetooth...");

    SerialAT.begin(MODEM_BAUD, SERIAL_8N1, MODEM_RX, MODEM_TX);
    SerialBT.begin(BLUETOOTH_BAUD, SERIAL_8N1, BLUETOOTH_RX, BLUETOOTH_TX);

    log_i("Serial for SIMCOM A7670E Modem and Bluetooth initialized!");
    log_i("Initializing Watchdog Timer...");

    esp_task_wdt_init(30, true);

    log_i("Watchdog Timer initialized!");
    log_i("Initializing SPI for RFID Reader...");

    // Initialize SPI for RFID Reader
    SPI.begin(18, 19, 23, SS_PIN);
    rfid.PCD_Init();

    log_i("SPI for RFID Reader initialized!");
    log_i("Initializing OLED Display...");

    display.init();
    display.setRotation(1);
    display.setSwapBytes(true);
    display.fillScreen(TFT_BLACK);
    display.setTextColor(TFT_WHITE);
    display.setFreeFont(&FreeSans12pt7b);

    display.pushImage(40, 25, appIconWidth, appIconHeight, appIcon);
    display.pushImage(185, 25, fostiLogoWidth, fostiLogoHeight, fostiLogo);

    log_i("OLED Display initialized!");
    log_i("Initializing Loading Bar...");

    stopLoading.store(false);
    xTaskCreate(TaskLoadingBar, "Loading Bar", 4096, NULL, 1,
                &loadingTaskHandler);

    log_i("Loading Bar initialized!");

    // Initialize Bluetooth Manager
    btManager.begin("ESP32-PRESENCE");

    log_i("Initializing and connecting to SIMCOM A7670E Modem...");

    // Connect to SIMCOM A7670E Modem
    if (modemManager.begin(APN, TINYGSM_SSL_TLS1_2, "ESP32-PRESENCE", 60000)) {
        log_i("SIMCOM A7670E Modem initialized and connected!");
    } else {
        log_e("Failed to initialize and connect to SIMCOM A7670E Modem!");
        while (1)
            vTaskDelay(pdMS_TO_TICKS(1000)); // Don't proceed, loop forever
    }
    delay(500);

    log_i("Initializing and connecting to Preferences Database...");

    // Connect to Preferences Database
    if (pref.begin("presensiIDCard", false)) {
        log_i("Preferences Database initialized and connected!");
    } else {
        log_e("Failed to initialize and connect to Preferences Database!");
        while (1)
            vTaskDelay(pdMS_TO_TICKS(1000)); // Don't proceed, loop forever
    }

    stopLoading.store(true);
    delay(500);

    display.fillScreen(TFT_BLACK);

    log_i("Creating RTOS tasks for system scheduling...");

    modemMutex = xSemaphoreCreateMutex();

    /**
     * @brief Create RTOS tasks for the main menu, register data, and member attendance.
     * Each task is pinned to a specific core of the ESP32 for better performance.
     */
    log_i("Creating RTOS tasks for main menu...");
    xTaskCreatePinnedToCore(TaskMain, "Main Menu", 10240, NULL, 1,
                            &mainTaskHandler, 1);

    log_i("Creating RTOS tasks for register data...");
    xTaskCreatePinnedToCore(TaskRegister, "Register Data", 10240, NULL, 1,
                            &registerTaskHandler, 1);

    log_i("Creating RTOS tasks for member attendance...");
    xTaskCreatePinnedToCore(TaskAttendance, "Member Attendance", 10240, NULL, 1,
                            &attendanceTaskHandler, 1);

    log_i("Creating RTOS tasks for rescan member card...");
    xTaskCreatePinnedToCore(TaskRescanMemberCard, "Rescan Member Card", 10240,
                            NULL, 1, &rescanCardTaskHandler, 1);

    /**
    * @brief Create RTOS task for SIM quota checking.
    * This task periodically checks the SIM card's quota and sends
    * the details to the Attendance Management app via Bluetooth.
    */
    log_i("Creating RTOS tasks for SIM quota checking...");
    xTaskCreatePinnedToCore(TaskSIMQuotaChecker, "SIM Quota Checker", 8192,
                            NULL, 1, &simQuotaCheckerTaskHandler, 1);

    log_i("All RTOS tasks created successfully!");
    log_i("Setup completed! System is ready for operation.");
    log_i();
}

// TODO: Add register member to OLED LCD and add loading animation when registering member data to Database
/**
 * @brief Register a new member card.
 * This function handles the registration of a new member card.
 * It reads the UID from the RFID card, receives member data via
 * Bluetooth, and saves the data to the API database.
 */
void registerMember(String cardUID) {
    HashMap<String, String> memberData;

    // Send a message to the Bluetooth device indicating that a card has been detected
    String callbackData;
    JsonDocument doc, callbackDoc;
    callbackDoc["message"] = "Member Card UID Detected!";
    callbackDoc["status"] = "CARD_DETECTED";

    JsonObject data = callbackDoc["data"].to<JsonObject>();
    data["cardId"] = cardUID;
    serializeJson(callbackDoc, callbackData);
    btManager.sendData(callbackData);

    // ====[ Wait for data from the Bluetooth device with a timeout ]====
    bool dataReceived = false;
    const unsigned long TIMEOUT_MS = 60000;
    unsigned long startTime = millis();

    while (millis() - startTime < TIMEOUT_MS) {
        esp_task_wdt_reset();

        if (btManager.hasData()) {
            String receivedData = btManager.receiveData();
            log_d("Received Data: %s", receivedData.c_str());

            if (receivedData.equalsIgnoreCase("Cancel")) {
                log_i("Registration canceled via Bluetooth.");
                rfid.PICC_HaltA();
                rfid.PCD_StopCrypto1();
                return;
            }

            DeserializationError deserializeError =
                deserializeJson(doc, receivedData);

            if (deserializeError != deserializeError.Ok) {
                log_e("Deserialize data failed: %s", deserializeError.c_str());
                Serial.println(deserializeError.c_str());

                callbackData = "";
                callbackDoc.clear();
                callbackDoc["message"] = "Failed to deserialize data!";
                callbackDoc["message_locale"] =
                    "notification.member.description.on_register.decode_error";
                callbackDoc["status"] = "DESERIALIZE_FAILED";

                serializeJson(callbackDoc, callbackData);
                btManager.sendData(callbackData);
                continue;
            }
            dataReceived = true;
            break;
        }
        vTaskDelay(pdMS_TO_TICKS(
            100)); // Wait for 100 milliseconds before checking again
    }
    // ==================================================================

    // If no data was received from the Bluetooth device within the timeout period, send a timeout message
    if (!dataReceived) {
        log_w("Timeout: No data received from Bluetooth!");

        callbackData = "";
        callbackDoc.clear();
        callbackDoc["message"] = "Timeout: No data received!";
        callbackDoc["status"] = "TIMEOUT_NO_DATA";

        serializeJson(callbackDoc, callbackData);
        btManager.sendData(callbackData);
        return;
    }

    // Extract member data from the received JSON document
    String nim = doc["nim"].as<String>();
    String name = doc["nama"].as<String>();
    String division = doc["divisi"].as<String>();

    Serial.println("NIM: " + nim);
    Serial.println("Name: " + name);
    Serial.println("Division: " + division);

    memberData.put("uid", cardUID);
    memberData.put("nim", nim);
    memberData.put("nama", name);
    memberData.put("divisi", division);

    // ====[ Send the member data to the API database ]====
    /**
     * This section sends the collected member data to the API database.
     * It uses the DatabaseManager to create a new entry in the database.
     * The response from the API is processed to determine if the operation
     * was successful or not, and appropriate messages are sent back via Bluetooth.
     */
    log_i("Write data to database...");

    char message[128];
    callbackData = "";
    callbackDoc.clear();

    bool isSuccess = false;
    if (modemMutex != NULL &&
        xSemaphoreTake(modemMutex, pdMS_TO_TICKS(20000)) == pdTRUE) {
        esp_task_wdt_reset();
        isSuccess = dbManager.createData("/api/mahasiswa", memberData.toJson());
        esp_task_wdt_reset();
        xSemaphoreGive(modemMutex);
    }

    if (isSuccess) {
        log_i("Successfully wrote data to API database!");

        snprintf(message, sizeof(message),
                 "Successfully register new member with Card Id %s!",
                 cardUID.c_str());

        callbackDoc["message"] = message;
        callbackDoc["message_locale"] =
            "notification.member.description.on_register.success";
        callbackDoc["status"] = "REGISTER_CARD_SUCCESS";
    } else {
        log_e("Failed to write data to API database!");

        snprintf(message, sizeof(message),
                 "Failed register new member with Card Id %s!",
                 cardUID.c_str());

        callbackDoc["message"] = message;
        callbackDoc["message_locale"] =
            "notification.member.description.on_register.failed";
        callbackDoc["status"] = "REGISTER_CARD_FAILED";
    }

    serializeJson(callbackDoc, callbackData);
    btManager.sendData(callbackData);
    // ====================================================

    vTaskDelay(pdMS_TO_TICKS(500));
    log_i("Registration process completed.");
}

/**
 * @brief Show member data on the OLED display and Serial Monitor.
 * This function retrieves member data from the API database
 * using the provided UID. It displays the member's identity.
 * If the member is not found, it shows an error message on the display.
 *
 * @param UID The UID Card of the member.
 * @param showDivision If true, the member's division will be displayed.
 * @param showOnLED If true, the member data will be displayed on the OLED.
 *                  Otherwise, it will only print data to the Serial Monitor.
 *
 * @note This function uses the API to retrieve member data.
 */
void showMemberData(String memberUID, bool showOnLED = true) {
    // Map member data to display columns
    HashMap<String, String> column;
    column.put("uid", "Member UID");
    column.put("nim", "Member NIM");
    column.put("nama", "Member Name");
    if (showDivision)
        column.put("divisi", "Member Division");

    HashMap<String, String> memberData;
    if (modemMutex != NULL &&
        xSemaphoreTake(modemMutex, pdMS_TO_TICKS(15000)) == pdTRUE) {
        memberData = dbManager.readData("/api/mahasiswa", memberUID, column);
        xSemaphoreGive(modemMutex);
    } else {
        log_w("[Modem] Busy, could not read member data.");
        return;
    }

    // Print member data to Serial Monitor
    log_d("=========] Member Data [=========");
    memberData.foreach ([](const String &colName, const String &colValue) {
        log_d("%s: %s", colName.c_str(), colValue.c_str());
        SerialBT.println(colName + ": " + colValue);
    });
    log_d("=================================");

    // Print member data to OLED display
    // If showOnLED is true, display the member data on the OLED
    // Otherwise, only print to Serial Monitor
    if (showOnLED) {
        display.fillScreen(TFT_BLACK);
        display.setFreeFont(&FreeSans9pt7b);
        display.pushImage(20, 35, userIconWidth, userIconHeight, userIcon);

        // TODO: Change text size or check name lenght to prevent text overflow on OLED display
        int currentY = 60;
        int currentLine = 1;
        memberData.foreach ([&currentY, &currentLine](const String &colName,
                                                      const String &colValue) {
            display.setCursor((display.width() - 20) / 2, currentY);
            if (currentLine != 3) {
                display.print(colValue);
            } else {
                ArrayList<String> namePart = splitString(colValue, ' ');
                String firstName = namePart.get(0);
                String lastName;

                for (int i = 1; i < namePart.size(); i++) {
                    String subname = namePart.get(i);

                    if (subname.startsWith("'")) {
                        lastName += subname.substring(1, 2);
                    } else {
                        lastName += subname.substring(0, 1);
                    }
                    lastName += ". ";
                }
                lastName.trim();

                String name = firstName + " " + lastName;
                name.trim();
                display.print(name);
            }
            currentY += 20;
            currentLine++;
        });
        display.setFreeFont(&FreeSans12pt7b);
    }
}

/**
 * @brief Show the attendance menu.
 * This function displays the attendance options
 * on the Serial Monitor. It provides options for the user to mark attendance
 * as a participant, committee, BPHI, or manually mark attendance.
 */
void showAttendanceMenu() {
    Serial.println();
    Serial.println("=========] Attendance Options [=========");
    Serial.println("Press 1: As a Participant");
    Serial.println("Press 2: As a Committee");
    Serial.println("Press 3: As a BPHI");
    Serial.println("Press 4: Manual Attendance");
    Serial.println("========================================");
    Serial.println();

    display.fillScreen(TFT_BLACK);
    display.setCursor(40, 60);
    display.print("See Presence Manager");
    display.setCursor(40, 90);
    display.print("app for Menu Selection!");
}

// TODO: Add loading animation in OLED LCD when marking member attendance to
// PostmanAPI Server
/**
 * @brief Mark attendance for a member.
 * This function to mark attendance of member by reading
 * their UID from the RFID card. It updates the attendance
 * records in the API database based on the member's UID.
 *
 * @param UID The UID Card of the member.
 * @param option The type of attendance (BPHI, Committee, or Participant).
 */
void memberAttendance(String cardUID, PresenceOption option) {
    String callbackData;
    JsonDocument doc, callbackDoc;
    callbackDoc["message"] = "Member Card Id Detected!";
    callbackDoc["status"] = "CARD_DETECTED";

    JsonObject data = callbackDoc["data"].to<JsonObject>();
    data["cardId"] = cardUID;
    serializeJson(callbackDoc, callbackData);
    btManager.sendData(callbackData);

    // ====[ Wait for data from the Bluetooth device with a timeout ]====
    bool dataReceived = false;
    const unsigned long TIMEOUT_MS = 60000;
    unsigned long startTime = millis();

    while (millis() - startTime < TIMEOUT_MS) {
        esp_task_wdt_reset();

        if (btManager.hasData()) {
            String receivedData = btManager.receiveData();
            log_d("Received Data: %s", receivedData.c_str());

            DeserializationError deserializeError =
                deserializeJson(doc, receivedData);

            if (deserializeError != deserializeError.Ok) {
                log_e("Deserialize data failed: %s", deserializeError.c_str());

                callbackData = "";
                callbackDoc.clear();
                callbackDoc["message"] = "Failed to deserialize data!";
                callbackDoc["message_locale"] =
                    "notification.attendance.description.decode_"
                    "error";
                callbackDoc["status"] = "DESERIALIZE_FAILED";

                serializeJson(callbackDoc, callbackData);
                btManager.sendData(callbackData);
                continue;
            }
            dataReceived = true;
            break;
        }
        vTaskDelay(pdMS_TO_TICKS(
            100)); // Wait for 100 milliseconds before checking again
    }
    // ==================================================================

    // If no data was received from the Bluetooth device within the timeout period, send a timeout message
    if (!dataReceived) {
        log_w("Timeout: No data received from Bluetooth!");

        callbackData = "";
        callbackDoc.clear();
        callbackDoc["message"] = "Timeout: No data received!";
        callbackDoc["status"] = "TIMEOUT_NO_DATA";

        serializeJson(callbackDoc, callbackData);
        btManager.sendData(callbackData);
        return;
    }

    String status = doc["status"].as<String>();
    if (status == "MEMBER_NOT_YET_ATTENDANCE") {
        String memberId = doc["data"]["memberId"].as<String>();
        String name = doc["data"]["nama"].as<String>();
        String nim = doc["data"]["nim"].as<String>();
        String division = doc["data"]["divisi"].as<String>();

        log_d("Member Id: %s", memberId.c_str());
        log_d("Name: %s", name.c_str());
        log_d("NIM: %s", nim.c_str());
        log_d("Division: %s", division.c_str());

        HashMap<String, String> attendanceData;
        attendanceData.put("uid", cardUID);
        attendanceData.put("role", getPresenceOptionName(option));

        char message[128];
        String currentDate = getNetworkDate();

        bool isSuccess = false;
        if (modemMutex != NULL &&
            xSemaphoreTake(modemMutex, pdMS_TO_TICKS(20000)) == pdTRUE) {
            esp_task_wdt_reset();
            isSuccess =
                dbManager.createData("/api/log/masuk", attendanceData.toJson());
            esp_task_wdt_reset();
            xSemaphoreGive(modemMutex);
        }

        callbackData = "";
        callbackDoc.clear();
        if (isSuccess) {
            log_i("Successfully wrote data to API Server!");
            log_i("Member with Card Id %s doing Log In attendance on %s!",
                  cardUID.c_str(), currentDate.c_str());

            snprintf(message, sizeof(message),
                     "Member with Card Id %s successfully to attend on active "
                     "event!",
                     cardUID.c_str());

            callbackDoc["message"] = message;
            callbackDoc["message_locale"] =
                "notification.attendance.description.on_attend.success";
            callbackDoc["status"] = "MEMBER_SUCCESS_ATTENDANCE";

            JsonObject data = callbackDoc["data"].to<JsonObject>();
            data["cardId"] = cardUID;

            serializeJson(callbackDoc, callbackData);
            btManager.sendData(callbackData);

            display.setTextColor(TFT_BLACK);
            display.setCursor((display.width() - 180) / 2,
                              (display.height() + 130) / 2);
            display.print("ID Card Detected!");
            display.setTextColor(TFT_WHITE);
            display.setCursor((display.width() - 160) / 2,
                              (display.height() + 130) / 2);
            display.print("Success Log In!");

            showMemberData(memberId);
        } else {
            log_e("Failed to write data to API Server!");

            snprintf(message, sizeof(message),
                     "Member with Card Id %s failed to attend on active "
                     "event!",
                     cardUID.c_str());

            callbackDoc["message"] = message;
            callbackDoc["message_locale"] =
                "notification.attendance.description.on_attend.failed";
            callbackDoc["status"] = "MEMBER_FAILED_ATTENDANCE";

            JsonObject data = callbackDoc["data"].to<JsonObject>();
            data["cardId"] = cardUID;

            serializeJson(callbackDoc, callbackData);
            btManager.sendData(callbackData);

            display.setTextColor(TFT_BLACK);
            display.setCursor((display.width() - 180) / 2,
                              (display.height() + 130) / 2);
            display.print("ID Card Detected!");
            display.setTextColor(TFT_WHITE);
            display.setCursor((display.width() - 210) / 2,
                              (display.height() + 130) / 2);
            display.print("Failed to Attendance!");
        }
    } else {
        log_e("Error: %s", doc["message"].as<String>().c_str());
    }

    vTaskDelay(pdMS_TO_TICKS(2500));
}

// TODO: Add loading animation in OLED LCD when marking member attendance to Database and add display message in OLED LCD
/**
 * @brief Manually mark attendance for a member.
 * This function allows the user to manually enter a member's name
 * to mark their attendance. It prompts the user for input and
 * saves the attendance data to the PostmanAPI Server.
 */
void manualAttendance() {
    // ====[ Wait for data from the Bluetooth device with a timeout ]====
    String callbackData;
    JsonDocument doc, callbackDoc;
    bool dataReceived = false;
    const unsigned long TIMEOUT_MS = 60000;
    unsigned long startTime = millis();

    while (millis() - startTime < TIMEOUT_MS) {
        esp_task_wdt_reset();

        if (btManager.hasData()) {
            String receivedData = btManager.receiveData();
            log_d("Received Data: %s", receivedData.c_str());

            if (receivedData.equalsIgnoreCase("Cancel")) {
                log_i("Manual Attendance canceled via Bluetooth.");
                return;
            }

            DeserializationError deserializeError =
                deserializeJson(doc, receivedData);

            if (deserializeError != deserializeError.Ok) {
                log_e("Deserialize data failed: %s", deserializeError.c_str());

                callbackData = "";
                callbackDoc.clear();
                callbackDoc["message"] = "Failed to deserialize data!";
                callbackDoc["message_locale"] =
                    "notification.attendance.description.decode_"
                    "error";
                callbackDoc["status"] = "DESERIALIZE_FAILED";

                serializeJson(callbackDoc, callbackData);
                btManager.sendData(callbackData);
                continue;
            }
            dataReceived = true;
            break;
        }
        vTaskDelay(pdMS_TO_TICKS(
            100)); // Wait for 100 milliseconds before checking again
    }
    // ==================================================================

    if (!dataReceived)
        return;

    String status = doc["status"].as<String>();
    String type = doc["manual_type"].as<String>();
    String nim = doc["data"]["nim"].as<String>();

    if (status == "MEMBER_NOT_YET_ATTENDANCE") {
        String memberId = doc["data"]["memberId"].as<String>();
        String cardUID = doc["data"]["cardUID"].as<String>();
        String name = doc["data"]["nama"].as<String>();
        String attendanceMode = doc["data"]["attendance_mode"].as<String>();

        log_d("Member Id: %s", memberId.c_str());
        log_d("Name: %s", name.c_str());
        log_d("NIM: %s", nim.c_str());

        HashMap<String, String> attendanceData;
        attendanceData.put("nim", nim);
        attendanceData.put("nama", name);
        attendanceData.put("role", attendanceMode);

        char message[128];
        String currentDate = getNetworkDate();

        bool isSuccess = false;
        if (modemMutex != NULL &&
            xSemaphoreTake(modemMutex, pdMS_TO_TICKS(20000)) == pdTRUE) {
            esp_task_wdt_reset();
            isSuccess = dbManager.createData("/api/log/" + type,
                                             attendanceData.toJson());
            esp_task_wdt_reset();
            xSemaphoreGive(modemMutex);
        }

        callbackData = "";
        callbackDoc.clear();
        if (isSuccess) {
            log_i("Successfully wrote data to API Server!");
            log_i("Member with NIM %s doing manual Log In attendance on %s!",
                  nim.c_str(), currentDate.c_str());

            snprintf(message, sizeof(message),
                     "Member with NIM %s successfully to attend on active "
                     "event manually.",
                     nim.c_str());

            callbackDoc["message"] = message;
            callbackDoc["message_locale"] =
                "notification.attendance.description.on_manual.success";
            callbackDoc["status"] = "MEMBER_SUCCESS_MANUAL_ATTENDANCE";

            serializeJson(callbackDoc, callbackData);
            btManager.sendData(callbackData);

            display.setTextColor(TFT_BLACK);
            display.setCursor((display.width() - 180) / 2,
                              (display.height() + 130) / 2);
            display.print("ID Card Detected!");
            display.setTextColor(TFT_WHITE);
            display.setCursor((display.width() - 160) / 2,
                              (display.height() + 130) / 2);
            display.print("Success Log In!");

            // TODO: Add show member data on OLED LCD when manual attendance is successful
            // showMemberData(memberId);
        } else {
            log_e("Failed to write data to API Server!");

            snprintf(message, sizeof(message),
                     "Member with NIM %s failed to attend on active "
                     "event manually.",
                     nim.c_str());

            callbackDoc["message"] = message;
            callbackDoc["message_locale"] =
                "notification.attendance.description.on_manual.failed";
            callbackDoc["status"] = "MEMBER_FAILED_MANUAL_ATTENDANCE";

            serializeJson(callbackDoc, callbackData);
            btManager.sendData(callbackData);

            display.setTextColor(TFT_BLACK);
            display.setCursor((display.width() - 180) / 2,
                              (display.height() + 130) / 2);
            display.print("ID Card Detected!");
            display.setTextColor(TFT_WHITE);
            display.setCursor((display.width() - 210) / 2,
                              (display.height() + 130) / 2);
            display.print("Failed to Attendance!");
        }
    } else {
        log_e("Error: %s", doc["message"].as<String>().c_str());
    }

    vTaskDelay(pdMS_TO_TICKS(5000));
}

void rescanMemberCard() {
    HashMap<String, String> cardData;

    // Check if a card is present and read its UID
    if (!rfid.PICC_IsNewCardPresent() || !rfid.PICC_ReadCardSerial()) {
        log_i("Waiting for a card...");
        return;
    }

    log_i("New Card Detected! Ready to rescan member card data.");

    // Get the UID of the card
    String cardUID = "";
    for (byte i = 0; i < rfid.uid.size; i++) {
        cardUID += rfid.uid.uidByte[i] < 0x10 ? " 0" : " ";
        cardUID += String(rfid.uid.uidByte[i], HEX);
    }
    cardUID.trim();
    cardUID.toUpperCase();

    // Stop reading the card
    rfid.PICC_HaltA();
    rfid.PCD_StopCrypto1();

    // Send a message to the Bluetooth device indicating that a card has been detected
    String callbackData;
    JsonDocument doc, callbackDoc;
    callbackDoc["message"] = "New Member Card UID Detected!";
    callbackDoc["status"] = "NEW_CARD_DETECTED";

    JsonObject data = callbackDoc["data"].to<JsonObject>();
    data["newCardId"] = cardUID;
    serializeJson(callbackDoc, callbackData);
    btManager.sendData(callbackData);

    // ====[ Wait for data from the Bluetooth device with a timeout ]====
    bool dataReceived = false;
    const unsigned long TIMEOUT_MS = 15000;
    unsigned long startTime = millis();

    while (millis() - startTime < TIMEOUT_MS) {
        esp_task_wdt_reset();

        if (btManager.hasData()) {
            String receivedData = btManager.receiveData();
            log_d("Received Data: %s", receivedData.c_str());

            if (receivedData.equalsIgnoreCase("Cancel")) {
                log_i("Rescan card canceled via Bluetooth.");
                return;
            }

            DeserializationError deserializeError =
                deserializeJson(doc, receivedData);

            if (deserializeError != deserializeError.Ok) {
                log_e("Deserialize data failed: %s", deserializeError.c_str());

                callbackData = "";
                callbackDoc.clear();
                callbackDoc["message"] = "Failed to deserialize data!";
                callbackDoc["message_locale"] =
                    "notification.member.description.card.on_rescan.decode_"
                    "error";
                callbackDoc["status"] = "DESERIALIZE_FAILED";

                serializeJson(callbackDoc, callbackData);
                btManager.sendData(callbackData);
                continue;
            }
            dataReceived = true;
            break;
        }
        vTaskDelay(pdMS_TO_TICKS(
            100)); // Wait for 100 milliseconds before checking again
    }
    // ==================================================================

    // If no data was received from the Bluetooth device within the timeout period, send a timeout message
    if (!dataReceived) {
        log_w("Timeout: No data received from Bluetooth!");

        callbackData = "";
        callbackDoc.clear();
        callbackDoc["message"] = "Timeout: No data received!";
        callbackDoc["status"] = "TIMEOUT_NO_DATA";

        serializeJson(callbackDoc, callbackData);
        btManager.sendData(callbackData);
        return;
    }

    String status = doc["status"].as<String>();
    if (status == "CARD_EQUALS") {
        log_w("The new card UID is the same as the old card UID!");
        return;
    }

    // Extract member data from the received JSON document
    String memberId = doc["member_id"].as<String>();
    String oldCardUID = doc["old_card_uid"].as<String>();

    log_d("Member ID: %s", memberId.c_str());
    log_d("Old Card UID: %s", oldCardUID.c_str());
    log_d("New Card UID: %s", cardUID.c_str());

    cardData.put("uid", cardUID);

    // ====[ Send the member data to the API database ]====
    /**
     * This section sends the collected member data to the API database.
     * It uses the DatabaseManager to create a new entry in the database.
     * The response from the API is processed to determine if the operation
     * was successful or not, and appropriate messages are sent back via Bluetooth.
     */
    log_i("Write data to database...");

    char message[128];
    callbackData = "";
    callbackDoc.clear();

    bool isSuccess = false;
    if (modemMutex != NULL &&
        xSemaphoreTake(modemMutex, pdMS_TO_TICKS(20000)) == pdTRUE) {
        esp_task_wdt_reset();
        isSuccess =
            dbManager.updateData("/api/mahasiswa", memberId, cardData.toJson());
        esp_task_wdt_reset();
        xSemaphoreGive(modemMutex);
    }

    if (isSuccess) {
        log_i("Successfully updated data to API database!");

        snprintf(message, sizeof(message),
                 "Successfully updated member with New Card Id %s!",
                 cardUID.c_str());

        callbackDoc["message"] = message;
        callbackDoc["message_locale"] =
            "notification.member.description.on_rescan.success";
        callbackDoc["status"] = "RESCAN_CARD_SUCCESS";

        JsonObject data = callbackDoc["data"].to<JsonObject>();
        data["newCardId"] = cardUID;
        data["oldCardId"] = oldCardUID;
    } else {
        log_e("Failed to update data in API database!");

        snprintf(message, sizeof(message),
                 "Failed to update member with New Card Id %s!",
                 cardUID.c_str());

        callbackDoc["message"] = message;
        callbackDoc["message_locale"] =
            "notification.member.description.on_rescan.failed";
        callbackDoc["status"] = "RESCAN_CARD_FAILED";

        JsonObject data = callbackDoc["data"].to<JsonObject>();
        data["oldCardId"] = oldCardUID;
    }

    serializeJson(callbackDoc, callbackData);
    btManager.sendData(callbackData);
    // ====================================================

    vTaskDelay(pdMS_TO_TICKS(500));
    Serial.println();
}

/**
 * @brief Fetch the UID of the card.
 * This function checks if a card is present and reads its UID.
 * If a card is detected, it retrieves the UID and formats it as a string.
 *
 * @note The UID is returned as a pointer to a String object.
 * @return A pointer to a String containing the UID of the card.
 */
String *getCardUID() {
    if (!rfid.PICC_IsNewCardPresent() || !rfid.PICC_ReadCardSerial())
        return nullptr;

    Serial.println();
    log_i("Card Detected! Ready to read UID.");

    display.setTextColor(TFT_BLACK);
    display.setCursor((display.width() - 180) / 2,
                      (display.height() + 130) / 2);
    display.print("Tap Your ID Card!");
    display.setTextColor(TFT_WHITE);
    display.setCursor((display.width() - 180) / 2,
                      (display.height() + 130) / 2);
    display.print("ID Card Detected!");

    // Get the UID of the card
    String *memberUID = new String();
    for (byte i = 0; i < rfid.uid.size; i++) {
        *memberUID += rfid.uid.uidByte[i] < 0x10 ? " 0" : " ";
        *memberUID += String(rfid.uid.uidByte[i], HEX);
    }
    memberUID->trim();
    memberUID->toUpperCase();
    delay(500);

    // Stop reading the card
    rfid.PICC_HaltA();
    rfid.PCD_StopCrypto1();
    return memberUID;
}

/**
 * @brief Show the main menu.
 * This function displays the main menu options
 * on the Serial Monitor. It provides options for the user to
 * register member data, mark attendance, or access the event menu.
 */
void showMenu() {
    Serial.println();
    Serial.println("============] Menu Options [============");
    Serial.println("Press 1: Register member data");
    Serial.println("Press 2: Member attendance");
    Serial.println("========================================");
    Serial.println();

    display.fillScreen(TFT_BLACK);
    display.setCursor(40, 60);
    display.print("See Presence Manager");
    display.setCursor(40, 90);
    display.print("app for Menu Selection!");
}

/**
 * @brief Show the attendance options.
 * This function displays the attendance options
 * on the Serial Monitor. It provides options for
 * the user to attendance on active event.
 */
void showAttendanceOptions() {
    Serial.println();
    Serial.println("=========] Attendance Options [=========");
    Serial.println("Press 1: Attendance as Participant");
    Serial.println("Press 2: Attendance as Committee");
    Serial.println("Press 3: Attendance as BPHI");
    Serial.println("Press 4: Manual Attendance");
    Serial.println("========================================");
    Serial.println();

    display.fillScreen(TFT_BLACK);
    display.setCursor(40, 60);
    display.print("See Presence Manager");
    display.setCursor(40, 90);
    display.print("app for Menu Selection!");
}

/**
 * @brief Main loop function.
 * The loop function is empty because using FreeRTOS tasks
 * to handle the main functionality of the program.
 * All the tasks are running in parallel, so no need to
 * put any code in the loop function.
 * The tasks will run independently and handle their own logic.
 */
void loop() {
    // IGNORED
}

/**
 * @brief Handle displays a loading bar on the OLED screen.
 * This task will show a loading message with dots that
 * change every 500 milliseconds.
 *
 * @param pvParameters Pointer to the task parameters (not used).
 */
void TaskLoadingBar(void *pvParameters) {
    (void)pvParameters;

    int currentLoadingDot = 0;

    while (!stopLoading.load()) {
        currentLoadingDot++;
        int x = (display.width() - 100) / 2;
        int y = (display.height() + 120) / 2;

        display.setTextColor(TFT_BLACK);
        display.setCursor(x, y);
        display.print("Loading....");

        display.setTextColor(TFT_WHITE);
        display.setCursor(x, y);
        if (currentLoadingDot == 1)
            display.print("Loading.");
        else if (currentLoadingDot == 2)
            display.print("Loading..");
        else if (currentLoadingDot == 3)
            display.print("Loading...");
        else if (currentLoadingDot == 4)
            display.print("Loading....");
        else {
            display.print("Loading");
            currentLoadingDot = 0;
        }

        vTaskDelay(pdMS_TO_TICKS(500));
    }

    vTaskDelete(NULL);
}

/**
 * @brief Check SIM card quota via SMS.
 * This task will check the SIM card quota every 10 minutes
 * by sending an SMS to the service number and retrieving
 * the quota details. The quota details will be printed
 * to the Serial Monitor and can be sent to the Express backend.
 *
 * @param pvParameters Pointer to the task parameters (not used).
 */
void TaskSIMQuotaChecker(void *pvParameters) {
    (void)pvParameters;

    // Wait for 1 second before starting the quota check
    vTaskDelay(pdMS_TO_TICKS(1000));

    for (;;) {
        String quotaReply = "";
        bool quotaSuccess = false;

        log_i();
        log_i("Checking SIM card quota via SMS...");

        if (modemMutex != NULL &&
            xSemaphoreTake(modemMutex, pdMS_TO_TICKS(15000)) == pdTRUE) {
            quotaSuccess = modemManager.checkQuota("363", "USAGE", quotaReply);
            xSemaphoreGive(modemMutex);
        } else {
            log_w("[Quota] Modem busy, will retry next cycle.");
        }

        if (quotaSuccess && quotaReply.length() > 0) {
            log_d("Quota details received:");

            ArrayList<String> quotaDetails = splitString(quotaReply, ' ');

            if (quotaDetails.size() > 17) {
                String expiredDate = quotaDetails.get(5);
                String expiredTime = quotaDetails.get(6);
                expiredTime.remove(
                    expiredTime.length() -
                    1); // Remove the last character (e.g., "W" or "D")

                String expiredDateTime =
                    expiredDate + " " + expiredTime + ":00";
                String quotaLeft = quotaDetails.get(16);

                String quotaPrefix = quotaDetails.get(17);
                quotaPrefix.remove(
                    quotaPrefix.length() -
                    1); // Remove the last character (e.g., "MB" or "GB")

                String simQuotaLeft = quotaLeft + " " + quotaPrefix;

                log_d("Expired Date & Time: %s", expiredDateTime.c_str());
                log_d("SIM Quota Left: %s", simQuotaLeft.c_str());

                String callbackData;
                JsonDocument callbackDoc;
                callbackDoc["message"] = "SIM Quota Details Retrieved!";
                callbackDoc["type"] = "SIM_QUOTA_DETAILS";

                JsonObject data = callbackDoc["data"].to<JsonObject>();
                data["expiredDateTime"] = expiredDateTime;
                data["simQuotaLeft"] = simQuotaLeft;
                serializeJson(callbackDoc, callbackData);
                btManager.systemSendData(callbackData);
            } else {
                log_w(
                    "[Quota] Unexpected SMS format (only %d words). Raw: %s\n",
                    quotaDetails.size(), quotaReply.c_str());
            }
        } else {
            log_w("Could not retrieve quota details via SMS.");
        }

        log_i("Next quota check in 10 minutes...");
        log_i();

        vTaskDelay(pdMS_TO_TICKS(600000UL));
    }
}

/**
 * @brief Handles the menu options and system.
 * This main task runs in a loop and waits for user input
 * from the Serial Monitor. It processes the input and updates
 * the main menu option accordingly. It also shows the appropriate
 * menus based on the current main menu option.
 *
 * @param pvParameters Pointer to the task parameters (not used).
 */
void TaskMain(void *pvParameters) {
    (void)pvParameters;

    esp_task_wdt_add(NULL);

    for (;;) {
        esp_task_wdt_reset();

        // Check if the system is disconnected or no data is available
        if (!btManager.hasData()) {
            vTaskDelay(pdMS_TO_TICKS(1000));
            continue;
        }

        String receivedData = btManager.receiveData();
        if (receivedData != "" && menuOption == MenuOption::MAIN_MENU) {
            int options = receivedData.toInt();
            switch (options) {
            case 1:
                log_i("Opening register member data...");
                menuOption = MenuOption::REGISTER;

                if (registerTaskHandler != NULL) {
                    xTaskNotifyGive(
                        registerTaskHandler); // Notify the register task to start
                }

                esp_task_wdt_delete(NULL);

                ulTaskNotifyTake(
                    pdTRUE,
                    portMAX_DELAY); // Wait for the register task to complete

                esp_task_wdt_add(NULL);
                esp_task_wdt_reset();

                showMenu();
                break;
            case 2:
                log_i("Opening attendance member data...");
                menuOption = MenuOption::ATTENDANCE;

                if (attendanceTaskHandler != NULL) {
                    xTaskNotifyGive(
                        attendanceTaskHandler); // Notify the attendance task to start
                }

                esp_task_wdt_delete(NULL);

                ulTaskNotifyTake(
                    pdTRUE,
                    portMAX_DELAY); // Wait for the attendance task to complete

                esp_task_wdt_add(NULL);
                esp_task_wdt_reset();

                showMenu();
                break;
            case 3:
                log_i("Opening rescan member card...");
                menuOption = MenuOption::RESCAN_CARD;

                if (rescanCardTaskHandler != NULL) {
                    xTaskNotifyGive(
                        rescanCardTaskHandler); // Notify the rescan card task to start
                }

                esp_task_wdt_delete(NULL);

                ulTaskNotifyTake(
                    pdTRUE,
                    portMAX_DELAY); // Wait for the rescan card task to complete

                esp_task_wdt_add(NULL);
                esp_task_wdt_reset();

                showMenu();
                break;
            default:
                log_w("Invalid menu option!");
            }
        }
        vTaskDelay(pdMS_TO_TICKS(500));
    }
}

/**
 * @brief Handle member registration.
 * This task runs in a loop and waits for the main menu option to be set to
 * REGISTER. When it is, calls the @ref registerMember function to register
 * the member data.
 *
 * @param pvParameters Pointer to the task parameters (not used).
 */
void TaskRegister(void *pvParameters) {
    (void)pvParameters;

    for (;;) {
        ulTaskNotifyTake(pdTRUE,
                         portMAX_DELAY); // Wait for notification to start
        esp_task_wdt_add(NULL);

        log_i("[Register Task] Active");

        bool promptDrawn = false;

        while (menuOption == MenuOption::REGISTER) {
            esp_task_wdt_reset();

            if (btManager.hasData()) {
                String receivedData = btManager.receiveData();
                if (receivedData.equalsIgnoreCase("Cancel")) {
                    log_i("Registration canceled. Returning to main menu...");
                    break;
                }
            }

            String *uid = getCardUID(); // Get the UID of the card

            // Check if the member UID card is valid
            if (uid != nullptr) {
                log_i(
                    "Member Card Detected! Ready to register new member data.");
                    
                String cardUID = *uid;
                registerMember(cardUID);

                delete uid;
                uid = nullptr;
                promptDrawn = false;
            } else if (!promptDrawn) {
                log_i("Please put member id card into RFID Reader...");

                display.fillScreen(TFT_BLACK);
                display.pushImage(90, 20, idCardIconWidth, idCardIconHeight,
                                  idCardIcon);
                display.setCursor((display.width() - 180) / 2,
                                  (display.height() + 130) / 2);
                display.print("Tap Your ID Card!");

                promptDrawn = true;
            }
            vTaskDelay(pdMS_TO_TICKS(500));
        }

        esp_task_wdt_delete(NULL);

        menuOption = MenuOption::MAIN_MENU;
        if (mainTaskHandler != NULL) {
            xTaskNotifyGive(mainTaskHandler);
        }
    }
}

/**
 * @brief Handle member attendance.
 * This task runs in a loop and waits for the main menu option to be set to
 * ATTENDANCE. When it is, it checks for a card UID and calls the
 * @ref memberAttendance function to mark the   member attendance.
 *
 * @param pvParameters Pointer to the task parameters (not used).
 */
void TaskAttendance(void *pvParameters) {
    (void)pvParameters;

    for (;;) {
        ulTaskNotifyTake(pdTRUE,
                         portMAX_DELAY); // Wait for notification to start

        esp_task_wdt_add(NULL);

        log_i("[Attendance Task] Active");
        showAttendanceOptions();

        bool promptDrawn = false;

        while (menuOption == MenuOption::ATTENDANCE) {
            esp_task_wdt_reset();

            if (btManager.hasData()) {
                String receivedData = btManager.receiveData();
                if (receivedData.equalsIgnoreCase("Cancel")) {
                    if (presenceOption != PresenceOption::NONE) {
                        log_i("Attendance canceled. Returning to "
                              "attendance menu...");

                        presenceOption = PresenceOption::NONE;
                        showAttendanceOptions();
                    } else {
                        log_i("Attendance canceled. Returning to "
                              "main menu...");
                        break;
                    }
                }

                int option = receivedData.toInt();
                switch (option) {
                case 1:
                    log_i("Presence member as Participant...");
                    presenceOption = PresenceOption::PARTICIPANT;
                    break;
                case 2:
                    log_i("Presence member as Committee...");
                    presenceOption = PresenceOption::COMMITTEE;
                    break;
                case 3:
                    log_i("Presence member as BPHI...");
                    presenceOption = PresenceOption::BPHI;
                    break;
                case 4:
                    log_i("Manual attendance member...");
                    presenceOption = PresenceOption::MANUAL;
                    break;
                }
                promptDrawn = false;
            }

            if (presenceOption == PresenceOption::MANUAL) {
                log_i("Write member data manually to force it to attend!");

                display.fillScreen(TFT_BLACK);
                display.pushImage(90, 20, idCardIconWidth, idCardIconHeight,
                                  idCardIcon);
                display.setCursor(10, (display.height() + 130) / 2);
                display.print("Write member NIM to attend!");

                manualAttendance();
            } else if (presenceOption != PresenceOption::NONE) {
                String *uid = getCardUID(); // Get the UID of the card

                // Check if the member UID card is valid
                if (uid != nullptr) {
                    String memberUID = *uid;
                    memberAttendance(memberUID, presenceOption);

                    delete uid;
                    uid = nullptr;
                    promptDrawn = false;
                } else if (!promptDrawn) {
                    log_i("Please put member id card into RFID Reader...");

                    display.fillScreen(TFT_BLACK);
                    display.pushImage(90, 20, idCardIconWidth, idCardIconHeight,
                                      idCardIcon);
                    display.setCursor((display.width() - 180) / 2,
                                      (display.height() + 130) / 2);
                    display.print("Tap Your ID Card!");

                    promptDrawn = true;
                }
            }
            vTaskDelay(pdMS_TO_TICKS(500));
        }

        esp_task_wdt_delete(NULL);

        menuOption = MenuOption::MAIN_MENU;
        if (mainTaskHandler != NULL) {
            xTaskNotifyGive(mainTaskHandler);
        }
    }
}

void TaskRescanMemberCard(void *pvParameters) {
    (void)pvParameters;

    for (;;) {
        ulTaskNotifyTake(pdTRUE,
                         portMAX_DELAY); // Wait for notification to start
        esp_task_wdt_add(NULL);

        log_i("[Rescan Card Task] Active");

        while (menuOption == MenuOption::RESCAN_CARD) {
            esp_task_wdt_reset();

            if (btManager.hasData()) {
                String receivedData = btManager.receiveData();
                if (receivedData.equalsIgnoreCase("Cancel")) {
                    log_i("Rescan card canceled. Returning to main menu...");
                    break;
                }
            }

            rescanMemberCard();
            vTaskDelay(pdMS_TO_TICKS(500));
        }

        esp_task_wdt_delete(NULL);

        menuOption = MenuOption::MAIN_MENU;
        if (mainTaskHandler != NULL) {
            xTaskNotifyGive(mainTaskHandler);
        }
    }
}