#include <Arduino.h>
#include <FastLED.h>

#include <atomic>

#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClient.h>

#include "WebPage.h"

#include "NVMData.h"
#include "DynamicData.h"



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

//timer variable
int timeoutTimer = 0;

//Atomic to use them in more than one function safely
std::atomic<int> Hz {0}; //current Hz
std::atomic<int> lastHz {0}; //Last pulled Hz for comparing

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

int FrequencyFetching(){
  //! Temp setup (always returns -1)

  return -1;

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

void FrequencyToLight(){
  //TODO: Add Logic
  //! Add fetching logic
  int Hz = FrequencyFetching();
  int lastHz = Hz;
  

  if(lastHz != Hz){
    //Update the Lightstrip to the position
    if(Hz <= -1){
      fill_solid(leds, NUM_PIXELS, CRGB::Red);
    }

    //TODO: Add position calculation

    else {
      if(Hz < 49.90) {
        //fill_solid(leds, POSITION, CRGB::Red);
        //! too add
      }
      else if (Hz < 49.95) {
        //fill_solid(leds, POSITION, CRGB::yellow);
        //! to add
      }
      else if (Hz >=49.95 && Hz <= 50.05) {
        //fill_solid(leds, POSITION, CRGB::green);
        //! too add ; another color is perfectly around 50 Hz?;
      }
      else if (Hz > 50.05) {
        //fill_solid(leds, POSITION, CRGB::Blue);
        //! too add
      } 
      else if (Hz > 50.10) {
        //fill_solid(leds, POSITION, CRGB::Red);
        //! too add
      }
      /* //! idea
          int frequencyIndexing(float hz) {
        constexpr float minHz = 49.9f;
        constexpr float maxHz = 50.1f;
    
        float position = (hz - minHz) / (maxHz - minHz);
    
        return constrain(roundf(position * (NUM_LEDS - 1)),
                         0, NUM_LEDS - 1);
    }
      */
    }
    //TODO: Change setpoints
    leds[NUM_PIXELS/2] = CRGB::White; //White LED on the middle for ~50 Hz
    //TODO: Add more switches and setpoints in a different color.
    // underproducing => Yellow then Red, Overproducing => Blue then Red, Normal => Green (????)

  }
  else{
    timeoutTimer++; //used for Timeout (duh)
  }

  if(timeoutTimer >= 10000){
    //called if timed out whic means no change in lightstrip commanded for 10 seconds
    //! could happen if we get the same Hz for 10 senconds aka 3,5 refreshes (unlikely)
    Hz = -1;
  }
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
    

  default:
    offline();
    break;
  
  }

  delay(1);
    
}