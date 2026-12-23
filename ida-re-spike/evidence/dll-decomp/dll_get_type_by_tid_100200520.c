// requested: get_type_by_tid
// resolved: get_type_by_tid @ 100200520


undefined1 get_type_by_tid(undefined8 param_1,ulonglong param_2)

{
  undefined8 uVar1;
  char cVar2;
  int iVar3;
  longlong lVar4;
  undefined8 *puVar5;
  ulonglong uStack_18;
  ulonglong uStack_10;
  
                    /* 0x200520  825  get_type_by_tid */
  puVar5 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  clear_tinfo_t(param_1);
  uStack_18 = 0;
  uStack_10 = 0;
  FUN_1001da150(*puVar5,0x1a,&uStack_18,0x10);
  if ((uStack_18 <= param_2) && (param_2 < uStack_10)) {
    iVar3 = FUN_1001f8a40(puVar5,param_2,1,param_1);
    if (iVar3 == 0) {
      cVar2 = FUN_100252cd0(puVar5,param_1,param_2);
      if (cVar2 == '\0') {
        return 0;
      }
    }
    return 1;
  }
  puVar5 = (undefined8 *)get_func(param_2);
  uVar1 = *(undefined8 *)(lRam0000000101fddb40 + 0x668);
  if (puVar5 != (undefined8 *)0x0) {
    lVar4 = FUN_10006ac40(uVar1,*puVar5);
    if (lVar4 != -1) {
      cVar2 = FUN_1000cd580(uVar1,param_1,lVar4);
      if (cVar2 != '\0') {
        return 1;
      }
    }
  }
  return 0;
}

