// requested: set_idc_setattr
// resolved: set_idc_setattr @ 10034c070


undefined * set_idc_setattr(longlong param_1,longlong param_2)

{
  int iVar1;
  undefined8 *puVar2;
  undefined8 uVar3;
  int iVar4;
  longlong *plVar5;
  undefined *puVar6;
  
  uVar3 = uRam0000000101fe5a88;
                    /* 0x34c070  1643  set_idc_setattr */
  puVar6 = (undefined *)0x0;
  qmutex_lock(uRam0000000101fe5a88);
  plVar5 = (longlong *)FUN_10034a670();
  if (param_2 == 0) {
    iVar4 = -1;
  }
  else {
    iVar4 = FUN_100349af0(plVar5,param_2);
    if (iVar4 == 0x7fffffff) goto code_r0x00010034b351;
  }
  iVar1 = *(int *)(param_1 + 0x34);
  *(int *)(param_1 + 0x34) = iVar4;
  if (iVar1 < 0) {
    if ((iVar1 != -1) && ((ulonglong)(longlong)-iVar1 < uRam0000000101f6c2b0)) {
      puVar6 = *(undefined **)(lRam0000000101f6c2b8 + (longlong)-iVar1 * 0x28);
      goto code_r0x00010034b351;
    }
  }
  else if ((ulonglong)(longlong)iVar1 < (ulonglong)plVar5[1]) {
    puVar2 = *(undefined8 **)(*plVar5 + (longlong)iVar1 * 8);
    if (puVar2[1] == 0) {
      puVar6 = &UNK_10198c24b;
    }
    else {
      puVar6 = (undefined *)*puVar2;
    }
    goto code_r0x00010034b351;
  }
  puVar6 = &UNK_10198f3cf;
code_r0x00010034b351:
  qmutex_unlock(uVar3);
  return puVar6;
}

