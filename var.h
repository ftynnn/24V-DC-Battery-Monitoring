//====================WIFI====================//
String ssidList[10];
int ssidCount = 0;
int ssidIndex = 0;
bool wifiConnected = false;
volatile bool wifiScanning = false;
String connectedSSID = "";
String selectedSSID = "";

#define MAX_PASS 17
char password[MAX_PASS + 1] = {0};
int passIndex = 0;
int charIndex = 0;

const char charset[] =
  "abcdefghijklmnopqrstuvwxyz"
  "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
  "0123456789"
  "._-@#!?,:";

const int CHARSET_LEN = sizeof(charset) - 1;

const char* serverUrl = "https://script.google.com/macros/s/AKfycbwzL42zeBad2lZh5S3NzQwQiiURV0xdpbrZcbKaK_X6ZnIzX3tAQ8IY_k_gGHjw9ylqsQ/exec";

//unsigned long lastSend = 0;
//const unsigned long SEND_INTERVAL = 2000;

//====================PZEM====================//
ModbusMaster node;
#define RX_PIN 16
#define TX_PIN 17
HardwareSerial ModbusSerial(2);

#define MODBUS_BAUD 9600
#define PZEM_SLAVE_ID 0x01
static uint16_t NewshuntAddr = 0x0002;

#define CURRENT_CAL 1.264
#define VOLTAGE_CAL 1.000

#define batCapAh      36.0
#define batCalVolt    29.0
#define batFull       29.4
#define batEmpty      21.0

unsigned long lastMillis = 0;
float PZEMVoltage = 0;
float PZEMCurrent = 0;
float PZEMPower   = 0;
float PZEMEnergy  = 0;
float remainingAh = 0;
float usedAh      = 0;
float remainingHour = 0;
int remainH = 0;
int remainM = 0;

//====================MLX====================//
double new_emissivity = 0.95;
Adafruit_MLX90614 mlx = Adafruit_MLX90614();
float calibration_offset = 3.0;
float ambient, calibratedObject;
float cutoffTemp = 40.0;

//====================LCDI2C====================//
LiquidCrystal_I2C lcd(0x27, 20, 4);

enum MainMenu {
  MENU_WIFI,
  MENU_PZEM,
  MENU_MLX
};

enum UIWiFi {
  SCAN_WIFI,
  INPUT_PASS,
  CONNECTING
};

MainMenu mainMenu = MENU_WIFI;
UIWiFi uWiFi = SCAN_WIFI;

//volatile UIWiFi uWiFi = SCAN_WIFI;

//====================ACTUATOR====================//
#define pelti1 32
#define pelti2 33
#define BTN_UP     12
#define BTN_DOWN   13
#define BTN_ENTER  14
#define BTN_BACK   27

QueueHandle_t btnQueue;

enum BtnEvent {
  UP_PRESS, UP_HOLD,
  DOWN_PRESS, DOWN_HOLD,
  ENTER_PRESS, ENTER_LONG,
  BACK_PRESS, BACK_LONG
};

//====================ETC====================//
bool fanState = false;
uint8_t menuIndex = 0;
uint8_t subMenuIndex = 0;
bool inSubMenu = false;
bool editMode = false;
uint8_t editPos = 0;
