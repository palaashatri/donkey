// requested: netnode_get_name
// resolved: netnode_get_name @ 100364050


ulonglong netnode_get_name(longlong param_1,longlong param_2)

{
  longlong *plVar1;
  longlong lVar2;
  ushort *puVar3;
  ulonglong uVar4;
  uint uVar5;
  ulonglong uStackX_10;
  longlong lStack_28;
  longlong lStack_20;
  undefined8 uStack_18;
  
                    /* 0x364050  1172  netnode_get_name */
  plVar1 = *(longlong **)(lRam0000000101fddb40 + 0x6a8);
  if (param_1 != -1) {
    if (plVar1[1] == 0) {
      *(undefined2 *)((longlong)plVar1 + 0x35) = 10;
      lVar2 = func_0x0001003b3bd0(param_1);
      plVar1[7] = lVar2;
      *(undefined1 *)(plVar1 + 8) = 0x4e;
    }
    else {
      *(undefined2 *)((longlong)plVar1 + 0x35) = 6;
      uVar5 = (uint)param_1;
      *(uint *)(plVar1 + 7) =
           uVar5 >> 0x18 | (uVar5 & 0xff0000) >> 8 | (uVar5 & 0xff00) << 8 | uVar5 << 0x18;
      *(undefined1 *)((longlong)plVar1 + 0x3c) = 0x4e;
    }
    lVar2 = plVar1[1];
    if (lVar2 == 0) {
      lVar2 = *plVar1;
    }
    puVar3 = (ushort *)FUN_101608c50(lVar2,(longlong)plVar1 + 0x35);
    if (puVar3 != (ushort *)0x0) {
      puVar3 = (ushort *)((ulonglong)*puVar3 + 2 + (longlong)puVar3);
      if (puVar3 == (ushort *)0x0) {
        puVar3 = (ushort *)0x0;
      }
      else {
        uStackX_10 = (ulonglong)*puVar3;
        puVar3 = puVar3 + 1;
        if (((uStackX_10 != 0) && (*(char *)((uStackX_10 - 1) + (longlong)puVar3) == '\0')) &&
           ((char)*puVar3 != '\0')) {
          uStackX_10 = uStackX_10 - 1;
        }
      }
      if (puVar3 != (ushort *)0x0) {
        if ((uStackX_10 == 9) && ((char)*puVar3 == '\0')) {
          uVar4 = FUN_1003662d0(*plVar1,param_2,puVar3);
          return uVar4;
        }
        if (param_2 != 0) {
          lStack_28 = 0;
          lStack_20 = 0;
          uStack_18 = 0;
          if (uStackX_10 != 0) {
            lVar2 = uStackX_10 + 1;
            if (lVar2 != 0) {
              lStack_28 = qvector_reserve(&lStack_28,0,lVar2,1);
            }
            lStack_20 = lVar2;
            func_0x0001015f0dc6(lStack_28,puVar3,uStackX_10);
            *(undefined1 *)(lStack_28 + uStackX_10) = 0;
          }
          FUN_10004c400(param_2,&lStack_28);
          if (lStack_28 != 0) {
            lStack_20 = 0;
            func_0x0001003afc60();
          }
        }
        return uStackX_10;
      }
    }
  }
  return 0xffffffffffffffff;
}

