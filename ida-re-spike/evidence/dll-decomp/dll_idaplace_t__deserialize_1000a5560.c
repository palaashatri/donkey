// requested: idaplace_t__deserialize
// resolved: idaplace_t__deserialize @ 1000a5560


undefined8 idaplace_t__deserialize(longlong param_1,ulonglong *param_2,ulonglong param_3)

{
  longlong lVar1;
  char cVar2;
  undefined4 uVar3;
  uint uVar4;
  ulonglong uVar5;
  ulonglong uStack_18;
  ulonglong uStack_10;
  
                    /* 0xa5560  907  idaplace_t__deserialize */
  lVar1 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  if (*param_2 < param_3) {
    uVar3 = unpack_dd(param_2,param_3);
    *(undefined4 *)(param_1 + 8) = uVar3;
    uStack_18 = *param_2;
    if (uStack_18 < param_3) {
      lVar1 = *(longlong *)(lVar1 + 0x18);
      uStack_10 = param_3;
      cVar2 = func_0x0001003b6bc0();
      if (cVar2 == '\0') {
        uVar5 = unpack_dq(&uStack_18,uStack_10);
      }
      else {
        uVar4 = unpack_dd();
        uVar5 = (ulonglong)uVar4;
        if (uVar4 == 0xffffffff) {
          uVar5 = 0xffffffffffffffff;
        }
      }
      uVar5 = *(ulonglong *)(lVar1 + 0x10) & uVar5;
      if (uVar5 == *(ulonglong *)(lVar1 + 0x10)) {
        uVar5 = 0xffffffffffffffff;
      }
      *(ulonglong *)(param_1 + 0x10) = uVar5;
      *param_2 = uStack_18;
      return 1;
    }
  }
  return 0;
}

