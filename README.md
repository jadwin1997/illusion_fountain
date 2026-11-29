# Stroboscopic drip fountain

Arduino Nano sketch for an L298N-controlled DC pump and a WS2812B-compatible LED.
Assumes a **classic 5 V ATmega328P Nano**, one RGB pixel, and the Adafruit NeoPixel
library. Other Nano models or LED types may need changes. WS2812B-style LEDs often
share a protocol, but RGBW devices and clocked LEDs are not interchangeable.

## Wiring and power

| Nano | Connection |
| --- | --- |
| D3 | L298N ENA, with the ENA jumper removed |
| D4 | L298N IN1 |
| D5 | L298N IN2 |
| D10 | LED DIN through a 330–470 ohm series resistor |
| GND | Driver ground, LED ground, and supply ground |

- Connect the pump to OUT1/OUT2. Confirm its rated voltage/current and the driver's
  actual current/thermal limits before powering it. The L298N drops substantial
  voltage and can get hot; it may not suit a low-voltage or high-current pump.
- Power the pump from an appropriate external supply, **not the Nano's 5 V pin**.
- Power the LED from regulated 5 V, not the pump voltage. A separate 5 V supply
  with shared ground is appropriate; never connect competing 5 V supplies together.
  Do not assume the L298N module's 5 V pin is safe to connect to a USB-powered Nano;
  its behavior depends on the module and regulator jumper configuration.
- A 500–1000 µF capacitor across the LED supply near the LED is recommended.
  Check polarity. Change `LED_COUNT` for a strip/ring and size the supply accordingly
  (budget up to about 60 mA per RGB pixel at full white, depending on the device).
- The code holds one pump direction. Check pump polarity and avoid running it dry.
  Low PWM can stall or overheat a pump: use its specified operating limits.
- Keep electronics dry, protect mains-powered equipment appropriately, and provide
  a physical power disconnect. The serial stop is not an emergency-stop circuit.

## Upload

1. Install **Adafruit NeoPixel** using the Arduino IDE Library Manager.
2. Open `fountain/fountain.ino`.
3. Select Arduino Nano and the appropriate processor/bootloader and USB port.
4. Upload, then open Serial Monitor at **115200 baud**, with newline enabled.

The pump and LED start **off**. Opening Serial Monitor may reset a classic Nano.

## Controls

Send one command per line:

| Command | Meaning |
| --- | --- |
| `p 180` | Pump duty, 0–255; this is not a calibrated speed or flow rate |
| `f 30` | Flash frequency, 1–100 Hz; decimals such as `29.95` work |
| `w 1000` | Flash duration, 500–5000 microseconds |
| `b 64` | White LED brightness, 0–255 |
| `l 1` / `l 0` | Enable / disable strobe |
| `x` | Stop pump and strobe |
| `s` / `h` | Status / help |

Settings are not saved across resets. A short timing disturbance is possible when
changing settings or printing status. Timing uses `micros()` and wrap-safe
comparisons without `delay()`; this is a tuning prototype, not precision hardware
timing. Long LED strips take longer to transmit and can degrade strobe timing.

## Tuning the illusion

1. Arrange a nozzle above a basin with controlled return flow. Run the pump at a
   steady, safe duty and adjust flow/nozzle until individual drops form regularly.
   Do not pulse the pump once per drop: typical pumps cannot respond that quickly.
2. Darken the surroundings and place the LED close enough to illuminate the drops,
   aimed away from viewers' eyes. One pixel may be too dim, especially in daylight.
3. Enable the strobe with `l 1`. Start around `f 30`, then search for a frequency
   that makes the drops appear stationary. The correct frequency depends on the
   actual droplet rate; 30 Hz is only a starting point.
4. Near a stationary setting, adjust frequency in small steps (e.g. 0.05–0.2 Hz).
   Around a one-flash-per-drop lock, a slightly faster flash rate generally makes
   drops appear to rise; slightly slower makes them appear to fall slowly.
   Harmonic locks can produce several apparent sets of drops.
5. Reduce flash duration for sharper drops; increase brightness or add pixels if
   needed. Longer flashes brighten the scene but blur moving droplets.

**Important limitation:** pump speed alone does not guarantee evenly timed drops.
If the apparent drops wander or never freeze, improve nozzle/flow stability first.
A mechanically excited nozzle or driven diaphragm may be needed for a dependable
display. This sketch has no droplet sensor or closed-loop synchronization.

**Flashing-light warning:** this project can trigger photosensitive seizures.
Do not expose susceptible viewers or use it where unsuspecting people can see it.
