// FUN_13000c660 @ 13000c660


undefined8 FUN_13000c660(longlong param_1,longlong *param_2,undefined8 param_3,undefined8 param_4)

{
  byte bVar1;
  uint uVar2;
  undefined8 uVar3;
  undefined8 *puVar4;
  undefined4 *puVar5;
  ulonglong uVar6;
  int iVar7;
  char cVar8;
  longlong lVar9;
  char cVar10;
  uint local_a8 [2];
  undefined8 local_a0;
  undefined8 local_98;
  longlong local_90;
  undefined8 local_88;
  longlong local_80;
  undefined8 local_78;
  longlong local_68;
  undefined8 local_60;
  undefined8 local_58;
  char local_2c;
  
  iVar7 = (int)param_3;
  if ((*(byte *)(param_2 + 0xb) & 0xf0) == 0xc0) {
    uVar2 = *(uint *)((longlong)param_2 + 0x1c);
  }
  else {
    uVar2 = (uint)(*(byte *)(param_2 + 0xb) & 0xf0);
  }
  if (uVar2 < 0x11) {
    uVar2 = getinf(99);
  }
  if ((uVar2 == 0xb0) || (uVar2 == 0x100)) {
    uVar3 = FUN_13000c310(param_2,(uint)(byte)(&DAT_130021f18)
                                              [(ulonglong)*(uint *)(param_1 + 0x78) * 0x10],param_3,
                          param_4);
    return uVar3;
  }
  if ((*(byte *)(param_2 + 0xb) & 0xf0) == 0xc0) {
    uVar2 = *(uint *)((longlong)param_2 + 0x1c);
  }
  else {
    uVar2 = (uint)(*(byte *)(param_2 + 0xb) & 0xf0);
  }
  if (uVar2 < 0x11) {
    uVar2 = getinf(99);
  }
  bVar1 = get_tinfo_property(param_2[4],2);
  if ((bVar1 & 0x3f) == 1) goto LAB_13000c7ee;
  uVar3 = FUN_13000ec80(uVar2 & 0xff);
  if ((char)uVar3 == '\0') {
    local_a8[0] = *(uint *)(param_1 + 0x78);
    local_a0 = 0;
    local_98 = 0;
    local_90 = 0;
    puVar4 = (undefined8 *)FUN_13000b810(local_a8,(undefined4 *)(param_2 + 5),param_2 + 4,'\0');
    cVar10 = (char)puVar4;
  }
  else {
    puVar4 = (undefined8 *)get_tinfo_size(0);
    if (((int)puVar4 != 0) && ((int)puVar4 != -1)) {
      puVar4 = FUN_13000a360(&local_88,0,0,param_4);
      if (local_2c != '\0') {
        puVar4 = (undefined8 *)
                 FUN_13000b0c0((longlong)&local_88,param_2 + 4,(undefined4 *)(param_2 + 5),
                               (longlong *)0x0,0);
        cVar10 = (int)puVar4 == 1;
        if (local_68 != 0) {
          local_60 = 0;
          puVar4 = (undefined8 *)qfree();
          local_68 = 0;
          local_58 = 0;
        }
        if (local_80 != 0) {
          local_78 = 0;
          puVar4 = (undefined8 *)qfree();
        }
        goto LAB_13000c7e9;
      }
      if (local_68 != 0) {
        local_60 = 0;
        puVar4 = (undefined8 *)qfree();
        local_68 = 0;
        local_58 = 0;
      }
      if (local_80 != 0) {
        local_78 = 0;
        puVar4 = (undefined8 *)qfree();
      }
    }
    cVar10 = '\0';
  }
LAB_13000c7e9:
  if (cVar10 == '\0') {
LAB_13000c85d:
    return (ulonglong)puVar4 & 0xffffffffffffff00;
  }
LAB_13000c7ee:
  local_a8[0] = *(uint *)(param_1 + 0x78);
  puVar4 = (undefined8 *)(ulonglong)local_a8[0];
  local_a0 = 0;
  local_98 = 0;
  local_90 = 0;
  uVar6 = 0;
  lVar9 = 0;
  if (param_2[1] != 0) {
    lVar9 = 0;
    do {
      if ((iVar7 < 1) || (uVar6 < (ulonglong)(longlong)iVar7)) {
        cVar8 = '\0';
        puVar5 = (undefined4 *)0x0;
        cVar10 = '\0';
        if (iVar7 == 0) goto LAB_13000c830;
      }
      else {
        cVar10 = '\x01';
LAB_13000c830:
        cVar8 = cVar10;
        puVar5 = (undefined4 *)(*param_2 + lVar9);
      }
      puVar4 = (undefined8 *)
               FUN_13000b810(local_a8,puVar5,(undefined8 *)((undefined4 *)(*param_2 + lVar9) + 0x10)
                             ,cVar8);
      if ((char)puVar4 == '\0') goto LAB_13000c85d;
      uVar6 = uVar6 + 1;
      lVar9 = lVar9 + 0x50;
    } while (uVar6 < (ulonglong)param_2[1]);
    lVar9 = local_90;
  }
  param_2[7] = lVar9;
  return CONCAT71((int7)((ulonglong)puVar4 >> 8),1);
}

