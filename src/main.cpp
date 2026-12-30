#include <Arduino.h>
#include <FastLED.h>

#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClient.h>

#include "WebPage.h"

#include "NVMData.h"
#include "DynamicData.h"

//for Parsing the XML and atomic for dual use of variable
#include <string>
#include <atomic>
TaskHandle_t frequencyTaskHandle = nullptr;


// prefenition
std::atomic<float> frequency{-1.0f};
std::atomic<bool> fetching{false};
std::atomic<float> lastHz{-1.0f};

double frequenzIndexing();

void frequencyTask(void* parameter) {
    while (true) {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);

        frequency = frequenzIndexing();
        fetching = false;
    }

}

WebPage webPage;

#define PIN_WS2812B 2
#define NUM_PIXELS 144 //change this to the number of LEDs in your strip

// LED array and other variables
CRGB leds[NUM_PIXELS];

// scale a reference index (designed for 144 (base value) pixels) to the current NUM_PIXELS
static int scaled_index(int referenceIndex) {
const int base = 144; // original reference length
int v = (NUM_PIXELS * referenceIndex + base/2) / base;
if (v < 1) v = 1;
if (v > NUM_PIXELS - 1) v = NUM_PIXELS - 1;
return v;
}

int counter = scaled_index(1);
int scndcounter = scaled_index(36);
int thrdcounter = scaled_index(72);
int fourcounter = scaled_index(108);
int fithcounter = scaled_index(143);
int timecounter = 0;
const int customColorOffset = scaled_index(5);

int c11 = scaled_index(20);
int c12 = scaled_index(40);
int c13 = scaled_index(60);
int c14 = scaled_index(84);
int c17 = scaled_index(104);
int c18 = scaled_index(124);

//Light variables (setup for the scenes)
int randomNum = 0;
int endcounter = 0;
int secondEndTimer = 0;
int oldScene = 0;
bool counterended = true;
bool counterhasended = false;
bool phase1 = false;

//defined Time and Delays
static const int delayTime_ms = 5;
static const int SECONDS_10 = 2000;

void checkNetworkSet() {
  if(DynamicData::get().setNewNetwork == true)
  {
    if(webPage.newNetworkSet == true)
    {
      DynamicData::get().setNewNetwork = false;
      webPage.newNetworkSet = false;
      NVMData::get().StoreNetData();
    }
  }
  else
  {
    DynamicData::get().setNewNetwork = false;
  }
}

void setupWiFi() {
  String hostname = "LightStripAaron";
  if (NVMData::get().NetDataValid() == false) {
    DynamicData::get().setNewNetwork = true;
    Serial.println(WiFi.macAddress());
    WiFi.mode(WIFI_AP);
    WiFi.softAP(hostname.c_str(), "123Power");
    delay(1000);
    Serial.println(WiFi.softAPIP());
    DynamicData::get().ipaddress = WiFi.softAPIP().toString();
  }
  else {
    WiFi.mode(WIFI_STA);
    WiFi.setHostname(hostname.c_str());
    Serial.printf("SSID = %s\n", NVMData::get().GetNetName().c_str());
    WiFi.begin(NVMData::get().GetNetName().c_str(), NVMData::get().GetNetPassword().c_str());
    Serial.println(WiFi.macAddress());
    int maxWaitForNet = 0;
    while (WiFi.status() != WL_CONNECTED) {
      delay(delayTime_ms);
      if (maxWaitForNet < SECONDS_10) {
        maxWaitForNet++;
      }
      else {
        Serial.print(".");
        WiFi.disconnect();
        WiFi.begin(NVMData::get().GetNetName().c_str(), NVMData::get().GetNetPassword().c_str());
        DynamicData::get().incErrorCounter("Wifi startup");
        maxWaitForNet = 0;
      }
    }
    Serial.println("");
    Serial.println("connected");
    Serial.println(WiFi.localIP());
    Serial.println(WiFi.dnsIP());
    DynamicData::get().ipaddress = WiFi.localIP().toString();
  }
}

void setup() {
  FastLED.addLeds<NEOPIXEL, PIN_WS2812B>(leds, NUM_PIXELS);
  Serial.begin(115200);

  //getting dynamic data from the Website (the setup)
  NVMData::get().Init();
  DynamicData::get().Init();
  Serial.println("NetName: "+  NVMData::get().GetNetName());
  setupWiFi();
  webPage.Init();
  xTaskCreate(
    frequencyTask,
    "FrequencyTask",
    8192,
    nullptr,
    1,
    &frequencyTaskHandle
);
}


