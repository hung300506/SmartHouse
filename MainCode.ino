

#include <SoftwareSerial.h>
#include <EEPROM.h>
#include <LiquidCrystal_I2C.h>
#include <Adafruit_Fingerprint.h>
#include <Wire.h>


#define KEY0 0
#define KEY1 1
#define KEY2 2
#define KEY3 3
#define KEY4 4
#define KEY5 5
#define KEY6 6
#define KEY7 7
#define KEY8 8
#define KEY9 9
#define KEYSTAR 10
#define KEYHASH 11
#define NOKEY 12

#define STAMAIN 0
#define STAMENU1 1
#define STAMENU2 2
#define STACHANGEPASS 3
#define STACHECKPASS 4
#define STAADDFINGER 5
#define STADELETEFINGER 6
#define STADELETEALLFINGER 7
#define STAOPENGATE 8

#define STARTINDEXDATA 0x06
#define MAXDATANUMBER 9

#define Keycol1 6
#define Keycol2 5
#define Keycol3 4

#define KeyrowA 10
#define KeyrowB 9
#define KeyrowC 8
#define KeyrowD 7

#define BUZZER 13
#define GATE 12
#define LIGHTRELAY 11

#define STX 3
#define SRX 2

SoftwareSerial MysoftWareSerial(SRX,STX);
#define FGPSerial MysoftWareSerial
#define DebugSerial Serial

Adafruit_Fingerprint finger = Adafruit_Fingerprint(&FGPSerial);
LiquidCrystal_I2C MyLCD(0x27,16,2);



bool IncheckFingerPrint=false;

byte CurrentState;
byte NextState;

byte CurrentPass[6];
byte PassWord[6];
byte CurrentPassIndex;

byte CurrentID;
byte IDToSave;



void InitFingerPrint()
{
   if (finger.verifyPassword()) {
    Serial.println("Found fingerprint sensor!");
  } else {
    Serial.println("Did not find fingerprint sensor :(");
    while (1) { delay(1); }
  }

  Serial.println(F("Reading sensor parameters"));
  finger.getParameters();
  Serial.print(F("Status: 0x")); Serial.println(finger.status_reg, HEX);
  Serial.print(F("Sys ID: 0x")); Serial.println(finger.system_id, HEX);
  Serial.print(F("Capacity: ")); Serial.println(finger.capacity);
  Serial.print(F("Security level: ")); Serial.println(finger.security_level);
  Serial.print(F("Device address: ")); Serial.println(finger.device_addr, HEX);
  Serial.print(F("Packet len: ")); Serial.println(finger.packet_len);
  Serial.print(F("Baud rate: ")); Serial.println(finger.baud_rate);
  finger.getTemplateCount();
  //NumberOfID=finger.templateCount;
  if (finger.templateCount == 0) 
  {
  Serial.print("Sensor doesn't contain any fingerprint data. Please run the 'enroll' example.");
  }
  else 
  {
   Serial.print("Sensor contains "); Serial.print(finger.templateCount); Serial.println(" templates");
  }

}

