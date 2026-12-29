_This project is still in-progress. I am currently awaiting the delivery of the PCBs and the final firmware is still in development._

# Aruba 2920 Fan Spoof

A circuit and accompanying firmware to spoof the fan tachometer sense signal for the Aruba 2920 (tested on J9729A) chassis fans, allowing quieter Noctua fans to be swapped in. Files for the 3D-printed spacers used to fit the Noctua fans into the existing mounts are also included.

The circuit uses a microcontroller to sample each of the 3 PWM signals, and produce a corresponding tacho signal connected to an NPN transistor to mimic the open-collector behaviour of the real fans. The Aruba's firmware is smart enough to notice when a "fan" isn't obeying the PWM signal, and trigger a fault based off that, hence the need for a microcontroller, rather than just a simple timer-based tacho sense output.

The Noctua fans (Noctua NF-A4x20) are thinner than the stock fans, so 3D printed spacers were used to make them fit the existing fan mounts. They are powered permanently from the 12V supply on the fan header, with PWM and sense disconnected (as they run significantly slower than the stock fans).

While it is possible to leave the sense signal disconnected and ignore the resulting fault, it appears to cause the temperature measurement of the switch to freeze, and only be sampled when the switch is rebooted, which is undesirable.

A [PDF version](media/Aruba2920FanSpoof.pdf) of the schematic is included for easier viewing.

## Microcontroller and Program

The microcontroller (STM32G031K8) models an "ideal fan" (i.e responds instantly to throttle commands with no acceleration) which linearly maps the duty cycle to a speed of 150-14500RPM, which corresponds to a sense frequency of 5-483Hz.

TIM1, TIM2 and TIM3 are configured as PWM inputs, and used to calculate the "throttle" for each channel, which is then used to calculate the frequency of the sense signal, which is produced by TIM14, TIM16 and TIM17.

The STM32G031K8 was selected primarily due to its number of available timers and package size.

## Hardware Revisions

| Tag      | Status                                                            |
| -------- | ----------------------------------------------------------------- |
| hw/1.1.0 | Awaiting testing of 1.0.1 for further changes before finalising.  |
| hw/1.0.1 | Improved LDO and capacitor choice. Awaiting parts for assembly.  |
| hw/1.0.0 | Manufactured, but not assembled due to issues with the chosen parts. |

## Reverse Engineering

Testing used the stock AVC DB04028B12U (P279) fans on my switch, however it is known that the Delta Electronics FFB0412UHN-SP1G shipped on some switches.

### Tacho/Sense Signal

The sense signal produced by the stock fans is an open-collector output with a 50% duty cycle square wave of frequency (Fan RPM)/30. Testing showed that at full-speed (PWM disconnected, 12V supply, 100k pull-up on sense to 12V), the resulting frequency is ~474Hz.

<img src="media/stock_fan_scope.png" width="400">

The Aruba pulls the sense line up to 2.3V.

### PWM Signal

The PWM output from the Aruba is open-collector, and pulled-up by the stock fan to its input voltage (nominally 12V). The signal has a frequency of 25kHz, and the duty cycle appeared to be controlled by a PID targeting a specific RPM.

### Fan Header Pinout & Connector

<img src="media/header_pinout.png" width="400">

The fan header is a 2x9 Molex Milli-Grid connector. The part number for the fan-side connector is Molex 51110-1851, although Molex 51110-1850 is also compatible.

The colour scheme of the wires on the stock fans is:  
Yellow: +12V  
Black: Ground  
Blue: PWM  
Green: Sense

## Licensing

The schematic and PCB design are licensed under CERN-OHL-S, and the firmware is licensed under GPLv3. See LICENSE.md in their respective folders for the full license text.

## Resources

The following Reddit threads provided useful information:

- https://www.reddit.com/r/homelab/comments/1ho1zkr/hp_2920_j9729a_fan_replacement_issue_need_help/
- https://www.reddit.com/r/homelab/comments/s8mgux/aruba_292024g_poe_j9727a_fan_swap_to_reduce_noise/

## AI Usage

LLMs (primarily Claude Sonnet 5.5) were used only as search engines, and did not directly write any of the content in this repository.
