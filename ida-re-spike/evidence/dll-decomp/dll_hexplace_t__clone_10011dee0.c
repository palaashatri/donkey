// requested: hexplace_t__clone
// resolved: hexplace_t__clone @ 10011dee0


void hexplace_t__clone(longlong param_1)

{
  undefined4 uVar1;
  undefined8 *puVar2;
  
                    /* 0x11dee0  870  hexplace_t__clone */
  puVar2 = (undefined8 *)qalloc_or_throw(0x20);
  if (puVar2 == (undefined8 *)0x0) {
    return;
  }
  *puVar2 = &UNK_10198f3d8;
  uVar1 = *(undefined4 *)(param_1 + 8);
  *puVar2 = &UNK_10198f488;
  *(undefined4 *)(puVar2 + 1) = uVar1;
  puVar2[2] = *(undefined8 *)(param_1 + 0x10);
  *puVar2 = &UNK_1019994c8;
  puVar2[3] = *(undefined8 *)(param_1 + 0x18);
  return;
}

