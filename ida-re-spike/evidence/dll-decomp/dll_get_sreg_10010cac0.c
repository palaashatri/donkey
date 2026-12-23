// requested: get_sreg
// resolved: get_sreg @ 10010cac0


ulonglong get_sreg(ulonglong param_1,int param_2)

{
  longlong *plVar1;
  longlong *plVar2;
  ulonglong *puVar3;
  longlong lVar4;
  
                    /* 0x10cac0  791  get_sreg */
  plVar1 = *(longlong **)(lRam0000000101fddb40 + 0x668);
  lVar4 = plVar1[2];
  if ((*(int *)(lVar4 + 0x44) <= param_2) && (param_2 <= *(int *)(lVar4 + 0x48))) {
    if (((*(byte *)(lVar4 + 8) & 1) != 0) && (param_2 != *(int *)(lVar4 + 0x50))) {
      plVar2 = (longlong *)FUN_100107ac0(*(undefined8 *)(*plVar1 + 0x6c8));
      puVar3 = (ulonglong *)func_0x000100109460(plVar2,param_1);
      if ((((puVar3 != (ulonglong *)(plVar2[1] * 0x21 + *plVar2)) && (*puVar3 <= param_1)) &&
          (param_1 < puVar3[1])) &&
         ((puVar3[2] != 0xffffffffffffffff || ((char)puVar3[3] == '\x02')))) {
        return puVar3[2];
      }
    }
    lVar4 = FUN_10013ab00(plVar1 + 0xa7,param_1);
    if (lVar4 != 0) {
      if (param_2 == *(int *)(plVar1[2] + 0x50)) {
        return *(ulonglong *)(lVar4 + 0x30);
      }
      return *(ulonglong *)(lVar4 + 0x38 + (longlong)(param_2 - *(int *)(plVar1[2] + 0x44)) * 8);
    }
  }
  return 0xffffffffffffffff;
}