double frequenzIndexing() {
    if (WiFi.status() != WL_CONNECTED)
        return -1;

    WiFiClientSecure client;
    client.setInsecure();

    HTTPClient http;

    if (!http.begin(client,
        "https://dat.netzfrequenzmessung.de:9080/frequenz.xml"))
        return -1;

    http.setConnectTimeout(2000);
    http.setTimeout(2000);

    if (http.GET() != 200) {
        http.end();
        return -1;
    }

    String response = http.getString();
    http.end();

    int start = response.indexOf("<f>");
    int end = response.indexOf("</f>");

    if (start == -1 || end <= start + 3)
        return -1;

    double value = response.substring(start + 3, end).toDouble();

    return value > 0 ? value : -1;
}



void twoPhaseLights() {
  if(phase1&&counterended){
    fill_solid(leds, NUM_PIXELS/2+NUM_PIXELS/2, CRGB::Red);
    fill_solid(leds, NUM_PIXELS/2, CRGB::Blue);
    phase1 = false;
    counterended = false;
    counterhasended = false;
  }
  
  else if(!phase1&&counterended){
    fill_solid(leds, NUM_PIXELS/2+NUM_PIXELS/2, CRGB::Blue);
    fill_solid(leds, NUM_PIXELS/2, CRGB::Red);
    phase1 = true;
    counterended = false;
    counterhasended = false;
  }

  if(counterhasended){
    fill_solid(leds, NUM_PIXELS, CRGB::Black);
    counterhasended = false;
  }
  FastLED.setBrightness(DynamicData::get().brightness);
  FastLED.show(); 
  endcounter++;

  if(endcounter == DynamicData::get().waittime-1) {
    counterhasended = true;
  }

  if(endcounter >= DynamicData::get().waittime) {
    counterended = true;
    endcounter = 0;
  }
}


void lightStripTrafficAdvisor() {

  if(endcounter == DynamicData::get().waittime-1) {
    counterhasended = true;
  }

  if(endcounter >= DynamicData::get().waittime) {
    counterended = true;
    endcounter = 0;
  }
  if(counter < 2) {
    leds[NUM_PIXELS-1] = CRGB::Black;
  }
  else{
    leds[counter-2] = CRGB::Black;
  }

  if(fithcounter < 2) {
    leds[NUM_PIXELS-1] = CRGB::Black;
  }
  else{
    leds[fithcounter-2] = CRGB::Black;
  }

  if(scndcounter < 2){
    leds[NUM_PIXELS-1] = CRGB::Black;
  }
  else{
    leds[scndcounter-2] = CRGB::Black;
  }

  if(thrdcounter < 2){
    leds[NUM_PIXELS-1] = CRGB::Black;
  }
  else{
    leds[thrdcounter-2] = CRGB::Black;
  }

  if(fourcounter < 2){
    leds[NUM_PIXELS-1] = CRGB::Black;
  }
  else{
    leds[fourcounter-2] = CRGB::Black;
  }

  if(counterended) {
    leds[counter] = CRGB::OrangeRed;
    leds[scndcounter] = CRGB::OrangeRed;
    leds[counter-1] = CRGB::OrangeRed;
    leds[scndcounter-1] = CRGB::OrangeRed;
    leds[thrdcounter] = CRGB::OrangeRed;
    leds[fourcounter] = CRGB::OrangeRed;
    leds[fithcounter] = CRGB::OrangeRed;
    leds[fithcounter-1] = CRGB::OrangeRed;
    FastLED.setBrightness(DynamicData::get().brightness);
    counterended= false;
  }


  FastLED.show();
  endcounter++;
  if(counterhasended) {
    counter++;
    scndcounter++;
    thrdcounter++;
    fourcounter++;
    fithcounter++;
    counterhasended = false;
	}

  if(fourcounter >= NUM_PIXELS){
    leds[fourcounter-1] = CRGB::Black;
    fourcounter = 1;
    leds[NUM_PIXELS-1] = CRGB::Black;
    leds[NUM_PIXELS-2] = CRGB::Black;
    leds[NUM_PIXELS-3] = CRGB::Black;
  }

  if(fithcounter >= NUM_PIXELS){
    leds[fithcounter-1] = CRGB::Black;
    fithcounter = 1;
    leds[NUM_PIXELS-1] = CRGB::Black;
    leds[NUM_PIXELS-2] = CRGB::Black;
    leds[NUM_PIXELS-3] = CRGB::Black;
  }

  if(scndcounter >= NUM_PIXELS){
    leds[scndcounter-1] = CRGB::Black;
    scndcounter = 1;
    leds[NUM_PIXELS-1] = CRGB::Black;
    leds[NUM_PIXELS-2] = CRGB::Black;
    leds[NUM_PIXELS-3] = CRGB::Black;
  }

  if(thrdcounter >= NUM_PIXELS){
    leds[thrdcounter-1] = CRGB::Black;
    thrdcounter = 1;
    leds[NUM_PIXELS-1] = CRGB::Black;
    leds[NUM_PIXELS-2] = CRGB::Black;
    leds[NUM_PIXELS-3] = CRGB::Black;
  }

  if(counter >= NUM_PIXELS){
    leds[counter-1] = CRGB::Black;
    counter = 1;
    leds[NUM_PIXELS-1] = CRGB::Black;
    leds[NUM_PIXELS-2] = CRGB::Black;
    leds[NUM_PIXELS-3] = CRGB::Black;
  } 
}

