

#include <EEPROM.h>
#include "U8glib.h"

double cutoutVoltage = 20.3; // 7 cells, 2.9 volt per cell
U8GLIB_SSD1306_128X32 u8g(U8G_I2C_OPT_NONE) ; 

/*
Measuring Current Using ACS712
*/
const int analogIn = A0;
const int voltageIn = A6;
const int ledPin = 3;
const int relayPin  = 2;
const int startButton = 4;
const int stopButton = 5;
bool relayOn = false;

//int mVperAmp = 100; // use 100 for 20A Module and 66 for 30A Module
int mVperAmp = 67; // use 100 for 20A Module and 66 for 30A Module

int ACSoffset = 2495; 
//double divisor = 7.0359; //divider of 6k8 + 1k8
double divisor = 7.767468058; //divider of 6k8 + 1k8




void EEPROM_read( int baseAddr, int len, byte *data ){
  byte tmp;
  //Serial.print("EEprom read addr=");
  //Serial.print(baseAddr);
  //Serial.print(" len=");
  //  Serial.print(len);
  //  Serial.print(" addr= ");
  //  Serial.print( (int) data, HEX);
  //  Serial.println(" ");
    
  for (int i=baseAddr; i < (baseAddr + len); i++) {
    tmp = EEPROM.read(i);
    *data = tmp; 
  /*  Serial.print("EEprom read addr=");
    Serial.print(i);
    Serial.print(" data=");
    Serial.print( tmp, HEX);
    Serial.println(" "); */
    data++;
  }
}

void EEPROM_write( int baseAddr, int len, byte *data ){
  for (int i=baseAddr; i < (baseAddr + len); i++) {
    EEPROM.write( i, *data );
/*    Serial.print("EEprom write addr=");
    Serial.print(i);
    Serial.print(" data=");
    Serial.println( (byte) *data, HEX); */
 
    data++;
  }
}



struct RunData {

    double   AmpereHour;
    double   WattHour;
    long int secondsBeforeCutOff;
    double   minCurrent;
    double   maxCurrent;
    double   avgCurrent;
    double   minVoltage;
    double   maxVoltage;
    double   avgVoltage;
    double   minWatt;
    double   maxWatt;
    double   avgWatt;
};

enum RUNSTATUS { NOTSTARTED, RUNNING, STOPPED };

class ManageRunData {
  public:
    ManageRunData( double _cutoffVoltage );
    int storeSample( double amps, double voltage );
    int calculateAverage(int period);
    static void printResults( struct RunData &data );
    int cutoff();
    struct RunData data;
    RUNSTATUS  running;
    double lastAmps;
    double lastVoltage;
  private:
    int zeroData();
    void debug();
    int    samples;
    double cutoffVoltage;
    int    samples2;
    double totalWatt;
    double totalVoltage;
    double totalCurrent;
    double Voltage;
    double Amps;
    
};    

ManageRunData::ManageRunData( double _cutoffVoltage ) {
  cutoffVoltage = _cutoffVoltage;
  samples2     = 0;
  totalWatt    = 0.0;
  totalVoltage = 0.0;
  totalCurrent = 0.0;
  running      = NOTSTARTED;
  lastAmps     = 0.0;
  lastVoltage  = 0.0;
  zeroData();
  
  data.AmpereHour = 0.0;
  data.WattHour = 0.0;
  data.secondsBeforeCutOff = 0;
  data.minCurrent = 0.0;
  data.maxCurrent = 0.0;
  data.avgCurrent = 0.0;
  data.minVoltage = 0.0;
  data.maxVoltage = 0.0;
  data.avgVoltage = 0.0;
  data.minWatt = 0.0;
  data.maxWatt = 0.0;
  data.avgWatt = 0.0;

}  

int ManageRunData::zeroData() {
  samples = 0;
  Voltage = 0.0;
  Amps    = 0.0;
}

int ManageRunData::storeSample( double amps, double voltage ) {
  samples++;
  Amps = Amps + amps;
  Voltage = Voltage + voltage;
}  

