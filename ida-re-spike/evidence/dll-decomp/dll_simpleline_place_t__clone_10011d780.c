// requested: simpleline_place_t__clone
// resolved: simpleline_place_t__clone @ 10011d780


void simpleline_place_t__clone(longlong param_1)

{
  undefined4 uVar1;
  undefined8 *puVar2;
  
                    /* 0x11d780  1719  simpleline_place_t__clone */
  puVar2 = (undefined8 *)qalloc_or_throw(0x18);
  if (puVar2 == (undefined8 *)0x0) {
    return;
  }
  *puVar2 = &UNK_10198f3d8;
  uVar1 = *(undefined4 *)(param_1 + 8);
  *puVar2 = &UNK_101999400;
  *(undefined4 *)(puVar2 + 1) = uVar1;
  *(undefined4 *)(puVar2 + 2) = *(undefined4 *)(param_1 + 0x10);
  return;
}

