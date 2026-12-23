// requested: tiplace_t__deserialize
// resolved: tiplace_t__deserialize @ 100127220


undefined8 tiplace_t__deserialize(longlong param_1,ulonglong *param_2,ulonglong param_3)

{
  undefined4 uVar1;
  undefined8 uVar2;
  ulonglong uStack_18;
  ulonglong uStack_10;
  
                    /* 0x127220  1785  tiplace_t__deserialize */
  if (*param_2 < param_3) {
    uVar1 = unpack_dd(param_2,param_3);
    *(undefined4 *)(param_1 + 8) = uVar1;
    uStack_18 = *param_2;
    uStack_10 = param_3;
    uVar1 = unpack_dd(&uStack_18,param_3);
    *(undefined4 *)(param_1 + 0x10) = uVar1;
    uVar2 = unpack_dq(&uStack_18,uStack_10);
    *(undefined8 *)(param_1 + 0x18) = uVar2;
    *param_2 = uStack_18;
    return 1;
  }
  return 0;
}

