// requested: hexplace_t__makeplace
// resolved: hexplace_t__makeplace @ 10011f7a0


undefined8 *
hexplace_t__makeplace(undefined8 param_1,longlong *param_2,ulonglong param_3,undefined4 param_4)

{
  int iVar1;
  undefined8 *puVar2;
  
                    /* 0x11f7a0  882  hexplace_t__makeplace */
  puVar2 = (undefined8 *)qalloc_or_throw(0x20);
  if (puVar2 == (undefined8 *)0x0) {
    puVar2 = (undefined8 *)0x0;
  }
  else {
    *(undefined4 *)(puVar2 + 1) = 0;
    puVar2[2] = 0xffffffffffffffff;
    *puVar2 = &UNK_1019994c8;
    puVar2[3] = 0xffffffffffffffff;
  }
  puVar2[2] = param_3;
  iVar1 = (**(code **)(*param_2 + 0x40))(param_2);
  if (iVar1 == -1) {
    iVar1 = (**(code **)(*param_2 + 0x48))(param_2,param_3);
  }
  *(undefined4 *)(puVar2 + 1) = param_4;
  puVar2[3] = (longlong)-iVar1 & param_3;
  return puVar2;
}

