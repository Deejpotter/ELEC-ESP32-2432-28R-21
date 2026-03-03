//* Template for using Squareline Studio ui output with
//*   Cheap Yellow Display ("CYD") (aka ESP32-2432S028R)
//*
//*

#include <Arduino.h>      // For the pin definitions and other Arduino functions.
#include <SPI.h>          // For interfacing with the touch screen.
#include "RGBledDriver.h" // The custom functions for controlling the RGB LED.
#include <MobaTools.h>    // For the non-blocking stepper motor and button logic.
#include <Preferences.h>  // Used for persistent storage of settings and other information that should be saved between reboots.

/*Using LVGL with Arduino requires some extra steps:
 *Be sure to read the docs here: https://docs.lvgl.io/master/get-started/platforms/arduino.html  */
#include <lvgl.h>
#include <TFT_eSPI.h>
#include "ui.h"
#include <XPT2046_Touchscreen.h>

/**
 * Files included for types and functions used in the UI.
 */
#include "ui_events.h"

// A library for interfacing with the touch screen
//
// Can be installed from the library manager (Search for "XPT2046")
// https://github.com/PaulStoffregen/XPT2046_Touchscreen
// ----------------------------
// Touch Screen pins
// ----------------------------
// The CYD touch uses some non default
// SPI pins
#define XPT2046_IRQ 36
#define XPT2046_MOSI 13
#define XPT2046_MISO 12
#define XPT2046_CLK 14
#define XPT2046_CS 33

// These are the step and direction pins for the stepper motor.
#define STEP_PIN 22
#define DIR_PIN 21

// Power On/Off
#define ONOFF_PIN 1 // on CYD is U0TXD on P1 TX NOTE: Serial debug will no longer work

// MoBaTools uses a const byte for the pin number so that's what I'm using too.
const byte LIMIT_SWITCH_PIN = 35;

/**
 * --------- Homing state definitions for the homing sequence ---------
 * These states represent the different phases of the homing sequence.
 * An enum is used to make it easy to access the different states and to ensure that only valid states are used.
 */
enum HomingState
{
    UNHOMED,                // The actuator has not been homed yet
    HOMING_MOVING_TO_LIMIT, // Moving towards limit switch
    HOMING_BACKOFF,         // Moving away from limit switch
    HOMING_COMPLETE,        // Homing sequence completed successfully.
    HOMING_ERROR,           // Error occurred during homing
    LIMIT_TRIGGERED         // Limit switch triggered

};

// Set the initial homing state to UNHOMED to make sure the actuator is homed to set the home position for absolute positioning.
HomingState homingState = UNHOMED;

/**
 * --------- Persistent settings ---------
 * Add properties here that should be saved between reboots.
 * todo: Persist these settings using the Preferences library.
 * Reference: https://docs.espressif.com/projects/arduino-esp32/en/latest/tutorials/preferences.html
 * todo: Sync these settings on load
 */
// Initialise the preferences object to store the settings.
Preferences preferences;

// Namespace for preferences to avoid conflicts
const char *PREF_NAMESPACE = "actuator";
// Key for storing target height
const char *PREF_TARGET_HEIGHT = "targetHeight";

uint16_t stepsPerRevolution = 200;                                   // The number of steps per revolution of the stepper motor.
uint16_t microstepping = 8;                                         // The microstepping setting of the stepper motor driver.
uint16_t leadScrewPitch = 8;                                       // The pitch of the lead screw in mm.
uint32_t stepsPerMM = (stepsPerRevolution * microstepping) / leadScrewPitch; // The number of steps per mm of travel.
uint32_t targetHeight = 600 * stepsPerMM;                           // The target height in steps. Default is 1000mm.

/**
 * --------- Initialise the non persistent settings here ---------
 * todo: Find the correct values for these settings and update them.
 */
const uint32_t MAX_SPEED = 240000;   // The maximum speed to use when moving the motor.
const uint32_t BACKOFF_DISTANCE = 1000; // Number of steps to back off (adjust as needed).
const uint16_t ACCELERATION = 500;     // The acceleration to use when moving the motor.
const uint32_t HOMING_SPEED = 10000;    // The speed to use when homing the motor.