uint8_t getFingerprintEnroll(byte ID) // Ham nhap dau van tay vao vi tri ID
{
  int p = -1;
  byte KeyCode=NOKEY;
  Serial.print("Waiting for valid finger to enroll as #"); Serial.println(ID);
  MyLCD.setCursor(0,1);
  MyLCD.print("DAT NGON TAY VAO");
  while (p!= FINGERPRINT_OK&&KeyCode!=KEYSTAR)
  {
    KeyCode=ScanKeyboard();
    p = finger.getImage();
    switch (p) {
    case FINGERPRINT_OK:
      Serial.println("Image taken");
      break;
    case FINGERPRINT_NOFINGER:
      Serial.println(".");
      break;
    case FINGERPRINT_PACKETRECIEVEERR:
      Serial.println("Communication error");
      break;
    case FINGERPRINT_IMAGEFAIL:
      Serial.println("Imaging error");
      break;
    default:
      Serial.println("Unknown error");
      break;
    }
  }

  if(KeyCode==KEYSTAR) return 255;
  
  MyLCD.setCursor(0,1);
  MyLCD.print("DANG XU LY...   ");
  // OK success!

  p = finger.image2Tz(1);
  switch (p) {
    case FINGERPRINT_OK:
      Serial.println("Image converted");
      break;
    case FINGERPRINT_IMAGEMESS:
      Serial.println("Image too messy");
      return p;
    case FINGERPRINT_PACKETRECIEVEERR:
      Serial.println("Communication error");
      return p;
    case FINGERPRINT_FEATUREFAIL:
      Serial.println("Could not find fingerprint features");
      return p;
    case FINGERPRINT_INVALIDIMAGE:
      Serial.println("Could not find fingerprint features");
      return p;
    default:
      Serial.println("Unknown error");
      return p;
  }

  MyLCD.setCursor(0,1);
  MyLCD.print("HAY BO TAY RA   ");
  Serial.println("Remove finger");
  delay(2000);
  p = 0;
  while (p!= FINGERPRINT_NOFINGER) {
    p = finger.getImage();
  }
  Serial.print("ID "); Serial.println(ID);
  p = -1;
  Serial.println("Place same finger again");
  MyLCD.setCursor(0,1);
  MyLCD.print("DAT LAI NGON TAY");
  while (p != FINGERPRINT_OK) {
    p = finger.getImage();
    switch (p) {
    case FINGERPRINT_OK:
      Serial.println("Image taken");
      break;
    case FINGERPRINT_NOFINGER:
      Serial.print(".");
      break;
    case FINGERPRINT_PACKETRECIEVEERR:
      Serial.println("Communication error");
      break;
    case FINGERPRINT_IMAGEFAIL:
      Serial.println("Imaging error");
      break;
    default:
      Serial.println("Unknown error");
      break;
    }
  }

  // OK success!
  MyLCD.setCursor(0,1);
  MyLCD.print("DANG XU LY...   ");
  p = finger.image2Tz(2);
  switch (p) {
    case FINGERPRINT_OK:
      Serial.println("Image converted");
      break;
    case FINGERPRINT_IMAGEMESS:
      Serial.println("Image too messy");
      return p;
    case FINGERPRINT_PACKETRECIEVEERR:
      Serial.println("Communication error");
      return p;
    case FINGERPRINT_FEATUREFAIL:
      Serial.println("Could not find fingerprint features");
      return p;
    case FINGERPRINT_INVALIDIMAGE:
      Serial.println("Could not find fingerprint features");
      return p;
    default:
      Serial.println("Unknown error");
      return p;
  }

  // OK converted!
  Serial.print("Creating model for #");  Serial.println(ID);

  p = finger.createModel();
  if (p == FINGERPRINT_OK) {
    Serial.println("Prints matched!");
  } else if (p == FINGERPRINT_PACKETRECIEVEERR) {
    Serial.println("Communication error");
    return p;
  } else if (p == FINGERPRINT_ENROLLMISMATCH) {
    Serial.println("Fingerprints did not match");
    return p;
  } else {
    Serial.println("Unknown error");
    return p;
  }
  
  MyLCD.setCursor(0,1);
  MyLCD.print("DANG LUU...     ");
  
  Serial.print("ID "); Serial.println(ID);
  p = finger.storeModel(ID);
  if (p == FINGERPRINT_OK) {
    Serial.println("Stored!");
    
  } else if (p == FINGERPRINT_PACKETRECIEVEERR) {
    Serial.println("Communication error");
    return p;
  } else if (p == FINGERPRINT_BADLOCATION) {
    Serial.println("Could not store in that location");
    return p;
  } else if (p == FINGERPRINT_FLASHERR) {
    Serial.println("Error writing to flash");
    return p;
  } else {
    Serial.println("Unknown error");
    return p;
  }

  return true;
}



