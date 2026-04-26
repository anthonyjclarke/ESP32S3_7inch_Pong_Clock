# Re-platform Plan

## Initial Release

1. Create a new project folder named `ESP32S3_7inch_Pong_Clock`.
2. Use the working 7-inch Retro Clock project as the hardware/platform baseline.
3. Bring across the Pong Clock application files and web UI.
4. Replace the old 3.16-inch display, backlight, and button layer with:
   - ST7262 800x480 RGB display
   - CH422G LCD reset/backlight control
   - GT911 touch input
5. Preserve the current 80x32 Pong Clock layout as an 800x320 sprite centered on 800x480.
6. Build with PlatformIO.

## Follow-up Releases

- Use the extra 160 vertical pixels for status, date, weather, or mode controls.
- Add touch zones for mode selection and settings.
- Add a 7-inch-specific web preview size if needed.
- Review whether brightness should remain digital on/off or use a hardware-supported dimming strategy.

## Non-goals for Initial Release

- Redesigning the clock layout for 800x480.
- Changing clock modes or animations.
- Changing the NVS schema except where hardware requires it.
- Modifying either original source project.
