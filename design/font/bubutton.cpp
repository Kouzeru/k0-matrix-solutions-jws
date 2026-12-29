const byte ROWS = 4; //four rows
const byte COLS = 4; //four columns
byte rowPins[ROWS] = {39, 40, 41, 42}; //connect to the row pinouts of the keypad
byte colPins[COLS] = {35, 36, 37, 38}; //connect to the column pinouts of the keypad


void setup(){
  // Initialize
  for(char k=0; k<4; k++){
    pinMode(colPins[k],INPUT_PULLUP);
    pinMode(rowPins[k],INPUT);
    digitalWrite(rowPins[k],HIGH);
  }
  
  Serial.begin(9600);
}
  
void loop(){
    char i=0;
    for(char k=0;k<ROWS;k++){
        pinMode(rowPins[k],OUTPUT);
        digitalWrite(rowPins[k],LOW);
        for(char l=0;l<COLS;l++){
            Serial.print(digitalRead(colPins[l])?"0":"1");
        }
        pinMode(rowPins[k],INPUT);
    }
    Serial.println();
}