int ManageRunData::cutoff() {
  digitalWrite( relayPin, HIGH); //Cuts the link between input and output bus, current will be 0.0 from now on
  digitalWrite( ledPin, HIGH); 
  running = STOPPED; 
  data.avgCurrent = totalCurrent / (double) samples2;
  data.avgVoltage = totalVoltage / (double) samples2;
  data.avgWatt    = totalWatt    / (double) samples2;

  EEPROM_write( 0, sizeof( struct RunData ), (byte *) &data );
}
    
void ManageRunData::debug() {
    
    Serial.print(Amps,3); 

    Serial.print(","); //  
    Serial.print(Voltage,3);

    Serial.print(","); 
    Serial.println(data.AmpereHour,4); 

}
void ManageRunData::printResults( struct RunData &data ) {

  Serial.println("Results of this test run");
  Serial.print("Ah="); // shows the voltage measured 
  Serial.print(data.AmpereHour,4); // the '3' after voltage allows you to display 3 digits after decimal point

  Serial.print("\tWh="); // shows the voltage measured 
  Serial.print(data.WattHour,4); // the '3' after voltage allows you to display 3 digits after decimal point

  Serial.print("\tT="); // shows the voltage measured 
  Serial.print(data.secondsBeforeCutOff); // the '3' after voltage allows you to display 3 digits after decimal point

  Serial.print("\tMin A="); // shows the voltage measured 
  Serial.print(data.minCurrent,4); // the '3' after voltage allows you to display 3 digits after decimal point

  Serial.print("\tAvg A="); // shows the voltage measured 
  Serial.print(data.avgCurrent,4); // the '3' after voltage allows you to display 3 digits after decimal point

  Serial.print("\tMax A="); // shows the voltage measured 
  Serial.print(data.maxCurrent,4); // the '3' after voltage allows you to display 3 digits after decimal point

  Serial.print("\tMin V="); // shows the voltage measured 
  Serial.print(data.minVoltage,4); // the '3' after voltage allows you to display 3 digits after decimal point

  Serial.print("\tAvg V="); // shows the voltage measured 
  Serial.print(data.avgVoltage,4); // the '3' after voltage allows you to display 3 digits after decimal point

  Serial.print("\tMax V="); // shows the voltage measured 
  Serial.print(data.maxVoltage,4); // the '3' after voltage allows you to display 3 digits after decimal point

  Serial.print("\tMin W="); // shows the voltage measured 
  Serial.print(data.minWatt,4); // the '3' after voltage allows you to display 3 digits after decimal point

  Serial.print("\tAvg W="); // shows the voltage measured 
  Serial.print(data.avgWatt,4); // the '3' after voltage allows you to display 3 digits after decimal point

  Serial.print("\tMax W="); // shows the voltage measured 
  Serial.println(data.maxWatt,4); // the '3' after voltage allows you to display 3 digits after decimal point

  
  
}

int ManageRunData::calculateAverage( int period ) {
  double Watts;
  Amps = Amps / (double) samples;
  Voltage = Voltage / (double) samples;
  lastAmps = Amps;
  lastVoltage = Voltage;
  Watts = Amps * Voltage;
  if (running == RUNNING) {
    data.AmpereHour = data.AmpereHour + Amps * ( (double) period / (double) 3600000 );
    data.WattHour   = data.WattHour   + Voltage * Amps * ( (double) period / (double) 3600000 );
    
    samples2++;
    totalWatt    = totalWatt + Watts;
    totalVoltage = totalVoltage + Voltage;
    totalCurrent = totalCurrent + Amps;
    if (Watts > data.maxWatt) data.maxWatt = Watts;
    if (Voltage > data.maxVoltage) data.maxVoltage = Voltage;
    if (Amps > data.maxCurrent) data.maxCurrent = Amps;
    if ((Watts < data.minWatt) ||(data.minWatt == 0.0)) data.minWatt = Watts;
    if ((Voltage < data.minVoltage) || (data.minVoltage==0.0)) data.minVoltage = Voltage;
    if ((Amps < data.minCurrent) || (data.minCurrent == 0.0)) data.minCurrent = Amps;
    data.secondsBeforeCutOff += period /1000;
    debug();
  }
  
  
  if ( (running==RUNNING) && (Voltage > 1.0) &&  (Voltage < cutoutVoltage) && (millis() > 60000)) {
    cutoff();
    printResults( data );
    
  }
  zeroData(); 
}
ManageRunData data( cutoutVoltage );
    

