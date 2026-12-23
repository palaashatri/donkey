// requested: get_sreg
// resolved: get_sreg @ 100106b70


uint get_sreg(uint param_1,int param_2)

{
  longlong *plVar1;
  longlong *plVar2;
  uint *puVar3;
  longlong lVar4;
  
                    /* 0x106b70  790  get_sreg */
  plVar1 = *(longlong **)(lRam0000000101fc2c48 + 0x5a8);
  lVar4 = plVar1[2];
  if ((*(int *)(lVar4 + 0x44) <= param_2) && (param_2 <= *(int *)(lVar4 + 0x48))) {
    if (((*(byte *)(lVar4 + 8) & 1) != 0) && (param_2 != *(int *)(lVar4 + 0x50))) {
      plVar2 = (longlong *)FUN_100101d00(*(undefined8 *)(*plVar1 + 0x608));
      puVar3 = (uint *)func_0x0001001033c0(plVar2,param_1);
      if ((((puVar3 != (uint *)(plVar2[1] * 0x11 + *plVar2)) && (*puVar3 <= param_1)) &&
          (param_1 < puVar3[1])) && ((puVar3[2] != 0xffffffff || ((char)puVar3[3] == '\x02')))) {
        return puVar3[2];
      }
    }
    lVar4 = FUN_10012d770(plVar1 + 0x9e,param_1);
    if (lVar4 != 0) {
      if (param_2 == *(int *)(plVar1[2] + 0x50)) {
        return *(uint *)(lVar4 + 0x1c);
      }
      return *(uint *)(lVar4 + 0x20 + (longlong)(param_2 - *(int *)(plVar1[2] + 0x44)) * 4);
    }
  }
  return 0xffffffff;
}