int getFingerprintID() // ham check dau van tay
{
  uint8_t p = finger.getImage();
  switch (p) {
    case FINGERPRINT_OK:
      Serial.println("Image taken");
      MyLCD.setCursor(0,1);
      MyLCD.print("DANG QUET VT... ");
      IncheckFingerPrint=true;
      break;
    case FINGERPRINT_NOFINGER:
      Serial.println("No finger detected");
      return -1;
    case FINGERPRINT_PACKETRECIEVEERR:
      Serial.println("Communication error");
      return -1;
    case FINGERPRINT_IMAGEFAIL:
      Serial.println("Imaging error");
      return -1;
    default:
      Serial.println("Unknown error");
      return -1;
  }

  // OK success!

  p = finger.image2Tz();
  switch (p) {
    case FINGERPRINT_OK:
      Serial.println("Image converted");
      MyLCD.setCursor(0,1);
      MyLCD.print("DANG KIEM TRA VT");
      break;
    case FINGERPRINT_IMAGEMESS:
      Serial.println("Image too messy");
      return -1;
    case FINGERPRINT_PACKETRECIEVEERR:
      Serial.println("Communication error");
      return -1;
    case FINGERPRINT_FEATUREFAIL:
      Serial.println("Could not find fingerprint features");
      return -1;
    case FINGERPRINT_INVALIDIMAGE:
      Serial.println("Could not find fingerprint features");
      return -1;
    default:
      Serial.println("Unknown error");
      return -1;
  }

  // OK converted!
  p = finger.fingerSearch();
  if (p == FINGERPRINT_OK) {
    Serial.println("Found a print match!");
  } else if (p == FINGERPRINT_PACKETRECIEVEERR) {
    Serial.println("Communication error");
    return -1;
  } else if (p == FINGERPRINT_NOTFOUND) {
    Serial.println("Did not find a match");
    return 0;
  } else {
    Serial.println("Unknown error");
    return -1;
  }

  // found a match!
  Serial.print("Found ID #"); Serial.print(finger.fingerID);
  Serial.print(" with confidence of "); Serial.println(finger.confidence);

  return finger.fingerID;
}

uint8_t deleteFingerprint(uint8_t ID) {
  uint8_t p = -1;

  p = finger.deleteModel(ID);

  if (p == FINGERPRINT_OK) {
    Serial.println("Deleted!");
    return p;
  } else if (p == FINGERPRINT_PACKETRECIEVEERR) {
    Serial.println("Communication error");
    return p;
  } else if (p == FINGERPRINT_BADLOCATION) {
    Serial.println("Could not delete in that location");
    return p;
  } else if (p == FINGERPRINT_FLASHERR) {
    Serial.println("Error writing to flash");
    return p;
  } else {
    Serial.print("Unknown error: 0x"); Serial.println(p, HEX);
    return p;
  }
}


void SavePasswordToEEPROM()
{
  EEPROM.write(0x00,PassWord[0]);
  EEPROM.write(0x01,PassWord[1]);
  EEPROM.write(0x02,PassWord[2]);
  EEPROM.write(0x03,PassWord[3]);
  EEPROM.write(0x04,PassWord[4]);
  EEPROM.write(0x05,PassWord[5]);
  
}


void GetPasswordFromEEPROM()
{
  char i;
  byte CurrentValue;
  {
    for(i=0;i<6;i++)
    {
      CurrentValue=EEPROM.read(i);
      if(CurrentValue==0xFF)// blank eeprom save default pass
      {
        PassWord[0]=0;
        PassWord[1]=2;
        PassWord[2]=4;
        PassWord[3]=6;
        PassWord[4]=8;
        PassWord[5]=1;
        SavePasswordToEEPROM();
        return;
      }
      else
      {
        PassWord[i]=CurrentValue;
      }
    }
  }
}



byte GetIndexFromEEPROM(byte Index)
{
  return EEPROM.read(STARTINDEXDATA+Index-1);
}

void WriteIndextoEEPROM(byte Index,byte Status) //Status=1 mean have fingger. 0 mean no figger at Ixdex
{
  EEPROM.write(STARTINDEXDATA+Index-1,Status);
}



