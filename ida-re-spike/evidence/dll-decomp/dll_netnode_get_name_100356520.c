// requested: netnode_get_name
// resolved: netnode_get_name @ 100356520


ulonglong netnode_get_name(uint param_1,longlong param_2)

{
  longlong lVar1;
  undefined8 *puVar2;
  ushort *puVar3;
  ulonglong uVar4;
  ulonglong uStackX_20;
  longlong lStack_28;
  longlong lStack_20;
  undefined8 uStack_18;
  
                    /* 0x356520  1171  netnode_get_name */
  puVar2 = *(undefined8 **)(lRam0000000101fc2c48 + 0x5e8);
  if (param_1 != 0xffffffff) {
    *(undefined2 *)((longlong)puVar2 + 0x2d) = 6;
    *(uint *)(puVar2 + 6) =
         param_1 >> 0x18 | (param_1 & 0xff0000) >> 8 | (param_1 & 0xff00) << 8 | param_1 << 0x18;
    *(undefined1 *)((longlong)puVar2 + 0x34) = 0x4e;
    puVar3 = (ushort *)FUN_1015f1480(*puVar2);
    if (puVar3 != (ushort *)0x0) {
      puVar3 = (ushort *)((ulonglong)*puVar3 + 2 + (longlong)puVar3);
      if (puVar3 == (ushort *)0x0) {
        puVar3 = (ushort *)0x0;
      }
      else {
        uStackX_20 = (ulonglong)*puVar3;
        puVar3 = puVar3 + 1;
        if (((uStackX_20 != 0) && (*(char *)((uStackX_20 - 1) + (longlong)puVar3) == '\0')) &&
           ((char)*puVar3 != '\0')) {
          uStackX_20 = uStackX_20 - 1;
        }
      }
      if (puVar3 != (ushort *)0x0) {
        if ((uStackX_20 == 5) && ((char)*puVar3 == '\0')) {
          uVar4 = FUN_100357bc0(*puVar2,param_2,puVar3);
          return uVar4;
        }
        if (param_2 != 0) {
          lStack_28 = 0;
          lStack_20 = 0;
          uStack_18 = 0;
          if (uStackX_20 != 0) {
            lVar1 = uStackX_20 + 1;
            if (lVar1 != 0) {
              lStack_28 = qvector_reserve(&lStack_28,0,lVar1,1);
            }
            lStack_20 = lVar1;
            func_0x0001015e1696(lStack_28,puVar3,uStackX_20);
            *(undefined1 *)(lStack_28 + uStackX_20) = 0;
          }
          FUN_10004bb60(param_2,&lStack_28);
          if (lStack_28 != 0) {
            lStack_20 = 0;
            func_0x0001003a0e10();
          }
        }
        return uStackX_20;
      }
    }
  }
  return 0xffffffffffffffff;
}

