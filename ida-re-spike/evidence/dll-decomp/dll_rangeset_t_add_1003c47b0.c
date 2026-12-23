// requested: rangeset_t_add
// resolved: rangeset_t_add @ 1003c47b0


ulonglong rangeset_t_add(longlong param_1,ulonglong *param_2)

{
  char cVar1;
  byte bVar2;
  ulonglong in_RAX;
  longlong lStack_48;
  undefined8 uStack_40;
  undefined8 uStack_38;
  longlong lStack_30;
  longlong lStack_28;
  undefined8 uStack_20;
  int iStack_18;
  char cStack_14;
  
                    /* 0x3c47b0  1474  rangeset_t_add */
  if ((param_1 == 0) || (in_RAX = param_2[1], in_RAX <= *param_2)) {
    return in_RAX & 0xffffffffffffff00;
  }
  iStack_18 = *(int *)(param_1 + 0x20);
  lStack_30 = 0;
  lStack_28 = 0;
  uStack_20 = 0;
  if (iStack_18 != -1) {
    cVar1 = must_journal();
    cStack_14 = '\x01';
    if (cVar1 != '\0') goto code_r0x0001003c480b;
  }
  cStack_14 = '\0';
code_r0x0001003c480b:
  bVar2 = FUN_1003c3af0(param_1,param_2,&lStack_30);
  if (((bVar2 != 0) && (cStack_14 != '\0')) && (lStack_28 != 0)) {
    lStack_48 = 0;
    uStack_40 = 0;
    uStack_38 = 0;
    FUN_1003c4100(&lStack_30,&lStack_48);
    func_0x00010010e9f0(iStack_18,lStack_48,uStack_40);
    lStack_28 = 0;
    if (lStack_48 != 0) {
      uStack_40 = 0;
      qfree();
    }
  }
  if (lStack_30 != 0) {
    lStack_28 = 0;
    qfree();
  }
  return (ulonglong)bVar2;
}

