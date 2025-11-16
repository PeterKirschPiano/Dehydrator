#include <MAX6675.h>

//LCD
#include <LiquidCrystal_I2C.h>
LiquidCrystal_I2C lcd(0x27, 16, 2);

//DHT22
#include "DHT.h"
#define DHTTYPE DHT22
#define DHT22_Pin 7
DHT dht(DHT22_Pin, DHTTYPE);

//RotaryEncoderSwitch
#define inputSW 4
bool sw;  //Switch
int swValue;
bool lastSwValue = 1;

//RotaryEncoder
#define inputCLK 2
#define inputDT 3
int aState;
int aLastState;

//Variables
#define FAN 5   //FAN RelayPin
#define HEATER 6  //HEATERERer RelayPin
#define USER_TEMPERATURE_MAX 75 //limit maximal User Temperatur
#define USER_HUMIDITY_MAX 90 //limit maximal User Humidity
#define RELAY_PERIOD 2000 //interval in which the Relay can Switch on or off - prevents excessiv Clicking
#define LCD_PERIOD 10      //intervall for refresh LCD

int user_temperature = 50;  //User Temperature Value
int user_humidity = 50;   //User Humidity Value

int tempHumMenuVal = 1; //MenuVal - switches between User control of Humidity and Temp

unsigned long millis_old_relay = 0;
unsigned long millis_old_lcd = 0;

int meassured_temperatur = 0; //the messeaured Temperatur inside the Dehydrator
int meassured_humidity = 0; //the messeaure Humidity inside the Dehydrator

void setup() {
  Serial.begin(9600);
  pinMode(FAN, OUTPUT);
  pinMode(HEATER, OUTPUT);

  //Rotary Encoder
  pinMode(inputCLK, INPUT);        //CLKPin
  pinMode(inputDT, INPUT);         //DTPin
  pinMode(inputSW, INPUT_PULLUP);  //SwitchPin

  // set up the LCD's number of columns and rows:
  lcd.init();      /*LCD display initialized*/
  lcd.clear();     /*Clear LCD Display*/
  lcd.backlight(); /*Turn ON LCD Backlight*/
  lcd.begin(16, 2);
  lcd.setCursor(0, 0);
  lcd.print("Te Hu MaxT MaxH");

  dht.begin();
}

void loop() {

  //read Hum and Temp
  readHumTemp();
  //Temp und Hum-Limitierung
  limit_user_temp_hum();

  //Function to switch between TemperatureInterrupt and HumidityInterrupt
  readSW();

  // Detach the previous interrupt
  detachInterrupt(digitalPinToInterrupt(inputCLK));

  // Switch-Anweisung für AttachInterrupt
  switch (tempHumMenuVal) {
    case 1:  // SetTemperature
      attachInterrupt(digitalPinToInterrupt(inputCLK), rotaryTemp, CHANGE);
      break;
    case 2:  // SetHumidity
      attachInterrupt(digitalPinToInterrupt(inputCLK), rotaryHum, CHANGE);
      break;
  }

  //CheckTempHum and Switch Relays
  checkTempHum();

  //Set LCD and format the Output
  setLcd();
}

//EXTERNAL FUNCTIONS
//Rotary heaterVal
void rotaryTemp() {
  aState = digitalRead(inputCLK);
  if (aState != aLastState) {
    if (digitalRead(inputDT) != aState) {
      user_temperature += 5;
    } else {
      user_temperature -= 5;
    }
  }
  aLastState = aState;
}

//Rotary heaterVal
void rotaryHum() {
  aState = digitalRead(inputCLK);
  if (aState != aLastState) {
    if (digitalRead(inputDT) != aState) {
      user_humidity += 5;
    } else {
      user_humidity -= 5;
    }
  }
  aLastState = aState;
}

//Read if Switch Button is pressed
void readSW() {
  sw = digitalRead(inputSW);
  if (sw == 0 && lastSwValue == 1) {
    tempHumMenuVal++;
    if (tempHumMenuVal > 2) {
      tempHumMenuVal = 1;
    }
  }
  lastSwValue = sw;
}

bool check_millis(unsigned long* specific_old, int specific_period){
  if(millis() - *specific_old >= specific_period){
    *specific_old = millis();
    return true;
  }
  else
    return false; 
}


void checkTempHum() {
  //limit relay on off cycle to a specific time so its not clicking 100/s
  if (millis() - millis_old_relay >= RELAY_PERIOD) {

    //If the acctual Temp (h) exceeds the desired Temp Value the Relay (NO) will switch LOW hence the Heater will turn off
    if (meassured_temperatur >= user_temperature) {
      digitalWrite(HEATER, LOW);
    } else {
      digitalWrite(HEATER, HIGH);
    }

    //If the acctual Humidity (h) exceeds the desired Hum Value Relay (NO) will switch HIGH hence the FAN will start to blow out the AIR
    if (meassured_humidity >= user_humidity) {
      digitalWrite(FAN, HIGH);
    } else {
      digitalWrite(FAN, LOW);
    }
    millis_old_relay = millis();
  }
}

void setLcd() {
  if (millis() - millis_old_lcd >= LCD_PERIOD) {


    //Setting the 4 Kategories on the LCD
    lcd.setCursor(0, 1);
    lcd.print(meassured_temperatur);

    lcd.setCursor(3, 1);
    lcd.print(meassured_humidity);

    lcd.setCursor(6, 1);
    lcd.print("   ");

    lcd.setCursor(6, 1);
    lcd.print(user_temperature);

    lcd.setCursor(11, 1);
    lcd.print("   ");

    lcd.setCursor(11, 1);
    lcd.print(user_humidity);

    millis_old_lcd = millis();
  }
}

void readHumTemp() {
  // Read humidity and assign Variable
  meassured_humidity = dht.readHumidity();
  // Read temperature and assign Variable
  meassured_temperatur = dht.readTemperature();
}

void limit_user_temp_hum() {
  user_temperature = constrain(user_temperature, 10, USER_TEMPERATURE_MAX);
  user_humidity = constrain(user_humidity, 10, USER_HUMIDITY_MAX);
}
