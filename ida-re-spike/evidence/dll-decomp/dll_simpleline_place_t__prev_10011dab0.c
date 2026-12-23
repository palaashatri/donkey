// requested: simpleline_place_t__prev
// resolved: simpleline_place_t__prev @ 10011dab0


undefined8 simpleline_place_t__prev(longlong param_1)

{
  int iVar1;
  
                    /* 0x11dab0  1733  simpleline_place_t__prev */
  if (*(int *)(param_1 + 0x10) == 0) {
    return 0;
  }
  iVar1 = *(int *)(param_1 + 0x10) + -1;
  *(int *)(param_1 + 0x10) = iVar1;
  return CONCAT71((uint7)(uint3)((uint)iVar1 >> 8),1);
}