int32_t currentSpeed = MAX_SPEED; // Used to track the current speed of the motor. Should be initialised to the maximum speed and updated as needed eg. when homing.
int32_t backoffTarget = 0;        // Target position for backoff movement. Should be set to current position + BACKOFF_DISTANCE when the limit switch is triggered.
int32_t jogDistance = 200;        // The distance to move when jogging the motor.
int32_t jogTargetPosition = 0;    // Track the intended final position for incremental jogging movements.

/**
 * --------- Initialise the stepper motor using MoToStepper ---------
 * Reference: https://github.com/MicroBahner/MobaTools/blob/master/MobaTools-260-en.pdf
 */
MoToStepper stepper(stepsPerRevolution *microstepping, STEPDIR);

/**
 * --------- Set up the limit switch using MoToButtons ---------
 * Reference: https://github.com/MicroBahner/MobaTools/blob/master/MobaTools-260-en.pdf
 */

// Unused implementation of the limit switch using ezButton.
// ezButton limitSwitch(LIMIT_SWITCH_PIN);

// Address of an array with the pin numbers of the switches. The switches must be connected against Gnd.(Pressed results in LOW at the pin).
// The setting of the pins ( pinMode ) is done in the Lib. It is not necessary to do this in the setup().
const byte buttonPins[] = {LIMIT_SWITCH_PIN};
// Number of connected switches ( length of the array buttons).
const byte buttonCount = 1;
// The debounce time in milliseconds.
byte debounceTime = 100;
// Time ( in ms ) to distinguish between short an long button press. Maximum is debounce time * 255
int longPressTime = 1000;
// Initialize the MoToButtons object using the defined pins and settings.
MoToButtons myButtons(buttonPins, buttonCount, debounceTime, longPressTime);
// Set up a limitSwitch variable to easily access the limit switch.
const byte limitSwitch = 0;

/**
 * --------- The settings from the template for the screen and touch setup ---------
 * They probably shouldn't be changed unless there is a good reason.
 */
SPIClass mySpi = SPIClass(VSPI); // Set the SPI class to use for the touch screen.
// SPIClass mySpi = SPIClass(HSPI); // The original template suggested touch doesn't work with this option but either one works fine.
XPT2046_Touchscreen ts(XPT2046_CS, XPT2046_IRQ);
/*Change to your screen resolution*/
static const uint16_t screenWidth = 320;
static const uint16_t screenHeight = 240;
static lv_disp_draw_buf_t draw_buf;
static lv_color_t buf[screenWidth * screenHeight / 10];
TFT_eSPI tft = TFT_eSPI(screenWidth, screenHeight); /* TFT instance */
#if LV_USE_LOG != 0
/* Serial debugging */
void my_print(const char *buf)
{
    Serial.printf(buf);
    Serial.flush();
}
#endif

/**
 * --------- Template functions for the display and touch setup ---------
 */
/**
 * This function was included in the original template for flushing the display buffer to the screen.
 */
void my_disp_flush(lv_disp_drv_t *disp_drv, const lv_area_t *area, lv_color_t *color_p)
{
    uint32_t w = (area->x2 - area->x1 + 1);
    uint32_t h = (area->y2 - area->y1 + 1);
    tft.startWrite();
    tft.setAddrWindow(area->x1, area->y1, w, h);
    tft.pushColors((uint16_t *)&color_p->full, w * h, true);
    tft.endWrite();
    lv_disp_flush_ready(disp_drv);
}

/**
 * This function was included in the original template for reading the touchpad input.
 * The function reads the touchpad input and updates the data structure with the current touchpad state for use later.
 */
void my_touchpad_read(lv_indev_drv_t *indev_drv, lv_indev_data_t *data)
{
    uint16_t touchX, touchY;
    bool touched = (ts.tirqTouched() && ts.touched()); // this is the version needed for XPT2046 touchscreen
    if (!touched)
    {
        data->state = LV_INDEV_STATE_REL;
    }
    else
    {
        // the following three lines are specific for using the XPT2046 touchscreen
        TS_Point p = ts.getPoint();
        touchX = map(p.x, 200, 3700, 1, screenWidth);  /* Touchscreen X calibration */
        touchY = map(p.y, 240, 3800, 1, screenHeight); /* Touchscreen Y calibration */
        data->state = LV_INDEV_STATE_PR;
        /*Set the coordinates*/
        data->point.x = touchX;
        data->point.y = touchY;
    }
}

