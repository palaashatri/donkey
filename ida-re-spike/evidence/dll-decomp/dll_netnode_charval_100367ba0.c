// requested: netnode_charval
// resolved: netnode_charval @ 100367ba0


ulonglong netnode_charval(longlong param_1,undefined8 param_2,uint param_3)

{
  longlong *plVar1;
  ushort *puVar2;
  longlong lVar3;
  
                    /* 0x367ba0  1163  netnode_charval */
  plVar1 = *(longlong **)(uRam0000000101fddb40 + 0x6a8);
  if (param_1 == -1) {
    return uRam0000000101fddb40 & 0xffffffffffffff00;
  }
  FUN_100367aa0(plVar1,param_1,param_3 | 0x1000,param_2,1);
  lVar3 = plVar1[1];
  if (lVar3 == 0) {
    lVar3 = *plVar1;
  }
  puVar2 = (ushort *)FUN_101608c50(lVar3,(longlong)plVar1 + 0x35);
  if ((puVar2 == (ushort *)0x0) || (lVar3 = (longlong)puVar2 + (ulonglong)*puVar2 + 2, lVar3 == 0))
  {
    return (ulonglong)(byte)-((param_3 & 0x200) != 0);
  }
  return (ulonglong)*(byte *)(lVar3 + 2);
}