void warpCoreMode() {
  static int warpCorePhase = 0; 
  const int waveCount = scaled_index(4); // number of waves
  const int spatialScale = (waveCount * 256U) / NUM_PIXELS;
  const int gapThreshold = 88;

  for(int pixel = 0; pixel < NUM_PIXELS; pixel++) {
    const int pulse = sin8(pixel * spatialScale + warpCorePhase);
    if(pulse < gapThreshold) {
      leds[pixel] = CRGB::Black;
    }
    else {
      CRGB color = blend(CRGB(0, 12, 72), CRGB(0, 135, 255), pulse);
      if(pulse > 220) {
        color = blend(color, CRGB(200, 245, 255), (pulse - 220) * 7);
      }
      leds[pixel] = color;
    }
  }

  FastLED.setBrightness(DynamicData::get().brightness);
  
  FastLED.show();
  if(counterended) {
    warpCorePhase += spatialScale;
    counterended = false;
  }

  endcounter++;
  if(endcounter >= DynamicData::get().waittime) {
    counterended = true;
    endcounter = 0;
  }
}

void twoPhaseLightCustomColor() {
  if(phase1&&counterended){
    leds[c12-customColorOffset] = leds[c14-customColorOffset] = leds[c18-customColorOffset] = CRGB::Black;
    leds[c11-customColorOffset] = leds[c13-customColorOffset] = leds[c17-customColorOffset] = CRGB(DynamicData::get().red,DynamicData::get().green,DynamicData::get().blue);
    FastLED.setBrightness(DynamicData::get().brightness);
    phase1 = false;
    counterended = false;
    counterhasended = false;
  }
  
  else if(!phase1&&counterended){
    leds[c11] =  leds[c13]  = leds[c17] =  CRGB(DynamicData::get().red,DynamicData::get().green,DynamicData::get().blue);
    FastLED.setBrightness(DynamicData::get().brightness);
    leds[c12] = leds[c14] = leds[c18] = CRGB::Black;
    phase1 = true;
    counterended = false;
    counterhasended = false;
  }

  if(counterhasended){
    leds[c11] = leds[c12] = leds[c13] = leds[c14] = leds[c17] = leds[c18]  = CRGB::Black;
    leds[c11-customColorOffset] = leds[c12-customColorOffset] = leds[c13-customColorOffset] = leds[c14-customColorOffset] = leds[c17-customColorOffset] = leds[c18-customColorOffset]  = CRGB::Black;
  }

  FastLED.show(); 
  endcounter++;

  if(endcounter == DynamicData::get().waittime-1) {
    counterhasended = true;
  }

  if(endcounter >= DynamicData::get().waittime) {
    counterended = true;
    endcounter = 0;
  }
}

void offline() {
  fill_solid(leds, NUM_PIXELS, CRGB::Black);
  FastLED.show();
}

void RandomFlashingLights() {
  if (counterhasended && !counterended) {
    randomNum = rand() % NUM_PIXELS;
    leds[randomNum] = CRGB(DynamicData::get().red, DynamicData::get().green, DynamicData::get().blue);
    counterhasended = false;
    counterended = true;
    FastLED.setBrightness(DynamicData::get().brightness);
    FastLED.show();
  } 
  else if (counterended && counterhasended) {
    leds[randomNum] = CRGB::Black;
    counterended = false;
    counterhasended = false;
    FastLED.show();
  }

  secondEndTimer++;

  if (secondEndTimer >= DynamicData::get().waittime) {
    counterhasended = true;
    secondEndTimer = 0;
  }
  
}