byte ScanKeyboard(void)
{
 digitalWrite(Keycol1,HIGH); 
 digitalWrite(Keycol2,HIGH); 
 digitalWrite(Keycol3,HIGH); 

 
 digitalWrite(Keycol1,LOW);
 if(!digitalRead(KeyrowA)) 
 { 
  while(!digitalRead(KeyrowA));
  delay(10);
  return KEY1;
 }
 if(!digitalRead(KeyrowB)) 
 { 
  while(!digitalRead(KeyrowB));
  delay(10);
  return KEY4;
 }
  if(!digitalRead(KeyrowC)) 
 { 
  while(!digitalRead(KeyrowC));
  delay(10);
  return KEY7;
 }

  if(!digitalRead(KeyrowD)) 
 { 
  while(!digitalRead(KeyrowD));
  delay(10);
  return KEYSTAR;
 }
 digitalWrite(Keycol1,HIGH);
 digitalWrite(Keycol2,LOW);

  if(!digitalRead(KeyrowA)) 
 { 
  while(!digitalRead(KeyrowA));
  delay(10);
  return KEY2;
 }
 if(!digitalRead(KeyrowB)) 
 { 
  while(!digitalRead(KeyrowB));
  delay(10);
  return KEY5;
 }
  if(!digitalRead(KeyrowC)) 
 { 
  while(!digitalRead(KeyrowC));
  delay(10);
  return KEY8;
 }

  if(!digitalRead(KeyrowD)) 
 { 
  while(!digitalRead(KeyrowD));
  delay(10);
  return KEY0;
 }

  digitalWrite(Keycol2,HIGH);
 digitalWrite(Keycol3,LOW);
  if(!digitalRead(KeyrowA)) 
 { 
  while(!digitalRead(KeyrowA));
  delay(10);
  return KEY3;
 }
 if(!digitalRead(KeyrowB)) 
 { 
  while(!digitalRead(KeyrowB));
  delay(10);
  return KEY6;
 }
  if(!digitalRead(KeyrowC)) 
 { 
  while(!digitalRead(KeyrowC));
  delay(10);
  return KEY9;
 }

  if(!digitalRead(KeyrowD)) 
 { 
  while(!digitalRead(KeyrowD));
  delay(10);
  return KEYHASH;
 }
 
 digitalWrite(Keycol3,HIGH);

 return NOKEY;

}



void ResetDataRecordArray()
{
  byte Index;
  for(Index=1;Index<=MAXDATANUMBER;Index++)
  {
    WriteIndextoEEPROM(Index,0);
  }
  
}

void ReadIndexDatafromEEPROM()
{
  byte Status;
  byte Index;
  Status=EEPROM.read(STARTINDEXDATA);
  if(Status==0xFF) ResetDataRecordArray();// empty EEPROM
}

byte CheckNextIDAvailable()
{
  byte Index;
  for(Index=1;Index<=MAXDATANUMBER;Index++)
  {
    if(GetIndexFromEEPROM(Index)==0) return Index;
    
  }
  return MAXDATANUMBER+1;// no record found;
}

byte CheckNextIDInUse(byte StartID)
{
  byte Index;
  for(Index=StartID+1;Index<=MAXDATANUMBER;Index++)
  {
    if(GetIndexFromEEPROM(Index)==1) return Index;
  }
  return MAXDATANUMBER+1;// no record found;
}

byte DeleteIDArray(byte ID)
{
   WriteIndextoEEPROM(ID,0);
}

byte AddIDArray(byte ID)
{
   WriteIndextoEEPROM(ID,1);
}


byte SetupNewFingerPrint(byte IDSave)
{
  byte Result;

  
  Result=getFingerprintEnroll(IDSave);
  switch(Result)
  {
    case true:
    {
      MyLCD.setCursor(0,0);
      MyLCD.print("DA LUU VAN TAY! ");
      MyLCD.setCursor(0,1);
      MyLCD.print("SO ID: ");
      MyLCD.print(IDSave);
      break;
    }
    case FINGERPRINT_ENROLLMISMATCH:
    {
      MyLCD.setCursor(0,1);
      MyLCD.print("2 VAN TAY KHAC  ");
      break;
    }
    case 255:
    {
      return 255;
      break;
    }
    default:
    {
      MyLCD.setCursor(0,1);
      MyLCD.print("CO LOI XAY RA!  ");
    }
      
  }
  delay(1000);
  return Result;

  
}

