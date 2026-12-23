// requested: try_to_add_libfunc
// resolved: try_to_add_libfunc @ 100229de0


undefined8 try_to_add_libfunc(ulonglong param_1)

{
  longlong *plVar1;
  longlong *plVar2;
  char cVar3;
  uint uVar4;
  ulonglong uVar5;
  ulonglong *puVar6;
  undefined8 *puVar7;
  undefined8 uVar8;
  undefined *puVar9;
  undefined8 uStack_28;
  undefined8 *puStack_20;
  undefined1 auStack_18 [16];
  
                    /* 0x229de0  1806  try_to_add_libfunc */
  plVar2 = *(longlong **)(lRam0000000101fddb40 + 0x668);
  plVar1 = *(longlong **)(*plVar2 + 0x6d0);
  if (*plVar1 == 0) {
    if ((debug & 4) != 0) {
      FUN_10004bc80(&UNK_1019ae0e8);
    }
    FUN_1000ee2f0(plVar2,0,0xffffffffffffffff,0x3c);
    return 1;
  }
  cVar3 = FUN_100070960();
  if (cVar3 == '\0') {
    if ((debug & 4) != 0) {
      FUN_10004bc80(&UNK_1019ae110,param_1);
    }
    uVar5 = FUN_1001da070(*plVar2,0x14);
    if (param_1 < uVar5) {
      uVar8 = find_byte(param_1 + 1,uVar5 - (param_1 + 1),0,4);
    }
    else {
      uVar8 = 0xffffffffffffffff;
    }
    FUN_1000ee2f0(plVar2,param_1,uVar8,0x3c);
    return 1;
  }
  puVar6 = (ulonglong *)FUN_10013ab00(plVar2 + 0xa7,param_1);
  if (puVar6 == (ulonglong *)0x0) {
    uVar5 = param_1;
  }
  else {
    if ((((char)puVar6[0x17] == '\x02') || ((char)puVar6[0x17] == '\0')) &&
       ((*(byte *)((longlong)puVar6 + 0x2c) & 0x18) != 8)) {
      puVar6 = (ulonglong *)FUN_10013ab00(plVar2 + 0xb1,param_1);
      if ((puVar6 == (ulonglong *)0x0) ||
         ((*puVar6 == param_1 &&
          (((puVar6[2] & 4) == 0 ||
           (uVar4 = FUN_10006d8f0(plVar2,param_1,4), (uVar4 & 0xc000) != 0x4000)))))) {
        uVar4 = FUN_10006d8f0(plVar2,param_1,4);
        if ((uVar4 & 0x600) != 0x200) {
          uVar8 = FUN_100226020(plVar2,*plVar1,param_1,0);
          return uVar8;
        }
        if ((debug & 4) != 0) {
          FUN_10004bc80(&UNK_1019ae190,param_1);
        }
        uVar8 = FUN_100073bc0(plVar2,param_1);
        FUN_1000ee2f0(plVar2,param_1,uVar8,0x3c);
        return 1;
      }
      if ((debug & 4) != 0) {
        puVar9 = &UNK_10198f3cf;
        if ((puVar6[2] & 4) != 0) {
          puVar9 = &UNK_1019ae164;
        }
        FUN_10004bc80(&UNK_1019ae170,param_1,puVar9,*puVar6,puVar6[1]);
      }
      FUN_1000ee2f0(plVar2,*puVar6,puVar6[1],0x3c);
      return 1;
    }
    uVar5 = *puVar6;
  }
  puVar7 = (undefined8 *)FUN_10013b240(plVar2 + 0xa7,param_1);
  if (puVar7 == (undefined8 *)0x0) {
    uVar8 = 0xffffffffffffffff;
  }
  else {
    uVar8 = *puVar7;
  }
  if ((debug & 4) != 0) {
    FUN_10004bc80(&UNK_1019ae138,param_1,uVar5,uVar8);
  }
  FUN_1000ee2f0(plVar2,param_1,uVar8,0x3c);
  if (puVar7 == (undefined8 *)0x0) {
    uStack_28 = 1;
    puStack_20 = puVar7;
    FUN_1003aea00(auStack_18,&uStack_28,8);
    mark_builtin_widgets(&uStack_28,1);
  }
  return 1;
}

