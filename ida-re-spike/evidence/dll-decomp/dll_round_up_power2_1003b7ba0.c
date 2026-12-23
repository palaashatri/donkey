// requested: round_up_power2
// resolved: round_up_power2 @ 1003b7ba0


int round_up_power2(int param_1)

{
  uint uVar1;
  
                    /* 0x3b7ba0  1580  round_up_power2 */
  uVar1 = param_1 - 1U >> 1 | param_1 - 1U;
  uVar1 = uVar1 >> 2 | uVar1;
  uVar1 = uVar1 >> 4 | uVar1;
  uVar1 = uVar1 >> 8 | uVar1;
  return (uVar1 >> 0x10 | uVar1) + 1;
}