int CheckFingerPrint()
{
  int CheckID;
  CheckID=getFingerprintID();
  if(CheckID!=-1)
  {
      if(CheckID==0)
      {
         MyLCD.setCursor(0,1);
         MyLCD.print("VT KHONG KHOP!  ");
         delay(1000);
         DisplayMain();
      }
      else
      {
        return CheckID;
       
      }
  
  }
  else
  {
     if(IncheckFingerPrint==true)
     {
      IncheckFingerPrint=false;
      
     }
  }
 return 1500;
  
}

void DeleteFingerPrint(byte ID)
{
  byte Result;
  Result=deleteFingerprint(ID);
 
  if(Result==FINGERPRINT_OK)
  {
      MyLCD.setCursor(0,1);
      MyLCD.print("DA XOA VAN TAY  ");
  }
  else
  {
      MyLCD.setCursor(0,1);
      MyLCD.print("CO LOI XAY RA!  ");
  }
  delay(500);
}




void DeleteAllFinger()
{
  MyLCD.setCursor(0,1);
  MyLCD.print("DANG XOA...     ");
  finger.emptyDatabase();
  ResetDataRecordArray();
  MyLCD.setCursor(0,1);
  MyLCD.print("DA XOA HET DATA ");
}

void DisplayMenu1()
{
  MyLCD.clear();
  MyLCD.setCursor(0,0);
  MyLCD.print("1: THEM VAN TAY"); 
  MyLCD.setCursor(0,1);
  MyLCD.print("2: XOA VAN TAY");
}

void DisplayMenu2()
{
  MyLCD.clear();
  MyLCD.setCursor(0,0);
  MyLCD.print("1:DOI PASS ADMIN"); 
  MyLCD.setCursor(0,1);
  MyLCD.print("2:XOA HET DULIEU");
}


void DisplayMain()
{
  MyLCD.clear();
  MyLCD.noBlink();
  MyLCD.noCursor();
  MyLCD.setCursor(0,0);
  MyLCD.print("   HT MO KHOA   ");
  MyLCD.setCursor(0,1);
  MyLCD.print("VAN TAY-MAT KHAU");
 
}

void ActionFunction(byte State)
{
   MyLCD.clear();
   byte Result;
  switch(State)
  {
   case STACHANGEPASS:
    {

      MyLCD.setCursor(3,0);
      MyLCD.print("NHAP MA MOI"); 
      MyLCD.setCursor(3,1);
      CurrentPassIndex=0;
      break;
    }
    case STAADDFINGER:
    {

      MyLCD.setCursor(0,0);
      MyLCD.print("THEM VAN TAY"); 
      delay(100);
      IDToSave=CheckNextIDAvailable();

      Result=SetupNewFingerPrint(IDToSave);
   
      while(Result!=true&&Result!=255)
      {
        Result=SetupNewFingerPrint(IDToSave);
      }
      if(Result==true)
      {
        AddIDArray(IDToSave);
        CurrentState=STAMAIN;
        DisplayMain();
      }
      else
      {
        
        CurrentState=STAMAIN;
        DisplayMain();
      }
      break;
    }
    case STADELETEFINGER:
    {

      MyLCD.setCursor(0,0);
      MyLCD.print("XOA VAN TAY"); 
      CurrentID=0;
      CurrentID=CheckNextIDInUse(CurrentID);
      if (CurrentID==MAXDATANUMBER+1) 
      {
         MyLCD.setCursor(0,1);
         MyLCD.print("KHONG CO DU LIEU"); 
      }
      else
      {
         DisplayInformation(CurrentID);
      }
      break;
    }
    case STADELETEALLFINGER:
    {

      MyLCD.setCursor(0,0);
      MyLCD.print("XOA HET DU LIEU"); 
      MyLCD.setCursor(0,1);
      MyLCD.print("*:HUY #:XAC NHAN");
      break;
    }

    case STAOPENGATE:
    {

        MyLCD.setCursor(0,0);
        MyLCD.print("  DA XAC NHAN   ");
        MyLCD.setCursor(0,1);
        MyLCD.print("   CUA DA MO!   ");
        OnLight();
        OnBuzzer();
        delay(200);
        OffBuzzer();
        OpenGate();
        delay(3000);
        CloseGate();
        CurrentState=STAMAIN;
        DisplayMain();
        break;
    }
   
    
  }
}