void allOn() {
  fill_solid(leds, NUM_PIXELS, CRGB(DynamicData::get().red, DynamicData::get().green, DynamicData::get().blue));
  FastLED.setBrightness(DynamicData::get().brightness);
  FastLED.show();
}

void FullOnBlueBlackFlasher() {
  if (counterhasended && !counterended) {
    fill_solid(leds, NUM_PIXELS/2, CRGB::Black);
    fill_solid(leds+NUM_PIXELS/2, NUM_PIXELS/2, CRGB::Blue);
    FastLED.setBrightness(DynamicData::get().brightness);
    FastLED.show();
    counterended = true;
    counterhasended = false;
  } 
  else if (counterended && counterhasended) {
    fill_solid(leds, NUM_PIXELS/2, CRGB::Blue);
    fill_solid(leds+NUM_PIXELS/2, NUM_PIXELS/2, CRGB::Black);
    FastLED.setBrightness(DynamicData::get().brightness);
    counterended = false;
    counterhasended = false;
    FastLED.show();
  }

  secondEndTimer++;

  if (secondEndTimer >= DynamicData::get().waittime) {
    counterhasended = true;
    secondEndTimer = 0;
  }
}

void FullOnCustomBlackFlasher() {
  if (counterhasended && !counterended) {
    fill_solid(leds, NUM_PIXELS/2, CRGB::Black);
    fill_solid(leds+NUM_PIXELS/2, NUM_PIXELS/2, CRGB(DynamicData::get().red, DynamicData::get().green, DynamicData::get().blue));
    FastLED.setBrightness(DynamicData::get().brightness);
    FastLED.show();
    counterended = true;
    counterhasended = false;
  } 
  else if (counterended && counterhasended) {
    fill_solid(leds, NUM_PIXELS/2, CRGB(DynamicData::get().red, DynamicData::get().green, DynamicData::get().blue));
    fill_solid(leds+NUM_PIXELS/2, NUM_PIXELS/2, CRGB::Black);
    FastLED.setBrightness(DynamicData::get().brightness);
    counterended = false;
    counterhasended = false;
    FastLED.show();
  }

  secondEndTimer++;

  if (secondEndTimer >= DynamicData::get().waittime) {
    counterhasended = true;
    secondEndTimer = 0;
  }
}

void strobo(){
  if (counterhasended && !counterended) {
    fill_solid(leds, NUM_PIXELS, CRGB::White);
    FastLED.setBrightness(DynamicData::get().brightness);
    counterhasended = false;
    counterended = true;
    FastLED.show();
  } 
  else if (counterended && counterhasended) {
    fill_solid(leds, NUM_PIXELS, CRGB::Black);
    counterended = false;
    counterhasended = false;
    FastLED.show();
  }
  endcounter++;
  if (secondEndTimer >= 2) {
    counterhasended = true;
    secondEndTimer = 0;
  }
  if (endcounter >=DynamicData::get().waittime){
    secondEndTimer++;
    endcounter=0;
  }
}

void BlinkingLights(){
  if (counterhasended && phase1) {
    fill_solid(leds, NUM_PIXELS, CRGB(DynamicData::get().red, DynamicData::get().green, DynamicData::get().blue));
    FastLED.setBrightness(DynamicData::get().brightness);
    counterhasended = false;
    phase1 = false;
    FastLED.show();
  } 
  else if (counterhasended && !phase1) {
    fill_solid(leds, NUM_PIXELS, CRGB::Black);
    counterended = false;
    counterhasended = false;
    phase1 = true;
    FastLED.show();
  }
  endcounter++;
  if (endcounter >=DynamicData::get().waittime){
    endcounter=0;
    counterhasended = true;
  }
}

void IndicatorRight(){
  if(phase1&&counterended){
    fill_solid(leds, NUM_PIXELS, CRGB::OrangeRed);
    fill_solid(leds, NUM_PIXELS-NUM_PIXELS/6, CRGB::Black);
    phase1 = false;
    counterended = false;
  }
  
  else if(!phase1&&counterended){
    fill_solid(leds, NUM_PIXELS, CRGB::Black);
    phase1 = true;
    counterended = false;
  }

  FastLED.setBrightness(constrain(DynamicData::get().brightness, 0, 150));
  FastLED.show(); 
  endcounter++;

  if(endcounter >= 175) {
    counterended = true;
    endcounter = 0;
  }
}