/**
 * This is the function that initializes the user interface that was initially included in the template.
 * It's called from the setup function to set up the user interface.
 */
void InitialiseInterface()
{
    //   Serial.begin(115200); /* prepare for possible serial debug */
    //   String LVGL_Arduino = "Hello Arduino! ";
    //   LVGL_Arduino += String('V') + lv_version_major() + "." + lv_version_minor() + "." + lv_version_patch();
    //   Serial.println(LVGL_Arduino);
    //   Serial.println("I am LVGL_Arduino");

    // Set CYD LED to off
    initRGBled();
    ChangeRGBColor(RGB_COLOR_0);
    lv_init();
#if LV_USE_LOG != 0
    lv_log_register_print_cb(my_print); /* register print function for debugging */
#endif
    mySpi.begin(XPT2046_CLK, XPT2046_MISO, XPT2046_MOSI, XPT2046_CS); /* Start second SPI bus for touchscreen */
    ts.begin(mySpi);                                                  /* Touchscreen init */
    ts.setRotation(1);                                                /* Landscape orientation */
    tft.begin();                                                      /* TFT init */
    tft.setRotation(3);                                               // Landscape orientation  1 =  CYC usb on right, 2 for vertical SAB: 3= Landscape +180
                                                                      //   tft.invertDisplay(1);                                             // SAB needed to invert display
    lv_disp_draw_buf_init(&draw_buf, buf, NULL, screenWidth * screenHeight / 10);
    /*Initialize the display*/
    static lv_disp_drv_t disp_drv;
    lv_disp_drv_init(&disp_drv);
    /*Change the following line to your display resolution*/
    disp_drv.hor_res = screenWidth;
    disp_drv.ver_res = screenHeight;
    disp_drv.flush_cb = my_disp_flush;
    disp_drv.draw_buf = &draw_buf;
    lv_disp_drv_register(&disp_drv);
    /*Initialize the (dummy) input device driver*/
    static lv_indev_drv_t indev_drv;
    lv_indev_drv_init(&indev_drv);
    indev_drv.type = LV_INDEV_TYPE_POINTER;
    indev_drv.read_cb = my_touchpad_read;
    lv_indev_drv_register(&indev_drv);
    /* Uncomment to create simple label */
    // lv_obj_t *label = lv_label_create( lv_scr_act() );
    // lv_label_set_text( label, "Hello Ardino and LVGL!");
    // lv_obj_align( label, LV_ALIGN_CENTER, 0, 0 );
    ui_init();
}

/**
 * --------- Custom user functions ---------
 * Add any custom functions here so the main loop and setup functions are kept clean and easy to read.
 */

/**
 * Starts the homing sequence.
 * The motor should move towards the limit switch at a slow speed then run the backoff sequence.
 */
void startHoming()
{
    // Set the homing state to moving to the limit switch so the rest of the program knows the motor is homing.
    homingState = HOMING_MOVING_TO_LIMIT;
    // Set the speed to a slow speed for precise movement.
    stepper.setSpeedSteps(HOMING_SPEED); // Speed in steps/10seconds
    // Move the motor towards the limit switch.
    stepper.rotate(-1);
}

/**
 * Callback function for the limit trigger message box buttons
 */
static void limit_trigger_msgbox_event_cb(lv_event_t *e)
{
    lv_obj_t *obj = lv_event_get_current_target(e);
    lv_obj_t *mbox = (lv_obj_t *)lv_event_get_user_data(e);
    uint16_t btn_id = lv_msgbox_get_active_btn(mbox);

    if (btn_id == 0)
    {
        // User chose to re-home (first button)
        startHoming();
    }
    else if (btn_id == 1)
    {
        // User chose to just clear the warning (second button)
        homingState = HOMING_COMPLETE;
        lv_label_set_text(ui_HomingStatusLabel, "Homing complete!");
    }
    lv_obj_del(mbox);
}