void DisPlayCheckPass()
{
  MyLCD.clear();
  MyLCD.setCursor(3,0);
  MyLCD.print("NHAP MAT MA:"); 
  MyLCD.setCursor(3,1);

  CurrentPassIndex=0;
  CurrentPass[0]=0;
  CurrentPass[1]=0;
  CurrentPass[2]=0;
  CurrentPass[3]=0;
  CurrentPass[4]=0;
  CurrentPass[5]=0;
}



bool VerifyPass()
{
  char i;
  
  for(i=0;i<6;i++)
  {
    if(CurrentPass[i]!=PassWord[i]) return false;
  }

  return true;
}





void SaveNewFinger()
{
   
   MyLCD.setCursor(0,1);
   MyLCD.print("DA LUU DU LIEU  ");
   delay(500);
   CurrentState=STAMAIN;
   DisplayMain();
}


  void DisplayInformation(byte ID)
{
  MyLCD.setCursor(0,1);
  MyLCD.print("ID:  ");
  MyLCD.print(ID);
}

void DisplayNextIDInfo()
{
      CurrentID=CheckNextIDInUse(CurrentID);
      if (CurrentID==MAXDATANUMBER+1) 
      {
         MyLCD.setCursor(0,1);
         MyLCD.print("DA HET DU LIEU  "); 
      }
      else
      {
         DisplayInformation(CurrentID);
      }
}

void DeleteIDInfor()
{
   DeleteIDArray(CurrentID);
   DeleteFingerPrint(CurrentID);
   MyLCD.setCursor(0,1);
   MyLCD.print("DA XOA THONG TIN"); 
   delay(1000);
   ActionFunction(CurrentState);
   
}



void PrintAllEEPROM()
{
   int EEPROMIndex=0;;
   int ColIndex;
   byte EEPROMData;
   Serial.print("EEPROM SIZE: ");
   Serial.println(E2END);
   Serial.println("============EEPROM DATA===============");
   for(ColIndex=0;ColIndex<16;ColIndex++)
   {
    Serial.print(ColIndex,HEX);
    Serial.print(" ");
   }
    Serial.println(" ");
  while(EEPROMIndex<30)
  //while(EEPROMIndex<E2END)
  {
     for(ColIndex=0;ColIndex<16;ColIndex++)
     {
      EEPROMData=EEPROM.read(EEPROMIndex);
      if(EEPROMData<0x10) Serial.print("0");
      Serial.print(EEPROMData,HEX);
      Serial.print(" ");
      EEPROMIndex++;
      if(EEPROMIndex==E2END) break;
     }
     Serial.println(" ");
  }
    
}





void OpenGate()
{
  for(int i=0;i<50;i++)
  {
    digitalWrite(GATE,HIGH);
    delayMicroseconds(1000);    //position
    digitalWrite(GATE, LOW);
    delay(19);   //balance of 20000 cycle
  }
  
  
}

void CloseGate()
{
 
  for(int i=0;i<50;i++)
  {
    digitalWrite(GATE,HIGH);
    delayMicroseconds(2000);    //position
    digitalWrite(GATE, LOW);
    delay(18);   //balance of 20000 cycle
  }
  delay(500);
}


void OnBuzzer()
{
  digitalWrite(BUZZER,HIGH);
  
}


void OffBuzzer()
{
  digitalWrite(BUZZER,LOW);
}

void OffLight()
{
  digitalWrite(LIGHTRELAY,LOW);
}
void OnLight()
{
  digitalWrite(LIGHTRELAY,HIGH);
} 


