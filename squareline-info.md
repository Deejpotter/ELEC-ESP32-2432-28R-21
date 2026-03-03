# Working with Squareline Studio Generated Code

## Understanding Generated Objects and Functions

### Screen Objects

Each screen defined in Squareline is accessible through a global object:

```cpp
extern lv_obj_t * ui_MainMenu;              // Main menu screen
extern lv_obj_t * ui_TemperatureSensorScreen; // Temperature sensor screen
```

### Widget Objects

All widgets created in Squareline are accessible as global objects:

```cpp
extern lv_obj_t * ui_TemperatureLabel;  // Temperature display label
extern lv_obj_t * ui_Title;             // Title label
extern lv_obj_t * ui_KY015Button;       // Button widget
```

## Working with Events

1. Events are defined in Squareline Studio UI editor
2. Implementation goes in `ui_events.cpp` (not .h)

Example of implementing a button click event:

```cpp
// In ui_events.cpp

// Find the function signature that was generated for the event.
void ui_event_KY015Button(lv_event_t * e) {

  // Get the event code from the event object. 
  // This tells us what event occurred (e.g. clicked, released, etc.)
  lv_event_code_t event_code = lv_event_get_code(e);

  // Get the target object that triggered the event.
  // This can be used to identify which object triggered the event.
  // Useful if you want to update the object that triggered the event.
  lv_obj_t * target = lv_event_get_target(e);

  // Check the event code and do different things based on the event.
  if(event_code == LV_EVENT_CLICKED) {
    
      // Your button click handling code here
      // For example, navigate to temperature screen:
      lv_scr_load_anim(ui_TemperatureSensorScreen, LV_SCR_LOAD_ANIM_FADE_ON, 200, 0, false);
  }
}
```

## Main Program Structure

Add custom initialization code in `setup()` after this line:

```cpp

void setup() {

  /*
  * Add any custom initialization code here.
  */

}
```

And add custom logic in `loop()` after this line:

```cpp

void loop() {

  /*
  * Add any custom loop code here.
  */

}
```

## Common Operations

### Updating Label Text

```cpp
// Update a label's text
lv_label_set_text(ui_TemperatureLabel, "25.5°C");
```

### Switching Screens

```cpp
// Simple switch
lv_scr_load(ui_TemperatureSensorScreen);

// With animation
lv_scr_load_anim(ui_TemperatureSensorScreen, LV_SCR_LOAD_ANIM_FADE_ON, 200, 0, false);
```

### Getting Current Screen

```cpp
lv_obj_t * current_screen = lv_scr_act();
if(current_screen == ui_TemperatureSensorScreen) {
  // We're on the temperature screen
}
```

### Working with Buttons

```cpp
// Check if a button is pressed
bool is_pressed = lv_obj_has_state(ui_KY015Button, LV_STATE_PRESSED);

// Enable/disable a button
lv_obj_add_state(ui_KY015Button, LV_STATE_DISABLED);    // Disable
lv_obj_clear_state(ui_KY015Button, LV_STATE_DISABLED);  // Enable
```

## Best Practices

1. **Event Handling**

- Always implement events in `ui_events.cpp`
- Keep event handlers short and focused
- Use switch statements for multiple event codes

1. **Main Loop**

- Always call `lv_timer_handler()` in your main loop
- Don't block the main loop for too long
- Use non-blocking approaches for sensors/operations

1. **UI Updates**

- Update UI elements only when necessary
- Check if screen is active before updating
- Use LVGL's built-in animations for smooth transitions

1. **Memory Management**

- LVGL objects are managed by the library
- Don't manually delete UI objects created by Squareline
- Be careful with dynamic text allocation

## Important Notes

- Don't modify the generated UI files directly
- All custom logic should go in `main.cpp` or separate files
- Always implement events in `ui_events.cpp`
- Keep the main loop running smoothly for responsive UI
