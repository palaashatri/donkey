// requested: is_basic_block_end
// resolved: is_basic_block_end @ 10024bb30


undefined1 is_basic_block_end(longlong param_1,undefined1 param_2)

{
  undefined8 uVar1;
  char cVar2;
  undefined1 uVar3;
  int iVar4;
  ulonglong uVar5;
  undefined8 uStack_18;
  undefined1 uStack_10;
  
                    /* 0x24bb30  978  is_basic_block_end */
  uVar1 = *(undefined8 *)(lRam0000000101fddb40 + 0x668);
  uVar5 = FUN_10006d8f0(uVar1,(ulonglong)*(ushort *)(param_1 + 0x1a) + *(longlong *)(param_1 + 0x10)
                        ,4);
  if ((((uVar5 >> 0x10 & 1) != 0) && (((uint)uVar5 & 0x600) == 0x600)) && ((uVar5 >> 0xc & 1) == 0))
  {
    cVar2 = FUN_100248f40(uVar1,0,(ulonglong)*(ushort *)(param_1 + 0x1a) +
                                  *(longlong *)(param_1 + 0x10));
    if (cVar2 == '\0') {
      iVar4 = FUN_10004bce0(0x25,param_1,param_2);
      if (iVar4 < 0) {
        return 0;
      }
      if (iVar4 != 1) {
        cVar2 = is_call_insn(param_1);
        if (cVar2 == '\0') {
          uStack_18 = 0xffffffffffffffff;
          uStack_10 = 0;
          uVar3 = FUN_1000b2b40(uVar1,&uStack_18,*(undefined8 *)(param_1 + 0x10));
          return uVar3;
        }
        return param_2;
      }
    }
  }
  return 1;
}

