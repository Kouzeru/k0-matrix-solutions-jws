class Button {
  private:
    // button state stuffs
    int buttonHold;
    int buttonHoldTime;
    int buttonHoldPress;
    int buttonLastTime;
    int buttonPress;
    int buttonRelease;
    int regHoldTime;
    int regButton;
    int regTime = 25;
    int holdRate = 100;
    int holdDelay = 500; 
    
  public:
    int update(int blend){
      int button;
      // check the value from hardware
      int k = analogRead(A0);
      int value = (((2048*1024)/(k+1))+512)/1024;
      if      ( value < 4 ) { button = 3; }
      else if ( value < 5 ) { button = 2; }
      else if ( value < 7 ) { button = 1; }
      else if ( value < 9 ) { button = 3; }
      else                  { button = 0; }
      
      // update buttonstates
      int holdTime = millis();
      if ( !blend ){
        if ( button != buttonHold ){
          if ( regButton != button ){
              regButton = button;
              regHoldTime = holdTime;
          }
          if ( holdTime - regHoldTime > regTime ){
            buttonHold = button;
            buttonPress = button;
            buttonRelease = buttonHold;
            buttonHoldPress = button;
            buttonHoldTime = holdTime;
            buttonLastTime = holdTime;
          }
        }else{
          regButton = 0;
          buttonPress = 0;
          buttonRelease = 0;
          if ( holdTime - buttonHoldTime > holdDelay ){
            buttonHoldTime += holdRate;
            buttonHoldPress = button;
          }else{
            buttonHoldPress = 0;
          }
        }
      }else{
        button = blend;
        buttonHold = button;
        buttonPress = button;
        buttonRelease = buttonHold;
        buttonHoldPress = button;
        buttonHoldTime = holdTime;
        buttonLastTime = holdTime;
      }
      return button;
    }
    // refreshes the button states
    // always report the latest button state
    int getHold(){      return buttonHold;    }
    // reports button whenever get released
    int getRelease(){      return buttonRelease;    }
    // reports pressed button
    int getPress(){      return buttonPress;    }
    // reports repeated press by hold button
    int getHoldPress(){      return buttonHoldPress;    }
    // reports last time button is pressed
    int getLastPressTime(){ return buttonLastTime; }
    // sets delay for repeated presses
    void setDelay(int value){      holdDelay = value;    }
    // sets rate for repeated presses
    void setRate(int value){      holdRate = value;    }

    
};
