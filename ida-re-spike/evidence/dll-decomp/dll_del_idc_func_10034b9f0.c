// requested: del_idc_func
// resolved: del_idc_func @ 10034b9f0


ulonglong del_idc_func(longlong param_1)

{
  undefined8 *puVar1;
  undefined8 uVar2;
  int iVar3;
  ulonglong in_RAX;
  ulonglong uVar4;
  longlong lVar5;
  ulonglong uVar6;
  undefined8 *puVar7;
  
                    /* 0x34b9f0  287  del_idc_func */
  uVar2 = uRam0000000101fe5a88;
  if (param_1 == 0) {
    uVar4 = in_RAX & 0xffffffffffffff00;
  }
  else {
    qmutex_lock(uRam0000000101fe5a88);
    lVar5 = FUN_10034a670();
    puVar1 = puRam0000000101f6c2b8;
    uVar4 = uRam0000000101f6c2b0;
    uVar6 = 0;
    if (uRam0000000101f6c2b0 != 0) {
      puVar7 = puRam0000000101f6c2b8;
      do {
        iVar3 = func_0x0001015f0e32(*puVar7,param_1);
        if (iVar3 == 0) {
          if (puVar7 != (undefined8 *)0x0) {
            uVar4 = ((longlong)puVar7 - (longlong)puVar1) / 0x28;
            if (*(ulonglong *)(lVar5 + 0x30) <= uVar4) {
              puVar1[uVar4 * 5 + 1] = 0;
              uVar4 = 1;
              goto code_r0x00010034ba6e;
            }
          }
          break;
        }
        uVar6 = uVar6 + 1;
        puVar7 = puVar7 + 5;
      } while (uVar6 < uVar4);
    }
    uVar4 = 0;
code_r0x00010034ba6e:
    qmutex_unlock(uVar2);
  }
  return uVar4;
}