/**
 * Creates and shows a popup dialog when limit switch is triggered
 */
void create_limit_trigger_popup()
{
    static const char *btns[] = {"Re-home", "Clear", ""};
    lv_obj_t *mbox = lv_msgbox_create(lv_scr_act(), "Limit Switch Triggered",
                                      "The limit switch has been triggered.\nChoose how to proceed:", btns, true);
    lv_obj_add_event_cb(mbox, limit_trigger_msgbox_event_cb, LV_EVENT_VALUE_CHANGED, mbox);
    lv_obj_center(mbox);
}

/**
 * Handles the backoff sequence after the limit switch is triggered.
 * Should move the motor away from the limit switch by the backoff distance then set the home position.
 */
void HomingBackoff()
{
    // Sets the zero position of the motor to BACKOFF_DISTANCE steps away from the limit switch.
    stepper.setZero(BACKOFF_DISTANCE);

    // Set the homing state to backoff.
    homingState = HOMING_BACKOFF;

    // Using homingSpeed which should be slower than normal operation for precise and safe movement.
    stepper.setSpeedSteps(HOMING_SPEED); // Speed in steps/10seconds

    // Move the motor to the 0 position which should be BACKOFF_DISTANCE steps away from the limit switch.
    stepper.moveTo(0);

    // Update UI to show backoff status
    lv_label_set_text(ui_HomingStatusLabel, "Backing off...");
}

/**
 * Handles the limit switch logic.
 *
 * This function is called when the limit switch state changes.
 * It manages the transition between homing states and implements
 * the backoff sequence using MobaTools' non-blocking movement functions.
 *
 * When the limit switch is triggered, the motor should stop if the actuactor is not homing.
 * If the actuator is homing, the motor should back off a bit then set the home position and stop.
 *
 * MobaTools specific notes:
 * - setSpeedSteps() sets speed in steps/10seconds
 * - move() is non-blocking and uses acceleration/deceleration
 * - currentPosition() returns the current step position
 */
void SWLimit()
{
    if (homingState == HOMING_MOVING_TO_LIMIT)
    {
        // If the homing state is moving to the switch, call the backoff function
        HomingBackoff();
    }
    else
    {
        // Stop the motor
        stepper.stop();
        // Set the state to limit triggered
        homingState = LIMIT_TRIGGERED;
        // Update the UI
        lv_label_set_text(ui_HomingStatusLabel, "Limit trigger!");
        // Show the popup
        create_limit_trigger_popup();
    }
}

/**
 * ------------------
 * Setup fuction
 * ------------------
 * The setup function is called once when the program starts. It is used to initialize the program and prepare it for running.
 * Add initialization code here that should run only once at the start of the program.
 */
void setup()
{
    // Initialize preferences
    preferences.begin(PREF_NAMESPACE, false);
    // Load saved target height (if exists), otherwise use default
    targetHeight = preferences.getUInt(PREF_TARGET_HEIGHT, 600 * stepsPerMM);

    InitialiseInterface(); // Run the initial setup code from the template.

    // Set the initial value of the slider to the current speed of the motor.
    lv_slider_set_value(ui_StepperSpeedSlider, currentSpeed, LV_ANIM_OFF);
    // Also set the label to show the current speed in mm/sec.
    lv_label_set_text_fmt(ui_SpeedLabel, "Speed: %d mm/sec", currentSpeed / 10 / stepsPerMM);

    // Also set the current motor position so it starts at 0.
    stepper.setZero(100 * stepsPerMM); // Set the zero position to 10mm to avoid the limit switch at startup.
    lv_label_set_text_fmt(ui_CurrentPositionLabel, "Current Motor Position: %d mm", stepper.currentPosition() / stepsPerMM);

    // Also set the current target height to the default value.
    lv_label_set_text_fmt(ui_CurrentTargetHeightLabel, "Current Target Height: %d mm", targetHeight / stepsPerMM);

    // Also set the other target height label to the default value.
    lv_label_set_text_fmt(ui_TargetHeightLabel, "Target Height: \n%d mm", targetHeight / stepsPerMM);

    /**
     * Set up the stepper motor.
     * Attaches the step and direction pins to the stepper motor for initialisation.
     */
    stepper.attach(STEP_PIN, DIR_PIN);
    /**
     * Stepping speed of the motor in steps / 10sec and the ramp length in steps.
     * Returns the new ramp length that was set as a uint32_t value if it's needed for anything.
     *
     * As of version 2.5, it is allowed to set speed to 0. In this case, the motor will decelerate to a standstill, regardless of the set target position.
     * The previously set target position remains stored and is approached again as soon as the speed is set greater than 0 again.
     * The target position can also be changed during standstill. If the enable function is active, the stepper is switched off during standstill.
     */
    stepper.setSpeedSteps(currentSpeed, ACCELERATION);

    // Set GPIO to output to control the MOSFET
    pinMode(ONOFF_PIN, OUTPUT);
    // Enable the motor
    digitalWrite(ONOFF_PIN, HIGH);

    // Initially set the motor position to 0.
    stepper.setZero(0);

    // Start the homing sequence to set the home position.
    startHoming();

    // Serial.println("Setup done");
}

