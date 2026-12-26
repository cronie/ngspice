# ngspice, with performance fixes

A fork of [ngspice](https://ngspice.sourceforge.io/), the open-source SPICE circuit simulator, maintained by [ASIC Inventor](https://asicinventor.com).

ASIC Inventor is an end-to-end platform for ASIC design, currently in development. It runs its circuit simulations on this build.

## What is different

The `asicinventor-46` branch is ngspice 46 plus a few fixes:

- Large model libraries and netlists load faster, for example the SkyWater sky130 PDK.
- The operating point of large circuits with many initial conditions (`.ic`, `.nodeset`) is found faster.
- Less overhead per time point in long transient simulations, also with Verilog-A (OSDI) models and Verilog co-simulation.
- `.measure` works for a run that writes its results to a rawfile (`run <rawfile>`): a long run with many saved vectors then needs memory only for the vectors it measures. Fixes for such rawfiles after `resume` and in ac analyses, and `write` no longer copies the data.
- A switch for the nominal run of a Monte Carlo analysis (`set mc_nominal`).
- A switch that skips the model bins no transistor selects (`set drop_unused_bins`), for netlists with thousands of transistors.

Without the two switches, simulation results are the same as with ngspice 46. The commit log describes each fix and what was measured.

## Building

As upstream: run `./autogen.sh`, then follow `INSTALL`.

## Upstream

`master` follows ngspice's own repository on SourceForge. Please report bugs in ngspice itself to the ngspice project.

## License

Unchanged from ngspice: see `COPYING`.
