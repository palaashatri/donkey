// requested: get_idainfo_by_udm
// resolved: get_idainfo_by_udm @ 100200350


undefined1 get_idainfo_by_udm(uint *param_1,longlong param_2,longlong param_3,undefined8 param_4)

{
  longlong lVar1;
  undefined8 *puVar2;
  char cVar3;
  longlong lVar4;
  undefined8 uVar5;
  
                    /* 0x200350  648  get_idainfo_by_udm */
  lVar1 = param_3 + 0x40;
  puVar2 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  cVar3 = FUN_100267650(puVar2,0,param_1,param_2,lVar1,0);
  if (cVar3 == '\0') {
    return 0;
  }
  if ((*(longlong *)(param_3 + 0x48) != 0) &&
     ((((byte)*(longlong *)(param_3 + 0x48) & 0xf) != 0xc ||
      (lVar4 = func_0x0001000a7060(puVar2,(int)*(short *)(param_3 + 0x50)), lVar4 != 0)))) {
    if (param_1 != (uint *)0x0) {
      uVar5 = FUN_1001f82e0(param_3 + 0x48,lVar1);
      *(undefined8 *)param_1 = uVar5;
    }
    if (param_2 != 0) {
      FUN_1001ff920(param_3 + 0x48,param_2,lVar1);
    }
  }
  if (((param_1 != (uint *)0x0) && ((*param_1 & 0xf00000) == 0x500000)) && (param_2 != 0)) {
    FUN_1000c3930(*puVar2,param_4,param_2);
  }
  return 1;
}

