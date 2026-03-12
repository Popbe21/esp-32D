#include <Arduino.h>
#include <ESP32Servo.h>
#include <BLEGamepadClient.h>

// Servo setup - 6 servos total
Servo servos[6];
const int SERVO_PINS[6] = {18, 19, 21, 22, 23, 25};  // GPIO pins for each servo
int servoAngles[6] = {90, 90, 90, 90, 90, 90};       // Current angles
const int MIN_ANGLE = 0;
const int MAX_ANGLE = 180;
const int SERVO_SPEED = 2;

// Servo names for easy reference
const char* SERVO_NAMES[6] = {
  "Servo 0 (GPIO 18)",
  "Servo 1 (GPIO 19)",
  "Servo 2 (GPIO 21)",
  "Servo 3 (GPIO 22)",
  "Servo 4 (GPIO 23)",
  "Servo 5 (GPIO 25)"
};

// Controller
XboxController controller;
bool manualMode = false;
int selectedServo = 0;  // For manual mode

void printMenu() {
  Serial.println("\n╔═══════════════════════════════════════════════════════��════╗");
  Serial.println("║     ESP32 Xbox Controller - 6 Servo Control System        ║");
  Serial.println("╚════════════════════════════════════════════════════════════╝");
  Serial.println("\n[GAMEPAD MAPPING]");
  Serial.println("  Left Stick X  → Servo 0 (GPIO 18) - Left/Right");
  Serial.println("  Left Stick Y  → Servo 1 (GPIO 19) - Up/Down");
  Serial.println("  Right Stick X → Servo 2 (GPIO 21) - Left/Right");
  Serial.println("  Right Stick Y → Servo 3 (GPIO 22) - Up/Down");
  Serial.println("  D-Pad Up/Down → Servo 4 (GPIO 23)");
  Serial.println("  D-Pad Left/Right → Servo 5 (GPIO 25)");
  
  Serial.println("\n[BUTTON CONTROLS]");
  Serial.println("  Press A      → Toggle Manual Mode");
  Serial.println("  Press B      → Select Previous Servo (Manual)");
  Serial.println("  Press X      → Select Next Servo (Manual)");
  Serial.println("  Press Y      → Center All Servos");
  
  Serial.println("\n[SERIAL COMMANDS]");
  Serial.println("  'scan'       - Scan for Xbox controller");
  Serial.println("  'connect'    - Connect to gamepad");
  Serial.println("  'status'     - Show all servo angles");
  Serial.println("  'manual'     - Toggle manual mode");
  Serial.println("  'select X'   - Select servo 0-5 (manual mode)");
  Serial.println("  'left'       - Move selected servo left (manual)");
  Serial.println("  'right'      - Move selected servo right (manual)");
  Serial.println("  'angle X YY' - Set servo X to YY degrees");
  Serial.println("  'center'     - Center all servos to 90°");
  Serial.println("  'help'       - Show this menu");
  Serial.println("════════════════════════════════��═════════════════════════\n");
}

void printServoStatus() {
  Serial.println("\n[SERVO STATUS]");
  for (int i = 0; i < 6; i++) {
    Serial.print("  ");
    Serial.print(SERVO_NAMES[i]);
    Serial.print(" → ");
    Serial.print(servoAngles[i]);
    Serial.println("°");
  }
  Serial.println();
}

void centerAllServos() {
  Serial.println("[ACTION] Centering all servos to 90°...");
  for (int i = 0; i < 6; i++) {
    servoAngles[i] = 90;
    servos[i].write(90);
  }
  Serial.println("✓ All servos centered\n");
}

void handleSerialInput(String input) {
  input.toLowerCase();
  input.trim();
  
  if (input == "scan") {
    Serial.println("\n[SCAN] Scanning for BLE gamepads...");
    Serial.println("Make sure your Xbox controller is in pairing mode!");
    Serial.println("(Hold the pairing button until LED flashes)\n");
    
  } 
  else if (input == "connect") {
    Serial.println("\n[CONNECT] Attempting to connect to gamepad...");
    Serial.println("Put your Xbox controller in pairing mode (hold pairing button)");
    Serial.println("Waiting for connection...\n");
    
  } 
  else if (input == "status") {
    Serial.println("\n[STATUS]");
    if (controller.isConnected()) {
      Serial.println("✓ Controller CONNECTED\n");
    } else {
      Serial.println("✗ Controller NOT connected\n");
    }
    printServoStatus();
    
  } 
  else if (input == "manual") {
    manualMode = !manualMode;
    if (manualMode) {
      Serial.println("\n[MANUAL MODE] Enabled");
      Serial.println("Selected Servo: ");
      Serial.print(SERVO_NAMES[selectedServo]);
      Serial.println("\nUse 'select X', 'left', 'right', or 'angle 0 45' commands\n");
    } else {
      Serial.println("\n[MANUAL MODE] Disabled");
      Serial.println("Back to gamepad control\n");
    }
    
  } 
  else if (input.startsWith("select ")) {
    if (manualMode) {
      String servoStr = input.substring(7);
      int servo = servoStr.toInt();
      
      if (servo >= 0 && servo < 6) {
        selectedServo = servo;
        Serial.print("Selected: ");
        Serial.println(SERVO_NAMES[selectedServo]);
      } else {
        Serial.println("Invalid servo number! Use 0-5");
      }
    } else {
      Serial.println("Enable manual mode first with 'manual' command");
    }
    
  } 
  else if (input == "left") {
    if (manualMode) {
      servoAngles[selectedServo] = max(servoAngles[selectedServo] - SERVO_SPEED * 5, MIN_ANGLE);
      servos[selectedServo].write(servoAngles[selectedServo]);
      Serial.print(SERVO_NAMES[selectedServo]);
      Serial.print(" moved LEFT → Angle: ");
      Serial.println(servoAngles[selectedServo]);
    } else {
      Serial.println("Enable manual mode first with 'manual' command");
    }
    
  } 
  else if (input == "right") {
    if (manualMode) {
      servoAngles[selectedServo] = min(servoAngles[selectedServo] + SERVO_SPEED * 5, MAX_ANGLE);
      servos[selectedServo].write(servoAngles[selectedServo]);
      Serial.print(SERVO_NAMES[selectedServo]);
      Serial.print(" moved RIGHT → Angle: ");
      Serial.println(servoAngles[selectedServo]);
    } else {
      Serial.println("Enable manual mode first with 'manual' command");
    }
    
  } 
  else if (input.startsWith("angle ")) {
    // Format: "angle X YY" (servo X, angle YY)
    String params = input.substring(6);
    int spaceIdx = params.indexOf(' ');
    
    if (spaceIdx > 0) {
      int servoNum = params.substring(0, spaceIdx).toInt();
      int angle = params.substring(spaceIdx + 1).toInt();
      
      if (servoNum >= 0 && servoNum < 6 && angle >= MIN_ANGLE && angle <= MAX_ANGLE) {
        servoAngles[servoNum] = angle;
        servos[servoNum].write(angle);
        Serial.print(SERVO_NAMES[servoNum]);
        Serial.print(" set to: ");
        Serial.print(angle);
        Serial.println(" degrees");
      } else {
        Serial.println("Invalid parameters! Use: angle X YY (X=0-5, YY=0-180)");
      }
    } else {
      Serial.println("Format: angle X YY (e.g., 'angle 0 45')");
    }
    
  } 
  else if (input == "center") {
    centerAllServos();
    
  } 
  else if (input == "help") {
    printMenu();
    
  } 
  else if (input.length() > 0) {
    Serial.println("Unknown command. Type 'help' for menu.");
  }
}

