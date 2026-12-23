// FUN_13000c8a0 @ 13000c8a0


ulonglong FUN_13000c8a0(longlong param_1,undefined4 *param_2,undefined8 *param_3,undefined8 param_4)

{
  uint uVar1;
  int iVar2;
  ulonglong uVar3;
  undefined8 uVar4;
  uint local_88 [2];
  undefined8 local_80;
  undefined8 local_78;
  undefined8 local_70;
  undefined8 local_68;
  longlong local_60;
  undefined8 local_58;
  longlong local_48;
  undefined8 local_40;
  undefined8 local_38;
  char local_c;
  
  uVar1 = (uint)param_4;
  uVar3 = get_tinfo_property(*param_3,2);
  uVar3 = uVar3 & 0xffffffffffffff3f;
  if ((char)uVar3 != '\x01') {
    uVar4 = FUN_13000ec80(uVar1 & 0xff);
    if ((char)uVar4 == '\0') {
      local_88[0] = *(uint *)(param_1 + 0x78);
      local_80 = 0;
      local_78 = 0;
      local_70 = 0;
      uVar3 = FUN_13000b810(local_88,param_2,param_3,'\0');
    }
    else {
      iVar2 = get_tinfo_size(0);
      if ((iVar2 != 0) && (iVar2 != -1)) {
        FUN_13000a360(&local_68,0,0,param_4);
        if (local_c != '\0') {
          uVar3 = FUN_13000b0c0((longlong)&local_68,param_3,param_2,(longlong *)0x0,0);
          if (local_48 != 0) {
            local_40 = 0;
            qfree();
            local_48 = 0;
            local_38 = 0;
          }
          if (local_60 != 0) {
            local_58 = 0;
            qfree();
          }
          return (ulonglong)((int)uVar3 == 1);
        }
        if (local_48 != 0) {
          local_40 = 0;
          qfree();
          local_48 = 0;
          local_38 = 0;
        }
        if (local_60 != 0) {
          local_58 = 0;
          qfree();
        }
      }
      uVar3 = 0;
    }
  }
  return uVar3;
}

