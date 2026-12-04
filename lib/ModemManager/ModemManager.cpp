#include <ModemManager.h>

ModemManager::ModemManager(TinyGsm &modem) : modem(modem) {}

bool ModemManager::begin(char *apn, ServerSSLVersion sslVersion,
                         String userAgent, uint32_t timeout) {
    log_i("Waiting for modem boot...");
    delay(1000);

    if (!waitForModem(timeout)) {
        log_e("Modem initialization failed.");
        return false;
    }

    log_i("Initializing modem...");

    if (!modem.init()) {
        log_e("ERROR: modem.init() failed.");
        return false;
    }

    log_i("Modem initialized.");
    log_i("Configuring modem settings...");

    modem.setBaud(115200);
    modem.sendAT(GF("&W"));
    modem.waitResponse(1000L);

    modem.sendAT(GF("+CNMP=38"));
    modem.waitResponse(1000L);
    modem.sendAT(GF("&W"));
    modem.waitResponse(1000L);

    modem.sendAT(GF("+CSCLK=0"));
    modem.waitResponse(1000L);

    log_i("Modem settings configured.");

    if (!waitForSim(timeout)) {
        log_e("ERROR: No SIM card ready.");
        return false;
    }

    log_i("Waiting for cellular network...");

    if (!modem.waitForNetwork(120000L)) {
        log_e("ERROR: Network registration failed.");
        return false;
    }

    log_i("Network registered.");

    int signal = modem.getSignalQuality();
    log_i("Signal quality: %d", signal);
    log_i("Connecting to cellular data...");

    if (!modem.gprsConnect(apn)) {
        log_e("ERROR: GPRS connection failed.");
        return false;
    }

    log_i("Cellular data connected.");
    log_i("IP address: %s", modem.localIP().toString().c_str());

    this->apn = apn;
    this->sslVersion = sslVersion;
    modem.https_set_user_agent(userAgent);
    log_i("Modem configured successfully.");
    return true;
}

bool ModemManager::end() {
    log_i("Ending HTTPS session...");

    modem.https_end();

    log_i("HTTPS session ended.");
    log_i("Disconnecting from cellular data...");

    if (!modem.gprsDisconnect()) {
        log_e("ERROR: Failed to disconnect from GPRS.");
        return false;
    }

    log_i("Cellular data disconnected.");
    return true;
}

bool ModemManager::ensureReady() {
    if (!modem.isGprsConnected()) {
        log_i("GPRS disconnected. Reconnecting before request...");
        if (!reconnectModem(30000, 5)) {
            return false;
        }
    }

    while (modem.stream.available()) {
        modem.stream.read();
    }
    return true;
}

bool ModemManager::waitForModem(uint32_t timeout) {
    log_i("Waiting for modem...");
    uint32_t start = millis();

    while (millis() - start < timeout) {
        delay(500);

        if (modem.testAT(3000)) {
            log_i("Modem responded to AT.");
            return true;
        }

        log_i("Waiting for modem AT response...");
    }

    log_e("ERROR: Modem did not respond within timeout.");
    return false;
}

bool ModemManager::waitForSim(uint32_t timeout) {
    log_i("Checking SIM card...");

    uint32_t start = millis();

    while (millis() - start < timeout) {
        if (modem.getSimStatus() == SIM_READY) {
            log_i("SIM Card ready!");
            return true;
        }

        log_w("SIM not ready / not detected. Retrying...");

        modem.sendAT(GF("+CFUN=0"));
        modem.waitResponse(3000L);
        delay(1000);

        modem.sendAT(GF("+CFUN=1"));
        modem.waitResponse(5000L);
        delay(2000);
    }

    log_e("ERROR: SIM card detection timed out.");
    return false;
}

bool ModemManager::reconnectModem(uint32_t timeout, int retryCount) {

    if (!modem.isNetworkConnected()) {
        log_i("Modem is not connected to the network. Attempting to "
              "reconnect...");
        if (!modem.waitForNetwork(timeout)) {
            log_e("ERROR: Network registration failed.");
            return false;
        }

        log_i("Network re-registered.");
    }

    for (uint8_t attempt = 1; attempt <= retryCount; attempt++) {
        log_i("[Cellular] GPRS connect attempt %d/%d...", attempt, retryCount);

        modem.gprsDisconnect();
        delay(1000);

        if (modem.gprsConnect(apn)) {
            log_i("[Cellular] GPRS reconnected successfully.");
            log_i("[Cellular] New IP: %s", modem.localIP().toString().c_str());
            return true;
        }

        delay(2000);
    }

    log_e("[Cellular] GPRS failed. Soft-resetting modem stack...");
    modem.init();
    modem.waitForNetwork(60000L);

    if (modem.gprsConnect(apn)) {
        log_i("[Cellular] Recovered after modem reinit.");
        return true;
    }

    log_e("[Cellular] FATAL: Could not restore data connection.");
    return false;
}

bool ModemManager::checkQuota(const char *shortcode, const char *keyword,
                              String &reply) {
    modem.https_end();

    while (modem.stream.available()) {
        modem.stream.read();
    }

    modem.sendAT(GF("+CMGF=1"));
    if (modem.waitResponse(2000L) != 1) {
        log_e("Failed to set SMS text mode.");
        return false;
    }

    modem.sendAT(GF("+CMGD=1,4"));
    modem.waitResponse(5000L);

    log_i("Requesting quota info from %s: %s...", shortcode, keyword);
    if (!modem.sendSMS(shortcode, keyword)) {
        log_e("Failed to send inquiry SMS.");
        return false;
    }

    log_i("Waiting for carrier SMS response...");
    uint32_t start = millis();
    bool messageFound = false;

    while (millis() - start < 35000L) {
        delay(3000);

        modem.sendAT(GF("+CMGR=1"));

        if (modem.waitResponse(2000L, GF("+CMGR:")) == 1) {
            String header = modem.stream.readStringUntil('\n');

            String body = modem.stream.readStringUntil('\n');
            body.trim();

            modem.waitResponse(1000L);

            if (body.length() > 0) {
                reply = body;
                log_i("[SMS Received from %s]: %s", shortcode, reply.c_str());
                messageFound = true;
                break;
            }
        }
    }

    modem.sendAT(GF("+CMGD=1,4"));
    modem.waitResponse(2000L);

    return messageFound;
}

bool ModemManager::isModemConnected() {
    if (!modem.isGprsConnected()) {
        log_e("ERROR: Modem is not connected to GPRS.");
        return false;
    }
    return true;
}