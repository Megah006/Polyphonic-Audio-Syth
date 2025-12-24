This project implements a polyphonic embedded audio synthesizer on a microcontroller, designed to generate real-time digital audio while responding to live user input. The system produces audio samples at a fixed rate using a timer-driven interrupt architecture and outputs sound through an external DAC over SPI.

User input is provided through a matrix of keys, allowing multiple notes to be played simultaneously. Each active note is tracked independently, enabling polyphonic playback with per-note frequency control and amplitude scaling. The firmware prioritizes deterministic timing and low-overhead computation to ensure stable audio output without glitches or artifacts.

The firmware and system behavior are functionally complete. However, the breadboard/hardware wiring diagram has not yet been finalized. The wiring diagram, full documentation, and a block diagram will be uploaded soon.
