// requested: idaplace_t__clone
// resolved: idaplace_t__clone @ 1000a54e0


void idaplace_t__clone(longlong param_1)

{
  undefined4 uVar1;
  undefined8 *puVar2;
  
                    /* 0xa54e0  903  idaplace_t__clone */
  puVar2 = (undefined8 *)qalloc_or_throw(0x18);
  if (puVar2 == (undefined8 *)0x0) {
    return;
  }
  *puVar2 = &UNK_10198f3d8;
  uVar1 = *(undefined4 *)(param_1 + 8);
  *puVar2 = &UNK_10198f488;
  *(undefined4 *)(puVar2 + 1) = uVar1;
  puVar2[2] = *(undefined8 *)(param_1 + 0x10);
  return;
}

