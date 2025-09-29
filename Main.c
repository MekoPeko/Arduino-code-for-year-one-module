#define STX 0x70
#define ETX 0x71

#define BUTTON_PIN 8  // Pin for the button
#define BUZZER_PIN 5  // Pin for the buzzer
#define TILT_PIN 2    // Pin for the tilt switch, the tilt switch was broken so I used a button insted
#define LED_PIN 3     // Pin for the existing LED
#define NEW_LED_PIN 7 // Pin for the new LED
#define JOYSTICK_X_PIN A5  // Joystick X-axis pin connected to A5
#define MOTOR_PIN 9    // Pin for the motor (PWM pin)

char txButton, txTilt, txPot, txA, txB, txC, txD;
char txBuffer[8] = {0, 0, 0, 0, 0, 0, 0, ETX};
char rxBuffer[7];
char rxButton, rxTilt, rxPot, rxA, rxB, rxC, rxD;
int rx_index;

void readInputs() {
  // Reads the button input
  txButton = digitalRead(BUTTON_PIN);  // Read the button state (HIGH = pressed, LOW = not pressed)
  
  // Read the tilt switch input
  txTilt = digitalRead(TILT_PIN);  // Read the tilt state (HIGH = tialted, LOW = not tilted)
    
  // Read the joystick X-axis value
  int joystickX = analogRead(JOYSTICK_X_PIN);  // Read the joystick X-axis value (0 to 1023)
  txPot = map(joystickX, 0, 1023, 0, 127);  // Map joystick value to fit in byte size (0-127)
   //Serial.println(txPot,DEC); // this is for the debug to see if the txPot is getting the right val from the joystick
  
}

void writeOutputs() {
  // Check the state of the button and set txButton accordingly
  if (rxButton == HIGH) {
    digitalWrite(BUZZER_PIN, HIGH);  // Turn on the buzzer when button is pressed
  } else {
    digitalWrite(BUZZER_PIN, LOW);  // Turn off the buzzer when button is not pressed
  }

  if (rxTilt == HIGH) {
    digitalWrite(NEW_LED_PIN, HIGH);  // Turn on the new LED if tilt is HIGH
  } else {
    digitalWrite(NEW_LED_PIN, LOW);  // Turn off the new LED if tilt is LOW
  }

  // Correct the motor control logic:
  int motorSpeed = map(rxPot, 0, 127, 0,255);  // Map the received rxPot value to PWM range
  //Serial.println(motorSpeed); //this is to debug to make sure motorSpeed is being set the right val
  analogWrite(MOTOR_PIN, motorSpeed);  // Set motor speed using PWM
}

char encrypt(char in_char) {
  return in_char;
}

char decrypt(char in_char) {
  return in_char;
}

// the setup routine runs once when you press reset:
void setup() {
  pinMode(BUTTON_PIN, INPUT);  // Set button pin as input
  pinMode(BUZZER_PIN, OUTPUT); // Set buzzer pin as output
  pinMode(TILT_PIN, INPUT);    // Set the tilt pin as input
  pinMode(LED_PIN, OUTPUT);    // Set the digital pin 3 as output for the existing LED
  pinMode(NEW_LED_PIN, OUTPUT); // Set the digital pin 7 as output
  pinMode(JOYSTICK_X_PIN, INPUT); // Set the joystick X-axis pin as input
  pinMode(MOTOR_PIN, OUTPUT);    // Set the motor pin as an output

  // initialize serial communication at 9600 bits per second:
  Serial.begin(9600);
}

const long txInterval = 200;              // interval at which to tx bit (milliseconds)
int tx_state = 0;
char tx_char = 'H';
char chr;
unsigned long previousTxMillis = 0;        // will store last time LED was updated

char tx_string[] = "Hello World";
#define TX_START_OF_TEXT  -1
int tx_string_state = TX_START_OF_TEXT;

