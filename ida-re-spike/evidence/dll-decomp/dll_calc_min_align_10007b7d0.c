// requested: calc_min_align
// resolved: calc_min_align @ 10007b7d0


int calc_min_align(ulonglong param_1)

{
  int iVar1;
  
                    /* 0x7b7d0  136  calc_min_align */
  iVar1 = 0;
  for (; param_1 != 0; param_1 = param_1 >> 1) {
    iVar1 = iVar1 + 1;
  }
  return iVar1;
}

