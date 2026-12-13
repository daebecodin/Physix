#### simulation out put
```
----------------------------------------------------------
Simulation Info:
num_particles: 9
G: 0.00029591220828411956
tf: 73048.0 days (Actual tf = dt * num_steps = 73048.0 days)
dt: 1.0 days
Num_steps: 73048

Output interval: 36.524 days
Estimated solution size: 2001
----------------------------------------------------------
Current time: 73012.00 days
Done! Runtime: 1.1 seconds, Solution size: 2000
```

#### Simulation duration and saved points

- [ ] Pass a `RecordParam` struct to `record_position()`.
- [ ] Add a `Timestep` enum for common choices such as `TenthDay` and `Day`. Convert the preset explicitly to `dt` in days per step (0.1 or 1.0).
- [ ] Add a `DurationUnit` enum with `Day`, `Week`, `Month`, and `Year`. Use `duration_in_days(count, unit)` to convert a run duration to days using fixed lengths of 1, 7, 30, and 365.25 days.
- [ ] Calculate the nearest whole step count with `std::llround(duration_in_days(count, unit) / dt)`. Use the same `dt` for the calculation and the `record_position()` call. A 200-year run at `dt = 0.1` takes `730'500` steps.
- [ ] Add a save cadence enum with `Daily`, `Weekly`, `Monthly`, `Yearly`, and `Automatic`. Convert the chosen cadence to `save_every` using `dt`. Always save the initial and final states.
- [ ] Default to `Automatic` for overview plots and target about 2,000 saved points, including the initial and final states. For a 200-year run that gives roughly one sample every 36.5 days. Use `Weekly` for more detail on a Sun–Earth orbit and choose a finer cadence for shorter-period orbits.

#### Plot labels

- [ ] Pass an `AxisLabels` enum through the plot options to select the XYZ labels.
