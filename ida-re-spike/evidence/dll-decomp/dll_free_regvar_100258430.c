// requested: free_regvar
// resolved: free_regvar @ 100258430


void free_regvar(longlong param_1)

{
                    /* 0x258430  497  free_regvar */
  if (param_1 != 0) {
    func_0x0001003afc60(*(undefined8 *)(param_1 + 0x10));
    func_0x0001003afc60(*(undefined8 *)(param_1 + 0x18));
    func_0x0001003afc60(*(undefined8 *)(param_1 + 0x20));
    *(undefined8 *)(param_1 + 0x10) = 0;
    *(undefined8 *)(param_1 + 0x18) = 0;
    *(undefined8 *)(param_1 + 0x20) = 0;
  }
  return;
}

