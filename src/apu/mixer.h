#pragma once

// Combines the outputs of the 5 channels into one level between 0 and 1.
//
// The chip does not simply add them. The louder it already is, the less another
// channel adds, because they share a circuit. The two pulse channels have a
// circuit of their own.
float mix(int pulse1, int pulse2, int triangle, int noise, int dmc);
