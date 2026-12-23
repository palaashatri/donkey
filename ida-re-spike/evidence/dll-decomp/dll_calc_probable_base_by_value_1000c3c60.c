// requested: calc_probable_base_by_value
// resolved: calc_probable_base_by_value @ 1000c3c60


longlong calc_probable_base_by_value(undefined8 param_1,longlong param_2)

{
  longlong *plVar1;
  char cVar2;
  undefined8 uVar3;
  longlong lVar4;
  longlong lVar5;
  
                    /* 0xc3c60  140  calc_probable_base_by_value */
  plVar1 = *(longlong **)(lRam0000000101fddb40 + 0x668);
  if (param_2 != 0) {
    uVar3 = FUN_100107900(plVar1,param_1,*(undefined4 *)(*plVar1 + 0x3d4),0);
    lVar4 = func_0x00010017a590(plVar1,uVar3);
    if ((lVar4 != -1) && (lVar4 = FUN_100081160(plVar1,lVar4), lVar4 != 0)) {
      lVar5 = get_segm_base(lVar4);
      uVar3 = func_0x000100083580(plVar1,lVar4,lVar5 + param_2);
      cVar2 = FUN_100070980(plVar1,uVar3);
      if (cVar2 != '\0') {
        return lVar5;
      }
    }
    lVar4 = FUN_10013ab00(plVar1 + 0xa7,param_1);
    if ((lVar4 != 0) && (lVar5 = get_segm_base(lVar4), lVar5 != -1)) {
      uVar3 = func_0x000100083580(plVar1,lVar4,lVar5 + param_2);
      cVar2 = FUN_100070980(plVar1,uVar3);
      lVar4 = -1;
      if (cVar2 != '\0') {
        lVar4 = lVar5;
      }
      return lVar4;
    }
  }
  return -1;
}