void setup(void) {
  Serial.begin(115200);
  delay(2000);
  
  // Initialize all servos
  Serial.println("\n[SETUP] Initializing 6 servos...");
  for (int i = 0; i < 6; i++) {
    servos[i].attach(SERVO_PINS[i]);
    servos[i].write(90);
    Serial.print("  ✓ ");
    Serial.println(SERVO_NAMES[i]);
    delay(100);
  }
  
  // Initialize BLE Gamepad Client
  controller.begin();
  Serial.println("[SETUP] BLE Gamepad Client started");
  
  // Print welcome message
  printMenu();
}

void loop() {
  // Handle serial input
  if (Serial.available()) {
    String input = Serial.readStringUntil('\n');
    handleSerialInput(input);
  }
  
  // Handle gamepad input (if not in manual mode)
  if (!manualMode && controller.isConnected()) {
    XboxControlsState state;
    controller.read(&state);
    
    // ========== JOYSTICK MAPPING ==========
    
    // Left Stick X → Servo 0
    if (state.leftStickX < -0.3) {
      servoAngles[0] = max(servoAngles[0] - SERVO_SPEED, MIN_ANGLE);
    } 
    else if (state.leftStickX > 0.3) {
      servoAngles[0] = min(servoAngles[0] + SERVO_SPEED, MAX_ANGLE);
    }
    servos[0].write(servoAngles[0]);
    
    // Left Stick Y → Servo 1 (inverted for intuitive control)
    if (state.leftStickY > 0.3) {
      servoAngles[1] = max(servoAngles[1] - SERVO_SPEED, MIN_ANGLE);
    } 
    else if (state.leftStickY < -0.3) {
      servoAngles[1] = min(servoAngles[1] + SERVO_SPEED, MAX_ANGLE);
    }
    servos[1].write(servoAngles[1]);
    
    // Right Stick X → Servo 2
    if (state.rightStickX < -0.3) {
      servoAngles[2] = max(servoAngles[2] - SERVO_SPEED, MIN_ANGLE);
    } 
    else if (state.rightStickX > 0.3) {
      servoAngles[2] = min(servoAngles[2] + SERVO_SPEED, MAX_ANGLE);
    }
    servos[2].write(servoAngles[2]);
    
    // Right Stick Y → Servo 3 (inverted)
    if (state.rightStickY > 0.3) {
      servoAngles[3] = max(servoAngles[3] - SERVO_SPEED, MIN_ANGLE);
    } 
    else if (state.rightStickY < -0.3) {
      servoAngles[3] = min(servoAngles[3] + SERVO_SPEED, MAX_ANGLE);
    }
    servos[3].write(servoAngles[3]);
    
    // ========== D-PAD MAPPING ==========
    
    // D-Pad Up/Down → Servo 4
    if (state.dpadUp) {
      servoAngles[4] = max(servoAngles[4] - SERVO_SPEED * 2, MIN_ANGLE);
    }
    else if (state.dpadDown) {
      servoAngles[4] = min(servoAngles[4] + SERVO_SPEED * 2, MAX_ANGLE);
    }
    servos[4].write(servoAngles[4]);
    
    // D-Pad Left/Right → Servo 5
    if (state.dpadLeft) {
      servoAngles[5] = max(servoAngles[5] - SERVO_SPEED * 2, MIN_ANGLE);
    }
    else if (state.dpadRight) {
      servoAngles[5] = min(servoAngles[5] + SERVO_SPEED * 2, MAX_ANGLE);
    }
    servos[5].write(servoAngles[5]);
    
  } 
  else if (!controller.isConnected() && !manualMode) {
    // Optional: show connection status periodically
    static unsigned long lastStatusTime = 0;
    if (millis() - lastStatusTime > 5000) {
      Serial.println("[INFO] Waiting for gamepad connection... (Type 'scan' to search)");
      lastStatusTime = millis();
    }
  }
  
  delay(50);
}