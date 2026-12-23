// requested: round_down_power2
// resolved: round_down_power2 @ 1003b7b70


int round_down_power2(uint param_1)

{
                    /* 0x3b7b70  1579  round_down_power2 */
  param_1 = param_1 >> 1 | param_1;
  param_1 = param_1 >> 2 | param_1;
  param_1 = param_1 >> 4 | param_1;
  param_1 = param_1 >> 8 | param_1;
  param_1 = param_1 >> 0x10 | param_1;
  return param_1 - (param_1 >> 1);
}