/**
 * ------------------
 * Main loop
 * ------------------
 * The main loop of the program. This function is called repeatedly by the Arduino framework.
 * Add logic here that should run continuously but be careful not to add blocking code that will slow down the rest of the program.
 */
void loop()
{
    // This method must be called in the loop frequently.
    // If it is called less frequently than the debounce time, the distinction between short and long pressing is inaccurate.
    myButtons.processButtons();

    // myButtons.pressed is true if the input button number was pressed. This event is set when the button was pressed and reset after the call of this method or if it is released.
    if (myButtons.pressed(limitSwitch))
    {
        SWLimit(); // Call the limit switch function when triggered
    }

    // Update the homing state if the backoff sequence is complete.
    if (homingState == HOMING_BACKOFF)
    {
        // If the homing state is backoff, and the motor is not moving, the backoff sequence is complete.
        if (stepper.moving() == 0)
        {
            // Set the homing state to complete and update the UI to show the homing sequence is done.
            homingState = HOMING_COMPLETE;
            lv_label_set_text(ui_HomingStatusLabel, "Homing complete!");
        }
    }

    // Update the current position label with the current position of the motor formatted as VALUE mm.
    lv_label_set_text_fmt(ui_PositionLabel, "Position: %d mm", stepper.currentPosition() / stepsPerMM);
    
    // Update the UI to show the new motor position in mm.
    lv_label_set_text_fmt(ui_CurrentPositionLabel, "Current Motor Position: %d mm", stepper.currentPosition() / stepsPerMM);

    lv_timer_handler(); /* let the GUI do its work */
}

/**
 * --------- Callbacks functions for the UI elements. ------------
 */

/**
 * Pressing the up button should start moving the motor up until it reaches the target distance.
 */
void UpButtonPressedAction(lv_event_t *e)
{
    // Set the speed again in case it was changed.
    stepper.setSpeedSteps(currentSpeed); //  steps / 10sec
    // Move the motor to the target distance.
    stepper.moveTo(targetHeight);
}

/**
 * Pressing the stop button should stop the motor from moving immediately.
 */
void StopButtonPressedAction(lv_event_t *e)
{
    // Stops the motor immediately with no ramp (emergency stop).
    stepper.stop();
}

/**
 * The down button should start moving the motor down until it reaches the 0 position or it reaches the limit switch.
 * @param e The event that triggered the callback, in this case, the down button press event. Could be used to get the button object if needed.
 */
void DownButtonPressedAction(lv_event_t *e)
{
    // Set the speed again in case it was changed.
    stepper.setSpeedSteps(currentSpeed); //  steps / 10sec
    // Move the motor to the 0 position.
    stepper.moveTo(0);
}

/**
 * Callback function for the slider that changes the speed of the stepper motor. Should read the value of the slider and set the speed of the stepper motor accordingly.
 * @param e The event that triggered the callback, in this case, the slider value change event. Use this to get the value of the slider.
 */
