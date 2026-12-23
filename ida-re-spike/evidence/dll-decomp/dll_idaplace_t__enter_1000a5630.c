// requested: idaplace_t__enter
// resolved: idaplace_t__enter @ 1000a5630


longlong idaplace_t__enter(longlong *param_1,uint *param_2)

{
  undefined8 *puVar1;
  char cVar2;
  undefined8 uVar3;
  longlong *plVar4;
  ulonglong uVar5;
  longlong lVar6;
  longlong lVar7;
  
                    /* 0xa5630  909  idaplace_t__enter */
  puVar1 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  uVar3 = (**(code **)(*param_1 + 0x80))();
  lVar7 = -1;
  plVar4 = (longlong *)FUN_10013ab00(puVar1 + 0xa7,uVar3);
  if (plVar4 != (longlong *)0x0) {
    cVar2 = getinf(0x2d);
    if ((-1 < cVar2) && ((*(ushort *)((longlong)plVar4 + 0x2c) & 4) != 0)) {
      *(ushort *)((longlong)plVar4 + 0x2c) = *(ushort *)((longlong)plVar4 + 0x2c) & 0xfffb;
      update_segm(plVar4);
      *param_2 = *param_2 | 1;
      lVar7 = *plVar4;
    }
    uVar5 = FUN_1001da070(*puVar1,0x2d);
    if ((uVar5 & 0x40) == 0) {
      plVar4 = (longlong *)FUN_10013ab00(puVar1 + 0xb1,uVar3);
      if ((plVar4 != (longlong *)0x0) && ((*(byte *)(plVar4 + 2) & 0x40) != 0)) {
        FUN_100221bd0(puVar1,plVar4,1);
        *param_2 = *param_2 | 2;
        lVar7 = *plVar4;
      }
    }
  }
  plVar4 = (longlong *)func_0x00010006dca0(puVar1,uVar3);
  if ((plVar4 != (longlong *)0x0) && ((char)plVar4[5] == '\0')) {
    *(undefined1 *)(plVar4 + 5) = 1;
    func_0x000100079160(puVar1,plVar4);
    *param_2 = *param_2 | 4;
    lVar7 = *plVar4;
  }
  if (lVar7 == -1) {
    lVar6 = 0;
  }
  else {
    lVar6 = (**(code **)(*param_1 + 0x10))(param_1);
    *(longlong *)(lVar6 + 0x10) = lVar7;
    *(undefined4 *)(lVar6 + 8) = 0xffffffff;
  }
  return lVar6;
}

