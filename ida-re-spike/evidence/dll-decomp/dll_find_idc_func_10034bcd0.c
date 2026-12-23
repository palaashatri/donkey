// requested: find_idc_func
// resolved: find_idc_func @ 10034bcd0


ulonglong find_idc_func(longlong param_1,longlong param_2,int param_3)

{
  undefined8 uVar1;
  int iVar2;
  ulonglong in_RAX;
  ulonglong uVar3;
  undefined8 uVar4;
  longlong lVar5;
  int iVar6;
  longlong lVar7;
  
                    /* 0x34bcd0  451  find_idc_func */
  uVar1 = uRam0000000101fe5a88;
  if (param_2 == 0) {
    uVar3 = in_RAX & 0xffffffffffffff00;
  }
  else {
    qmutex_lock(uRam0000000101fe5a88);
    uVar4 = func_0x0001015f0e20(param_2);
    iVar6 = 0;
    if (uRam0000000101f6c2b0 != 0) {
      lVar7 = 0;
      do {
        iVar2 = strncmp(param_2,*(undefined8 *)(lVar7 + lRam0000000101f6c2b8),uVar4);
        if ((iVar2 == 0) && (param_3 = param_3 + -1, param_3 < 0)) {
          if (param_1 != 0) {
            lVar7 = *(longlong *)(lRam0000000101f6c2b8 + (longlong)iVar6 * 0x28);
            if (lVar7 != 0) {
              lVar5 = func_0x0001015f0e20(lVar7);
              if (lVar5 != 0) {
                FUN_10002b4d0(param_1,lVar7,lVar5);
                uVar3 = 1;
                goto code_r0x00010034bd65;
              }
            }
            *(undefined8 *)(param_1 + 8) = 0;
          }
          uVar3 = 1;
          goto code_r0x00010034bd65;
        }
        iVar6 = iVar6 + 1;
        lVar7 = lVar7 + 0x28;
      } while ((ulonglong)(longlong)iVar6 < uRam0000000101f6c2b0);
    }
    uVar3 = 0;
code_r0x00010034bd65:
    qmutex_unlock(uVar1);
  }
  return uVar3;
}