void StepperSpeedChangeAction(lv_event_t *e)
{
    // First, get the slider object that triggered the event.
    lv_obj_t *slider = lv_event_get_target(e);
    // Then get the value of the slider and set the speed of the stepper motor accordingly.
    currentSpeed = lv_slider_get_value(slider);
    // Set the speed of the stepper motor to the new value.
    stepper.setSpeedSteps(currentSpeed);
    // Convert the speed to mm/sec for the UI. The current speed is in steps/10sec so divide by 10 to get steps/sec then divide by stepsPerMM to get mm/sec.
    uint32_t mmSpeed = currentSpeed / 10 / stepsPerMM;
    // Finally, update the UI to show the new speed as VALUE mm/sec.
    lv_label_set_text_fmt(ui_SpeedLabel, "Speed: %d mm/sec", mmSpeed);
}

/**
 * Homing Sequence Initiator
 * This function is called when the homing button is pressed.
 * It initializes the homing sequence and configures the motor for the homing operation.
 * Callback function to start the homing sequence. Should set the motor to move towards the limit switch at a slow speed then set the 0 position.
 */
void HomingButtonPressedAction(lv_event_t *e)
{
    // Only start homing if not already homing.
    if (homingState != HOMING_MOVING_TO_LIMIT && homingState != HOMING_BACKOFF)
    {
        // Call the homing function to start the homing sequence.
        startHoming();
    }
}

/**
 * Callback function for the Jog Up button. Should move the stepper motor up a small amount unless it is already at the upper limit.
 */
void JogUpButtonPressedAction(lv_event_t *e)
{
    // If we're not moving, use current position as reference
    if (!stepper.moving())
    {
        jogTargetPosition = stepper.currentPosition();
    }

    // Add the jog distance to our target
    jogTargetPosition += jogDistance;

    // Move to the new target position
    stepper.moveTo(jogTargetPosition);
}

/**
 * Callback function for the Jog Down button. Should move the stepper motor down a small amount unless it is already at the lower limit.
 */
void JogDownButtonPressedAction(lv_event_t *e)
{
    // If we're not moving, use current position as reference
    if (!stepper.moving())
    {
        jogTargetPosition = stepper.currentPosition();
    }

    // Subtract the jog distance from our target, ensure we don't go below 0
    jogTargetPosition = max(jogTargetPosition - jogDistance, 0);

    // Move to the new target position
    stepper.moveTo(jogTargetPosition);
}

/**
 * Callback function for the Set Distance button. Should set the current position as the new travel distance.
 */
void SetHeightButtonPressedAction(lv_event_t *e)
{
    // Set the current position as the new travel distance.
    targetHeight = stepper.currentPosition();
    // Save the new target height
    preferences.putUInt(PREF_TARGET_HEIGHT, targetHeight);
    // Convert the target height to mm for the UI. The target height is in steps so multiply by stepsPerMM to get mm.
    uint32_t mmHeight = targetHeight / stepsPerMM;
    // Update the UI to show the new target distance.
    lv_label_set_text_fmt(ui_CurrentTargetHeightLabel, "Current Target Height: %d mm", mmHeight);
    // Update the other target height label
    lv_label_set_text_fmt(ui_TargetHeightLabel, "Target Height: \n%d mm", mmHeight);
}

/**
 * Callback function for the power on button. Should turn on the stepper motor.
 */
void StepperPowerOnAction(lv_event_t *e)
{
    digitalWrite(ONOFF_PIN, HIGH);
}

/**
 * Callback function for the power off button. Should turn off the stepper motor.
 */
void StepperPowerOffAction(lv_event_t *e)
{
    digitalWrite(ONOFF_PIN, LOW);
}

/**
 * Callback function for the Jog Distance Roller. Sets the travel distance per jog.
 * Should also update the other UI elements to reflect the new travel distance.
 * @param e The event that triggered the callback, in this case, the jog distance roller change event. Could be used to get the roller object or value if needed.
 */
void JogDistanceRollerChangeAction(lv_event_t *e)
{
    // Get the selected value from the roller and set it as the new jog distance.
    lv_obj_t *roller = lv_event_get_target(e);
    // Initialise a char buffer to store the selected value.
    char buf[32];
    // Get the selected value from the roller and convert it to an integer.
    lv_roller_get_selected_str(roller, buf, sizeof(buf));
    // Set the job distance to the selected value.
    jogDistance = atoi(buf) * stepsPerMM;
}
