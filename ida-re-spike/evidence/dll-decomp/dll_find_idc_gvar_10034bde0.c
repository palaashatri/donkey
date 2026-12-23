// requested: find_idc_gvar
// resolved: find_idc_gvar @ 10034bde0


undefined8 * find_idc_gvar(longlong param_1)

{
  undefined8 uVar1;
  int iVar2;
  undefined8 *puVar3;
  longlong lVar4;
  undefined *puVar5;
  undefined8 *puVar6;
  
                    /* 0x34bde0  452  find_idc_gvar */
  lVar4 = FUN_10034a670();
  uVar1 = uRam0000000101fe5a88;
  if (param_1 == 0) {
    puVar3 = (undefined8 *)0x0;
  }
  else {
    qmutex_lock(uRam0000000101fe5a88);
    puVar3 = *(undefined8 **)(lVar4 + 0x58);
    puVar6 = puVar3 + *(longlong *)(lVar4 + 0x60) * 7;
    for (; puVar3 != puVar6; puVar3 = puVar3 + 7) {
      puVar5 = &UNK_10198c24b;
      if (puVar3[1] != 0) {
        puVar5 = (undefined *)*puVar3;
      }
      iVar2 = func_0x0001015f0e32(puVar5,param_1);
      if (iVar2 == 0) {
        puVar3 = puVar3 + 3;
        goto code_r0x00010034a0f4;
      }
    }
    puVar3 = (undefined8 *)0x0;
code_r0x00010034a0f4:
    qmutex_unlock(uVar1);
  }
  return puVar3;
}

