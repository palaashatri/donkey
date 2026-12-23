// requested: get_tinfo_size
// resolved: get_tinfo_size @ 1000e1ea0


undefined8 get_tinfo_size(int *param_1,ulonglong param_2,undefined4 param_3)

{
  undefined8 uVar1;
  longlong *plVar2;
  byte bVar3;
  char cVar4;
  int iVar5;
  ulonglong *puVar6;
  undefined8 uVar7;
  
                    /* 0xe1ea0  822  get_tinfo_size */
  plVar2 = *(longlong **)(lRam0000000101fddb40 + 0x668);
  uVar1 = *(undefined8 *)(*plVar2 + 0x700);
  if (0xff < param_2) {
    puVar6 = (ulonglong *)FUN_1000d2390(uVar1,param_2);
    if ((*(byte *)((longlong)puVar6 + 0x44) & 0x70) == 0x70) {
      if (*puVar6 < 0x100) goto code_r0x0001000d335b;
      puVar6 = (ulonglong *)FUN_1000d2390(uVar1);
    }
    if (puVar6 != (ulonglong *)0x0) {
      uVar7 = FUN_1000d21f0(puVar6,*plVar2,param_1,param_3,(char)param_2);
      FUN_1000df720(uVar1,param_2);
      return uVar7;
    }
  }
code_r0x0001000d335b:
  uVar7 = FUN_10018fec0(param_2 & 0xff);
  if ((int)uVar7 < 1) {
    uVar7 = 0xffffffffffffffff;
  }
  else if (param_1 != (int *)0x0) {
    bVar3 = getinf(0x39);
    if ((((bVar3 & 0xf) != 6) && (cVar4 = getinf(0x43), -1 < cVar4)) &&
       (iVar5 = FUN_1000d2960(uVar1,param_2), iVar5 != 0)) {
      *param_1 = 1 << ((char)iVar5 - 1U & 0x1f);
      return uVar7;
    }
    iVar5 = FUN_1000c9040(param_2 & 0xff,uVar7,param_3);
    *param_1 = iVar5;
  }
  return uVar7;
}

