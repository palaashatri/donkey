// requested: add_idc_gvar
// resolved: add_idc_gvar @ 10034b820


undefined8 * add_idc_gvar(longlong param_1)

{
  undefined8 uVar1;
  longlong lVar2;
  undefined8 *puVar3;
  undefined8 uVar4;
  ulonglong uVar5;
  
                    /* 0x34b820  19  add_idc_gvar */
  uVar1 = uRam0000000101fe5a88;
  qmutex_lock(uRam0000000101fe5a88);
  lVar2 = FUN_10034a670();
  if (param_1 == 0) {
    puVar3 = (undefined8 *)0x0;
  }
  else {
    puVar3 = (undefined8 *)FUN_10034a080(lVar2,param_1);
    if (puVar3 == (undefined8 *)0x0) {
      uVar5 = *(longlong *)(lVar2 + 0x60) + 1;
      if (*(ulonglong *)(lVar2 + 0x68) < uVar5) {
        uVar4 = qvector_reserve(lVar2 + 0x58,*(undefined8 *)(lVar2 + 0x58),uVar5,0x38);
        *(undefined8 *)(lVar2 + 0x58) = uVar4;
      }
      puVar3 = (undefined8 *)(*(longlong *)(lVar2 + 0x60) * 0x38 + *(longlong *)(lVar2 + 0x58));
      *puVar3 = 0;
      puVar3[1] = 0;
      puVar3[2] = 0;
      *(undefined1 *)(puVar3 + 3) = 2;
      puVar3[5] = 0;
      puVar3[6] = 0;
      puVar3[4] = 0;
      *(longlong *)(lVar2 + 0x60) = *(longlong *)(lVar2 + 0x60) + 1;
      lVar2 = func_0x0001015f0e20(param_1);
      if (lVar2 == 0) {
        puVar3[1] = 0;
      }
      else {
        FUN_10002b4d0(puVar3,param_1,lVar2);
      }
      puVar3 = puVar3 + 3;
    }
  }
  qmutex_unlock(uVar1);
  return puVar3;
}

