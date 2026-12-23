// requested: tiplace_t__makeplace
// resolved: tiplace_t__makeplace @ 100127500


undefined8 *
tiplace_t__makeplace(undefined8 param_1,longlong *param_2,ulonglong param_3,undefined4 param_4)

{
  int iVar1;
  undefined8 *puVar2;
  ulonglong uVar3;
  
                    /* 0x127500  1792  tiplace_t__makeplace */
  uVar3 = param_3 >> 0xc;
  puVar2 = (undefined8 *)qalloc_or_throw(0x20);
  if (puVar2 == (undefined8 *)0x0) {
    return (undefined8 *)0x0;
  }
  if (param_2[2] == 0) {
    iVar1 = (**(code **)(*param_2 + 0x18))(param_2);
    if (uVar3 < (ulonglong)(longlong)iVar1) {
      iVar1 = (int)uVar3 + 1;
      goto code_r0x000100127568;
    }
  }
  else if (uVar3 < (ulonglong)param_2[2]) {
    iVar1 = *(int *)(param_2[1] + uVar3 * 4);
    goto code_r0x000100127568;
  }
  iVar1 = 0;
code_r0x000100127568:
  *puVar2 = &UNK_1019976c8;
  *(int *)(puVar2 + 2) = iVar1;
  puVar2[3] = (ulonglong)((uint)param_3 & 0xfff);
  *(undefined4 *)(puVar2 + 1) = param_4;
  return puVar2;
}

