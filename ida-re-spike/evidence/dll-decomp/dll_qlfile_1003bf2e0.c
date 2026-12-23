// requested: qlfile
// resolved: qlfile @ 1003bf2e0


undefined8 qlfile(int *param_1)

{
                    /* 0x3bf2e0  1384  qlfile */
  if ((param_1 == (int *)0x0) || (1 < *param_1)) {
    return 0;
  }
  return *(undefined8 *)(param_1 + 2);
}