void IndicatorLeft(){
  if(phase1&&counterended){
    fill_solid(leds, NUM_PIXELS/6, CRGB::OrangeRed);
    phase1 = false;
    counterended = false;
  }
  
  else if(!phase1&&counterended){
    fill_solid(leds, NUM_PIXELS, CRGB::Black);
    phase1 = true;
    counterended = false;
  }

  FastLED.setBrightness(constrain(DynamicData::get().brightness, 0, 150));
  FastLED.show(); 
  endcounter++;

  if(endcounter >= 175) {
    counterended = true;
    endcounter = 0;
  }
}

void IndicatorRightHeadlight(){
    if(phase1&&counterended){
    fill_solid(leds, NUM_PIXELS, CRGB::OrangeRed);
    fill_solid(leds, NUM_PIXELS-NUM_PIXELS/6, CRGB::White);
    phase1 = false;
    counterended = false;
  }
  
  else if(!phase1&&counterended){
    fill_solid(leds, NUM_PIXELS, CRGB::White);
    phase1 = true;
    counterended = false;
  }

  FastLED.setBrightness(constrain(DynamicData::get().brightness, 0, 150));
  FastLED.show(); 
  endcounter++;

  if(endcounter >= 175) {
    counterended = true;
    endcounter = 0;
  }
}

void IndicatorLeftHeadlight(){
    if(phase1&&counterended){
    fill_solid(leds, NUM_PIXELS, CRGB::White);
    fill_solid(leds, NUM_PIXELS/6, CRGB::OrangeRed);
    phase1 = false;
    counterended = false;
  }
  
  else if(!phase1&&counterended){
    fill_solid(leds, NUM_PIXELS, CRGB::White);
    phase1 = true;
    counterended = false;
  }

  FastLED.setBrightness(constrain(DynamicData::get().brightness, 0, 150));
  FastLED.show(); 
  endcounter++;

  if(endcounter >= 175) {
    counterended = true;
    endcounter = 0;
  }
}

void HazardHeadLight(){
    if(phase1&&counterended){
    fill_solid(leds, NUM_PIXELS, CRGB::OrangeRed);
    fill_solid(leds, NUM_PIXELS-NUM_PIXELS/6, CRGB::White);
    fill_solid(leds, NUM_PIXELS/6, CRGB::OrangeRed);
    phase1 = false;
    counterended = false;
  }
  
  else if(!phase1&&counterended){
    fill_solid(leds, NUM_PIXELS, CRGB::White);
    phase1 = true;
    counterended = false;
  }

  FastLED.setBrightness(constrain(DynamicData::get().brightness, 0, 150));
  FastLED.show(); 
  endcounter++;

  if(endcounter >= 175) {
    counterended = true;
    endcounter = 0;
  }
}

void HazardLight(){
    if(phase1&&counterended){
    fill_solid(leds, NUM_PIXELS, CRGB::OrangeRed);
    fill_solid(leds, NUM_PIXELS-NUM_PIXELS/6, CRGB::Black);
    fill_solid(leds, NUM_PIXELS/6, CRGB::OrangeRed);
    phase1 = false;
    counterended = false;
  }
  
  else if(!phase1&&counterended){
    fill_solid(leds, NUM_PIXELS, CRGB::Black);
    phase1 = true;
    counterended = false;
  }

  FastLED.setBrightness(constrain(DynamicData::get().brightness, 0, 150));
  FastLED.show(); 
  endcounter++;

  if(endcounter >= 175) {
    counterended = true;
    endcounter = 0;
  }
}

void HazardLightFast(){
    if(phase1&&counterended){
    fill_solid(leds, NUM_PIXELS, CRGB::OrangeRed);
    fill_solid(leds, NUM_PIXELS-NUM_PIXELS/6, CRGB::Black);
    fill_solid(leds, NUM_PIXELS/6, CRGB::OrangeRed);
    phase1 = false;
    counterended = false;
  }
  
  else if(!phase1&&counterended){
    fill_solid(leds, NUM_PIXELS, CRGB::Black);
    phase1 = true;
    counterended = false;
  }

  FastLED.setBrightness(constrain(DynamicData::get().brightness, 0, 150));
  FastLED.show(); 
  endcounter++;

  if(endcounter >= 30) {
    counterended = true;
    endcounter = 0;
  }
}