char getTxChar() {
  char chr;
  switch (tx_string_state) {
    case TX_START_OF_TEXT:
      tx_string_state = 0;
      txBuffer[0] = txButton;  // Add button state to the data packet
      txBuffer[1] = txTilt;    // Add tilt/button state to the data packet
      txBuffer[2] = txPot;     // Add joysticks x-axis value to the data packet
      txBuffer[3] = txA;
      txBuffer[4] = txB;
      txBuffer[5] = txC;
      txBuffer[6] = txD;
      return STX;
      break;

    default:
      chr = txBuffer[tx_string_state];
      tx_string_state++;
      if (chr == ETX) {  // End of string
        tx_string_state = TX_START_OF_TEXT;  // Update the tx string state to start sending the string again
        return ETX;  // Send End of Text character
      } else {
        return chr;  // Send a character in the string
      }
      break;
  }
}

void txChar() {
  unsigned long currentTxMillis = millis();
  if (currentTxMillis - previousTxMillis >= txInterval) {
    previousTxMillis = previousTxMillis + txInterval;

    switch (tx_state) {
      case 0:
        chr = encrypt(getTxChar());
        digitalWrite(3, HIGH);  // Transmit Start bit
        tx_state++;
        break;

      case 1:
      case 2:
      case 3:
      case 4:
      case 5:
      case 6:
      case 7:
        if ((chr & 0x40) != 0) {  // Transmit each bit in turn
          digitalWrite(3, HIGH);
        } else {
          digitalWrite(3, LOW);
        }
        chr = chr << 1;  // Shift left to present the next bit
        tx_state++;
        break;

      case 8:
        digitalWrite(3, HIGH);  // Transmit Stop bit
        tx_state++;
        break;

      default:
        digitalWrite(3, LOW);
        tx_state++;
        if (tx_state > 20) tx_state = 0;  // Start resending the character
        break;
    }
  }
}

const long rxInterval = 20;  // interval at which to read bit (milliseconds)
int rx_state = 0;
char rx_char;
unsigned long previousRxMillis = 0;  // will store last time LED was updated
int rx_bits[10] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0};

void rxChar() {
  unsigned long currentRxMillis = millis();
  int sensorValue;
  int i;

  if (currentRxMillis - previousRxMillis >= rxInterval) {
    previousRxMillis = previousRxMillis + rxInterval;
    sensorValue = analogRead(A0);  // Assuming you have a photoresistor or some input for receiving data

    switch (rx_state) {
      case 0:
        if (sensorValue >= 200) {
          rx_bits[0]++;
          rx_state++;
        }
        break;

      case 100:
        if ((rx_bits[0] >= 6) && (rx_bits[8] >= 6)) {  // Valid start and stop bits
          rx_char = 0;
          for (i = 1; i < 8; i++) {
            rx_char = rx_char << 1;
            if (rx_bits[i] >= 6) rx_char = rx_char | 0x01;
          }
          rx_char = decrypt(rx_char);
          Serial.println(rx_char + 0);

          switch (rx_char) {
            case STX:
              rx_index = 0;
              break;

            case ETX:
              rxButton = rxBuffer[0]; // Get the button value from received data
              rxTilt = rxBuffer[1]; // Get the tilt/button value from received data
              rxPot = rxBuffer[2];  // Get the joystick x-axis value from received data
              rxA = rxBuffer[3];
              rxB = rxBuffer[4];
              rxC = rxBuffer[5];
              rxD = rxBuffer[6];
              rx_index = 0;
              break;

            default:
              rxBuffer[rx_index] = rx_char;
              rx_index++;
              break;
          }
        } else {
          Serial.println("Rx error");
        }
        for (i = 0; i < 10; i++) {
          rx_bits[i] = 0;
        }
        rx_state = 0;
        break;

      default:
        if (sensorValue >= 200) {
          rx_bits[rx_state / 10]++;
        }
        rx_state++;
        break;
    }
  }
}

void loop() {
  readInputs();  // Read the joystick,button and tilt state
  txChar();      // Transmit data
  rxChar();      // Receive data
  writeOutputs();  // Set motor speed, buzzer and LED to there on or off states
}