double getCurrent( ) {
  int RawValue= 0;
  double current;
  double Voltage;
  
  RawValue = analogRead(analogIn);
  Voltage = ((double) RawValue / 1024.0) * 5000; // Gets you mV
  current = ((Voltage - ACSoffset) / (double) mVperAmp) ;
//  Serial.println( current, 5 );
  return current;
}

double getVoltage( ) {
  int RawValue= 0;
  double Voltage;
  
  RawValue = analogRead(voltageIn);
  Voltage = (RawValue / 1024.0) * 5.0; // Gets you V
  return (Voltage  * divisor);
}

void draw( void ) {
  // graphic commands to redraw the complete screen should be placed here  
 
  

    u8g.setFont(u8g_font_7x13B);
    u8g.setPrintPos( 0, 10);
    u8g.print( data.data.AmpereHour, 2);
    u8g.print(" Ah");
    u8g.setPrintPos( 64, 10);
    u8g.print( data.data.WattHour, 1);
    u8g.print(" Wh");
    //u8g.drawStr( 0, 10, "99.999Ah");
    u8g.setPrintPos( 0, 21);
    u8g.print( data.lastVoltage, 2);
    u8g.print(" V");
    u8g.setPrintPos( 64, 21);
    u8g.print( data.lastAmps, 2);
    u8g.print(" A   ");
    //u8g.drawStr( 0, 21, "99.999V 99.999A");
    //u8g.drawStr( 0, 32, "Running 9999s");
    u8g.setPrintPos( 0, 32);
    switch (data.running) {
      case NOTSTARTED:  u8g.print( "Not started          "); 
                        break;
      case RUNNING:     u8g.print( "running ");
                        u8g.setPrintPos( 64, 32);
                        u8g.print( data.data.secondsBeforeCutOff);
                        u8g.print(" s   ");
                        break;
      case STOPPED:     u8g.print( "Stopped "); 
                        u8g.print( data.data.secondsBeforeCutOff);
                        u8g.print(" s   ");
                        break;                  
    }
 
  
}

void setup(){ 
  struct RunData previousRun;
  
  Serial.begin(9600);
  pinMode( ledPin, OUTPUT); digitalWrite( ledPin, LOW);
  pinMode( relayPin, OUTPUT); digitalWrite( relayPin, HIGH);
  pinMode( startButton, INPUT_PULLUP); //digitalWrite( startButton, HIGH);
  pinMode( stopButton, INPUT_PULLUP); //digitalWrite( stopButton, HIGH);
  Serial.print("Configuring ");
  Serial.print(startButton);
  Serial.print(" and ");
  Serial.print(stopButton);
  Serial.println("as input pullup");
 
  EEPROM_read( 0, sizeof( struct RunData ), (byte *) &previousRun );
  ManageRunData::printResults( previousRun );

}

void loop(){
  
  long int previousMillis = 0;
  
   
  
  
  
  
  while( true ) {
    data.storeSample( getCurrent(), getVoltage() );
    delay(10);
   
  
    if ((millis() - previousMillis) >= 10000) 
    {
      int period = millis() - previousMillis;
      digitalWrite( ledPin, HIGH);
      previousMillis = millis();
      data.calculateAverage( period );
      u8g.firstPage();  
      do {
        draw();
      } while( u8g.nextPage() );
      digitalWrite( ledPin, LOW);
    }
   
    switch (data.running) {
        case NOTSTARTED:  if (digitalRead( startButton ) == LOW) { 
                            digitalWrite( relayPin, LOW);
                            data.running = RUNNING;
                            digitalWrite( ledPin, HIGH);
                          }
        
                          break;
        case RUNNING:     if (digitalRead( stopButton ) == LOW) {
                            data.cutoff();
                            data.running = STOPPED;
                            digitalWrite( ledPin, HIGH);
                          }
                          break;
        case STOPPED:     if (digitalRead( startButton ) == LOW) { 
                            digitalWrite( relayPin, LOW);
                            data.running = RUNNING; 
                            digitalWrite( ledPin, HIGH);
                          }
                          break;                  
      }
  }
}