void HeadlightNormal(){
  fill_solid(leds, NUM_PIXELS, CRGB::White);
  FastLED.setBrightness(constrain(DynamicData::get().brightness, 0, 150));
  FastLED.show();
}

void FarlightsHeadLight(){
  fill_solid(leds, NUM_PIXELS, CRGB::White);
  FastLED.setBrightness(constrain(DynamicData::get().brightness*2, 0, 255));
  FastLED.show();
}

void SmoothHueChange() {
  static int hue = 0;
  fill_solid(leds, NUM_PIXELS, CHSV(hue, DynamicData::get().brightness, 255));
  FastLED.show();
  counter++;

  if (counter >= DynamicData::get().waittime) {
    hue += 5;
    counterended = true;
    counter = 0;
  }
  if (counterended) {
    counterended = false;
    hue++;
  }
}

void FrequenzToLight() {
  fill_solid(leds, NUM_PIXELS, CRGB::Black);
  leds[NUM_PIXELS/2] = CRGB::White;
  float Hz = frequency.load();
  if (lastHz != Hz) {
    lastHz = Hz;
    timecounter = 0;
    
    if (Hz < 0) {
      fill_solid(leds, NUM_PIXELS, CRGB::Black);
      fill_solid(leds, NUM_PIXELS/2, CRGB::Red);
    }
    else if (Hz > 0 && (Hz > 50.2 || Hz < 49.8)) {
      fill_solid(leds, NUM_PIXELS, CRGB::Red);
      counter += 1;
    }
    
    if (counter >= 25) {
      fill_solid(leds, NUM_PIXELS, CRGB::Black);
      counter = 0;
    }

    if (Hz > 0) {
      int position = map(
          round(Hz * 1000),
          49800, 50200,
          0, NUM_PIXELS - 1
      );

      position = constrain(position, 0, NUM_PIXELS - 1);

      if (Hz < 49.95) {
          fill_solid(leds, position, CRGB::Yellow);
      } else if (Hz > 50.05) {
          fill_solid(leds, position, CRGB::Blue);
      } else if(Hz > 49.9 || Hz < 50.1) {
        fill_solid(leds, position, CRGB::Red);
      } else {
          fill_solid(leds, position, CRGB::Green);
      }
    } else if (lastHz == Hz) {timecounter++;}
  if(timecounter >= 3500 && counterended == false) {
    Hz = -1;
    counterended = true;
  }
  
}

FastLED.setBrightness(DynamicData::get().brightness);
FastLED.show();
  
}

/* http://192.168.54.147/change?scene=0&red=0&green=0&blue=0&waittime=2&brightness=150 Ref. in README.md && scenes esp32.txt */
void loop() {
  checkNetworkSet();
  webPage.loop();

  
  if(oldScene != DynamicData::get().scene) {
    offline();
    endcounter = 0;
    phase1 = true;
  }

  oldScene = DynamicData::get().scene;
  

  switch (DynamicData::get().scene)
  {

    // TODO: fix this and get it secure 
    /*
   if(DynamicData::get().lockout == true) {
      offline();
      break;
    }
    */

  case 0:
    allOn();
    break;

  case 1:
    twoPhaseLights();
    break;

  case 2:
    warpCoreMode();
    break;

  case 3:
    twoPhaseLightCustomColor();
    break;

  case 4: 
    FullOnBlueBlackFlasher();
    break;

  case 5:
    FullOnCustomBlackFlasher();
    break;
  
  case 6:
    lightStripTrafficAdvisor();
    break;
  
  case 7:
    RandomFlashingLights();
    break;

  case 8:
    strobo();
    break;
  
  case 9:
    BlinkingLights();
    break;

  case 10:
    IndicatorRight();
    break;

  case 11:
    IndicatorLeft();
    break;

  case 12:
    HazardLight();
    break;

  case 13:
    IndicatorRightHeadlight();
    break;

  case 14:
    IndicatorLeftHeadlight();
    break;

  case 15:
    HazardHeadLight();
    break;

  case 16:
    HeadlightNormal();
    break;

  case 17:
    FarlightsHeadLight();
    break;

  case 18:
    HazardLightFast();
    break;

  case 19:
    SmoothHueChange();
    break;
    
  case 20:
    if(lastHz != frequency.load()) {
      lastHz = frequency.load();
      FrequenzToLight();
    }
    break;
    
  default:
    offline();
    break;
  
  }

  delay(1);
    
}