void setup()
{

  pinMode(Keycol1, OUTPUT);
  pinMode(Keycol2, OUTPUT);
  pinMode(Keycol3, OUTPUT);


  pinMode(KeyrowA, INPUT_PULLUP);
  pinMode(KeyrowB, INPUT_PULLUP);
  pinMode(KeyrowC, INPUT_PULLUP);
  pinMode(KeyrowD, INPUT_PULLUP);

  pinMode(BUZZER,OUTPUT);
  pinMode(GATE,OUTPUT);
  pinMode(LIGHTRELAY,OUTPUT);
  digitalWrite(GATE,LOW);
  
  FGPSerial.begin(9600);
  DebugSerial.begin(9600);

  PrintAllEEPROM();

  
  delay(100);
  // set the data rate for the sensor serial port
  finger.begin(57600);
  MyLCD.init();                    
  MyLCD.backlight();
  OffLight();
  CloseGate();
  OffBuzzer();
  //InitFingerPrint();
  ReadIndexDatafromEEPROM();
  delay(1000);
  GetPasswordFromEEPROM();
  DisplayMain();
  CurrentState=STAMAIN;
 
}
void loop()                     // run over and over again
{
    byte KeyCode;
    int FoundID;
    
    
    if(CurrentState==STAMAIN)
    {
      FoundID=CheckFingerPrint();
     
      if(FoundID!=1500)
      {
        MyLCD.setCursor(0,0);
        MyLCD.print("  DA XAC NHAN ");
        MyLCD.print(FoundID);
        MyLCD.setCursor(0,1);
        MyLCD.print("   CUA DA MO!   ");
        OnBuzzer();
        OnLight();
        delay(200);
        OffBuzzer();
        OpenGate();
        delay(3000);
        CloseGate();
        CurrentState=STAMAIN;
        DisplayMain();
      }
    }
    
    KeyCode=ScanKeyboard();
    if(KeyCode!=NOKEY)
   {
    switch(CurrentState)
    {
      
      case STAMAIN:
      {
         switch(KeyCode)
            {
                case KEYHASH:
                {
                  CurrentState=STAMENU1;
                  DisplayMenu1();
                  break;  
                }
                case KEY0:
                case KEY1:
                case KEY2:
                case KEY3:
                case KEY4:
                case KEY5:
                case KEY6:
                case KEY7:
                case KEY8:
                case KEY9:
                 {
                  CurrentState=STACHECKPASS;
                  NextState=STAOPENGATE;
                  DisPlayCheckPass();
                  break;
                 }
                  case KEYSTAR:
                  {
                    OffLight();
                    CurrentState=STAMAIN;
                    DisplayMain();
                    break;
                  }
     
            }

        
         break;
      }
      case STAMENU1:
      {
        
        if(KeyCode==KEYSTAR)
        {
          CurrentState=STAMAIN;
          DisplayMain();
        }
        else if(KeyCode==KEYHASH)
        {
          CurrentState=STAMENU2;
          DisplayMenu2();
        }
        else if(KeyCode==KEY1)
        {
          CurrentState=STACHECKPASS;
          NextState=STAADDFINGER;
          DisPlayCheckPass();
        }
         else if(KeyCode==KEY2)
        {
          CurrentState=STACHECKPASS;
          NextState=STADELETEFINGER;
          DisPlayCheckPass();
        }
         break;
      }
       case STAMENU2:
      {
        
        if(KeyCode==KEYSTAR)
        {
          CurrentState=STAMAIN;
          DisplayMain();
        }
        else if(KeyCode==KEYHASH)
        {
          CurrentState=STAMAIN;
          DisplayMain();
        }
        else if(KeyCode==KEY1)
        {
          CurrentState=STACHECKPASS;
          NextState=STACHANGEPASS;
          DisPlayCheckPass();
        }
         else if(KeyCode==KEY2)
        {
          CurrentState=STACHECKPASS;
          NextState=STADELETEALLFINGER;
          DisPlayCheckPass();
        }
        
         break;
      }
     
      case STACHECKPASS:
      {
        
           switch(KeyCode)
           {
              case KEY0:
              case KEY1:
              case KEY2:
              case KEY3:
              case KEY4:
              case KEY5:
              case KEY6:
              case KEY7:
              case KEY8:
              case KEY9:
              {
                if(CurrentPassIndex<6)// max is 6 digit
                {
                  CurrentPass[CurrentPassIndex]=KeyCode;
                  //MyLCD.write(CurrentPass[CurrentPassIndex]+48);
                  MyLCD.print("*");
                  CurrentPassIndex++;
                }
                
                break;
              }
              case KEYHASH:
              {
                
                if(VerifyPass()==true) 
                {
                  CurrentState=NextState;
                  ActionFunction(CurrentState);
                  
                }
                else
                {
                   MyLCD.setCursor(3,1);
                   MyLCD.print("SAI MAT MA!  ");
                   delay(1000);
                   CurrentPassIndex=0;
                   CurrentPass[0]=0;
                   CurrentPass[1]=0;
                   CurrentPass[2]=0;
                   CurrentPass[3]=0;
                   CurrentPass[4]=0;
                   CurrentPass[5]=0;
                   MyLCD.setCursor(3,1);
                   MyLCD.print("             ");
                   MyLCD.setCursor(3,1);
                }
                break;
              }
               case KEYSTAR:
              {
                   CurrentPassIndex=0;
                   CurrentPass[0]=0;
                   CurrentPass[1]=0;
                   CurrentPass[2]=0;
                   CurrentPass[3]=0;
                   CurrentPass[4]=0;
                   CurrentPass[5]=0;
                   CurrentState=STAMAIN;
                   DisplayMain();
              }
            
           }
        
         break;
      }
      case STACHANGEPASS:
      {
        switch(KeyCode)
           {
              case KEY0:
              case KEY1:
              case KEY2:
              case KEY3:
              case KEY4:
              case KEY5:
              case KEY6:
              case KEY7:
              case KEY8:
              case KEY9:
              {
                if(CurrentPassIndex<6)// max is 6 digit
                {
                  CurrentPass[CurrentPassIndex]=KeyCode;
                  //MyLCD.write(CurrentPass[CurrentPassIndex]+48);
                   MyLCD.print("*");
                  CurrentPassIndex++;
                }
                
                break;
              }
              case KEYHASH:
              {
                
                if(CurrentPassIndex<6) 
                {
                  MyLCD.setCursor(3,1);
                  MyLCD.print("CHUA DU 6 KT");
                   delay(1000);
                   CurrentPassIndex=0;
                   CurrentPass[0]=0;
                   CurrentPass[1]=0;
                   CurrentPass[2]=0;
                   CurrentPass[3]=0;
                   CurrentPass[4]=0;
                   CurrentPass[5]=0;
                   MyLCD.setCursor(3,1);
                   MyLCD.print("             ");
                   MyLCD.setCursor(3,1);
                }
                else
                {
                   PassWord[0]=CurrentPass[0];
                   PassWord[1]=CurrentPass[1];
                   PassWord[2]=CurrentPass[2];
                   PassWord[3]=CurrentPass[3];
                   PassWord[4]=CurrentPass[4];
                   PassWord[5]=CurrentPass[5];
                   SavePasswordToEEPROM();
                   MyLCD.setCursor(3,1);
                   MyLCD.print("DA LUU MA MOI");
                   
                   delay(1000);
                   CurrentPassIndex=0;
                   CurrentPass[0]=0;
                   CurrentPass[1]=0;
                   CurrentPass[2]=0;
                   CurrentPass[3]=0;
                   CurrentPass[4]=0;
                   CurrentPass[5]=0;
                   CurrentState=STAMAIN;
                   DisplayMain();
                }
                break;
              }
               case KEYSTAR:
              {
                   CurrentPassIndex=0;
                   CurrentPass[0]=0;
                   CurrentPass[1]=0;
                   CurrentPass[2]=0;
                   CurrentPass[3]=0;
                   CurrentPass[4]=0;
                   CurrentPass[5]=0;
                   CurrentState=STAMAIN;
                   DisplayMain();
                   break;
              }
            
           }
        break;
      }

      case STADELETEALLFINGER:
      {
        if(KeyCode==KEYSTAR)
        {
          
          CurrentState=STAMAIN;
          DisplayMain();
        }
        else if(KeyCode==KEYHASH)
        {
          DeleteAllFinger();
          delay(1000);
          CurrentState=STAMAIN;
          DisplayMain();
        }

        break;
      }

      case STADELETEFINGER:
      {
        switch(KeyCode)
           {
            case KEYSTAR:
            {
              CurrentState=STAMAIN;
              DisplayMain();
              break;
            }
            case KEY0:
            {
              DisplayNextIDInfo();
              break;
            }
            case KEYHASH:
            {
              DeleteIDInfor();
              
              break;
            }
           }
        break;
      }
     
      
    }
   }


}
