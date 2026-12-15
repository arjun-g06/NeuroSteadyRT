# NeuroSteadyRT

Software-only real-time tremor analysis and simulated adaptive motion compensation prototype targeting QNX SDP 8.0. No sensors, actuators or other physical hardware are required.

## Problem and approach
Parkinsonian tremor can interfere with voluntary movement. This educational prototype synthesizes a one-dimensional motion signal containing slow voluntary movement, a changing 5–6 Hz tremor and deterministic noise. It estimates the dominant frequency in a 3–8 Hz band and uses an adaptive sinusoidal least-mean-squares canceller to subtract the estimated disturbance. The corrected signal represents a virtual compensation output, not a physical actuator command.

## Architecture
```
Periodic producer (100 Hz)
  -> bounded FIFO (mutex + condition variable)
  -> consumer (spectral analysis + adaptive cancellation)
  -> corrected motion + timing metrics + CSV
```
Absolute monotonic-clock release times avoid accumulating relative sleep drift. The FIFO drops new samples on overflow; the filter resets after a sample gap. The spectral estimator uses a two-second Hann-windowed history, updated every half second. The first two seconds are a warm-up period. Default scheduling is used; hard real-time guarantees are not claimed.

## Build and run on QNX
With QNX SDP 8.0 configured and a suitable target available:
```
make
```
Transfer the resulting `neurosteady` executable to the QNX target using Momentics or your normal deployment method, then run in a writable directory:
```
./neurosteady 20
```
The optional argument is duration in seconds (1–600). Select the appropriate qcc target variant for your target architecture if necessary. The executable prints one status line per second and writes `neurosteady.csv`.

## Linux development test
```
make CC=gcc LDLIBS='-lm -pthread'
./neurosteady 15
```
Do not deploy a Linux-built executable to QNX. Clean and rebuild with qcc.

## Metrics
- Frequency estimate and band amplitude (arbitrary motion units).
- Release jitter: actual sampling timestamp minus scheduled release.
- Latency: scheduled release to completed filtering (excludes CSV output).
- Deadline miss: filtering completes after the next nominal release.
- RMS error reduction: comparison with known simulated voluntary motion after three seconds. This is not a clinical outcome.
- FIFO drops are reported separately from processed-sample deadline misses.

Open the CSV in a spreadsheet and plot time_s against raw, intended and corrected; plot frequency_hz separately to observe tracking of the change at 10 seconds.

## Validation and limitations
See `examples/linux_test.txt` for a real host-side run and `examples/linux_sample.csv` for its data. QNX target execution and target-specific timing have not yet been verified. This is a single-axis synthetic model, not a medical device, diagnostic tool, treatment or validated biomechanical controller. No patient data is used. Console and CSV I/O can affect scheduling; timing results are platform-dependent. The frequency scan is intentionally simple and may misidentify other periodic movements.

## Source layout
- `include/neuro.h`: data types and constants
- `src/sensor.c`: deterministic motion simulation
- `src/filter.c`: spectral estimator and adaptive canceller
- `src/main.c`: periodic threads, queue, logging and metrics
- `Makefile`: build configuration

## QNX 8.0 Validation Results

NeuroSteadyRT was successfully compiled using
QNX SDP 8.0 and executed on an x86_64 QNX
virtual machine through QNX Momentics IDE
on December 15, 2026.

| Performance Metric | Observed Result |
|---|---:|
| Simulation duration | 20 seconds |
| Sampling frequency | 100 Hz |
| Samples processed | 2000 |
| Dropped samples | 0 |
| Deadline misses | 0 |
| Mean latency | 1430.47 us |
| Maximum latency | 4657.39 us |
| Maximum release jitter | 4611.41 us |
| RMS error before compensation | 0.24438 |
| RMS error after compensation | 0.07751 |
| RMS error reduction | 68.28% |

The system successfully tracked a simulated
tremor frequency transition from 5 Hz to 6 Hz
while maintaining zero observed deadline
misses during the 20-second test.

These results demonstrate software-based
feasibility on QNX 8.0 using synthetic motion
signals. They do not establish clinical
efficacy or guaranteed worst-case real-time
performance.

For Momentics-generated Makefiles, add
`LIBS += -lm` to link the mathematical library.
