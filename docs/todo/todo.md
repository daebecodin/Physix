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

- [ ] Add a duration enum with `Day`, `Week`, `Month`, and `Year`, plus a count for runs such as 200 years. Use fixed simulation units of 1, 7, 30, and 365.25 days.
- [ ] Convert years to the nearest whole step with `std::llround(years * 365.25 / dt)`, where `dt` is in days per step. For 200 years at `dt = 0.1`, pass `730'500` as the `steps` argument to `record_position()`.
- [ ] Add a save cadence enum with `Daily`, `Weekly`, `Monthly`, `Yearly`, and `Automatic`. Convert the chosen cadence to `save_every` using `dt`. Always save the initial and final states.
- [ ] Default to `Automatic` for overview plots and target about 2,000 saved points, including the initial and final states. For a 200-year run that gives roughly one sample every 36.5 days. Use `Weekly` for more detail on a Sun–Earth orbit and choose a finer cadence for shorter-period orbits.
