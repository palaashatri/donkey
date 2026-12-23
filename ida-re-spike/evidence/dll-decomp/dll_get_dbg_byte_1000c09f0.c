// requested: get_dbg_byte
// resolved: get_dbg_byte @ 1000c09f0


undefined8 get_dbg_byte(uint *param_1,undefined8 param_2)

{
  longlong *plVar1;
  longlong lVar2;
  int iVar3;
  ulonglong uVar4;
  
                    /* 0xc09f0  564  get_dbg_byte */
  plVar1 = *(longlong **)(lRam0000000101fddb40 + 0x668);
  lVar2 = *(longlong *)(*plVar1 + 0x250);
  if ((lVar2 == 0) || ((*(uint *)(lVar2 + 0x20) >> 0x15 & 1) == 0)) {
    if (((int)plVar1[0x54] < 1) &&
       ((plVar1[0x51] != 0 && ((*(uint *)(lVar2 + 0x20) >> 0x15 & 1) == 0)))) {
      iVar3 = FUN_1000bfe40(plVar1,param_1,param_2);
      if (0 < iVar3) {
        return 1;
      }
    }
  }
  else {
    uVar4 = FUN_10006d8f0(plVar1,param_2,1);
    if ((uVar4 >> 8 & 1) != 0) {
      *param_1 = (uint)uVar4 & 0xff;
      return 1;
    }
  }
  return 0;
}

