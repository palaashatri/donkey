// requested: free_regarg
// resolved: free_regarg @ 100309050


void free_regarg(longlong param_1)

{
                    /* 0x309050  496  free_regarg */
  if (param_1 != 0) {
    func_0x0001003afc60(*(undefined8 *)(param_1 + 8));
    func_0x0001003afc60(*(undefined8 *)(param_1 + 0x10));
    *(undefined8 *)(param_1 + 8) = 0;
    *(undefined8 *)(param_1 + 0x10) = 0;
  }
  return;
}

