// requested: idaplace_t__makeplace
// resolved: idaplace_t__makeplace @ 1000a5a30


void idaplace_t__makeplace
               (undefined8 param_1,undefined8 param_2,undefined8 param_3,undefined4 param_4)

{
  undefined8 *puVar1;
  
                    /* 0xa5a30  914  idaplace_t__makeplace */
  puVar1 = (undefined8 *)qalloc_or_throw(0x18);
  if (puVar1 == (undefined8 *)0x0) {
    return;
  }
  *(undefined4 *)(puVar1 + 1) = param_4;
  *puVar1 = &UNK_10198f488;
  puVar1[2] = param_3;
  return;
}

