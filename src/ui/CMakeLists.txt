SET(SOURCES ui_comp_homingbutton.c
    ui_comp_opengearlogoimage.c
    ui_comp_settingsbutton.c
    ui_comp.c
    ui_MainScreen.c
    ui_SettingsScreen.c
    ui_SetHeightScreen.c
    ui_theme_manager.cpp
    ui_themes.cpp
    ui.c
    ui_comp_hook.c
    ui_helpers.c
    ui_events.cpp
    ui_img_brushed_metal_blue_320x240_png.c
    ui_img_makerstorewlogo_white_200x32_png.c
    ui_img_settingsicon_32x32_png.c
    ui_img_opengear_white_64x64_png.c
    ui_img_blackmetal_320x240_png.c
    ui_img_makerstorewlogo_white_162x32_png.c
    ui_img_opengear_white_32x32_png.c
    ui_img_settingsicon64x64_png.c
    ui_img_stepperbackgroundtexture_240x320_png.c
    ui_img_stepperbackgroundtexture_320x240_png.c)

add_library(ui ${SOURCES})
