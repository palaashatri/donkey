// requested: hexplace_t__deserialize
// resolved: hexplace_t__deserialize @ 10011df60


undefined8 hexplace_t__deserialize(longlong param_1,ulonglong *param_2,ulonglong param_3)

{
  char cVar1;
  uint uVar2;
  ulonglong uVar3;
  undefined8 uVar4;
  ulonglong uStack_18;
  ulonglong uStack_10;
  
                    /* 0x11df60  874  hexplace_t__deserialize */
  cVar1 = idaplace_t__deserialize();
  if ((cVar1 == '\0') || (uStack_18 = *param_2, param_3 <= uStack_18)) {
    return 0;
  }
  uStack_10 = param_3;
  cVar1 = func_0x0001003b6bc0();
  if (cVar1 == '\0') {
    uVar4 = unpack_dq(&uStack_18,uStack_10);
    *(undefined8 *)(param_1 + 0x18) = uVar4;
    *param_2 = uStack_18;
    return 1;
  }
  uVar2 = unpack_dd();
  uVar3 = (ulonglong)uVar2;
  if (uVar2 == 0xffffffff) {
    uVar3 = 0xffffffffffffffff;
  }
  *(ulonglong *)(param_1 + 0x18) = uVar3;
  *param_2 = uStack_18;
  return 1;
}

