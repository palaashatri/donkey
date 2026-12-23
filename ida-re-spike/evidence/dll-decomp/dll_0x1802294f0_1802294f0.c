// requested: 0x1802294f0
// resolved: FUN_1802294f0 @ 1802294f0


undefined1 FUN_1802294f0(longlong param_1)

{
  longlong lVar1;
  byte *pbVar2;
  ushort uVar3;
  code *pcVar4;
  char cVar5;
  undefined1 uVar6;
  undefined4 uVar7;
  longlong lVar8;
  longlong lVar9;
  undefined *puVar10;
  undefined *puVar11;
  undefined8 in_stack_ffffffffffffff98;
  undefined *puStack_48;
  longlong lStack_40;
  undefined8 uStack_38;
  longlong alStack_30 [3];
  
  uVar7 = (undefined4)((ulonglong)in_stack_ffffffffffffff98 >> 0x20);
  FUN_1802229b0(param_1,1);
  FUN_180228ab0(param_1);
  cVar5 = (**(code **)**(undefined8 **)(param_1 + 0x70))();
  if (cVar5 == '\0') {
    return 0;
  }
  FUN_1801264c0(*(longlong *)(*(longlong *)(param_1 + 0x70) + 0x60) + 0x580);
  FUN_18021f130(param_1);
  if (lRam000000018034b6f8 == 0) {
    lRam000000018034b6f8 = _set_invalid_parameter_handler(FUN_18022c7b0);
  }
  func_0x00018024a0c0(param_1);
  FUN_18028c220(param_1);
  func_0x0001802bd347(0,param_1 + 0x1f8,param_1,0);
  cVar5 = func_0x0001802bcba3();
  if (cVar5 != '\0') {
    FUN_1802832d0(param_1);
    pbVar2 = (byte *)(*(longlong *)(param_1 + 0x348) + 0x11e);
    *pbVar2 = *pbVar2 | 1;
    FUN_18022ad70(param_1);
    FUN_18025ec10(param_1);
    return 1;
  }
  func_0x0001802bd347(2,param_1 + 0x1c8,param_1,0);
  func_0x0001802bd347(3,param_1 + 0x1e0,param_1,0);
  func_0x0001802bd347(1,param_1 + 0x210,param_1,0);
  func_0x0001802bd31d(3,param_1 + 0x228,param_1);
  func_0x000180267260(param_1);
  FUN_18027da40(1);
  FUN_18027ce10(param_1);
  FUN_18027cd00(param_1);
  cVar5 = func_0x0001802bd341(&UNK_1802e47c0,0x1b,FUN_180228870,param_1);
  if (cVar5 == '\0') {
    if (*under_debugger_exref == (code)0x0) {
      FUN_18024dda0(0xcc9f);
      pcVar4 = (code *)swi(3);
      uVar6 = (*pcVar4)();
      return uVar6;
    }
    pcVar4 = (code *)swi(3);
    uVar6 = (*pcVar4)();
    return uVar6;
  }
  alStack_30[0] = 0;
  alStack_30[1] = 0;
  alStack_30[2] = 0;
  FUN_180007e90(alStack_30,&UNK_1802e9538,&UNK_1802e9530,&UNK_1802e9528);
  FUN_18000eef0(&UNK_1802e9588,&UNK_1802e9570,0x18034934f);
  lVar9 = *(longlong *)(param_1 + 0x348);
  if ((*(int *)(lVar9 + 0x54) != 0) || (*(short *)(lVar9 + 0x58) != 0)) {
    uVar3 = *(ushort *)(lVar9 + 0x3e);
    puVar11 = &UNK_1802d3af9;
    if (1 < uVar3) {
      puVar11 = &UNK_1802e9150;
    }
    puStack_48 = (undefined *)0x0;
    lStack_40 = 0;
    uStack_38 = 0;
    FUN_180007e90(&puStack_48,&UNK_1802e81a0,*(undefined1 *)(lVar9 + 0x54),
                  *(undefined1 *)(lVar9 + 0x55),CONCAT44(uVar7,(uint)*(byte *)(lVar9 + 0x56)),
                  *(undefined1 *)(lVar9 + 0x57),*(undefined1 *)(lVar9 + 0x58),
                  *(undefined1 *)(lVar9 + 0x59));
    puVar10 = &UNK_1802d3755;
    if (lStack_40 != 0) {
      puVar10 = puStack_48;
    }
    FUN_18000eef0(&UNK_1802e95b0,puVar10,lVar9 + 0x5a,uVar3,puVar11);
    if (puStack_48 != (undefined *)0x0) {
      lStack_40 = 0;
      func_0x0001802bcb25();
    }
  }
  FUN_18000eef0(&UNK_1802e95d0,alStack_30[0]);
  if (*(longlong *)(param_1 + 0x70) == 0) {
code_r0x00018022981b:
    lVar9 = func_0x0001802bd371(&UNK_1802e88a8);
    if (lVar9 == 0) goto code_r0x00018022984b;
  }
  else {
    lVar9 = *(longlong *)(*(longlong *)(param_1 + 0x70) + 0x18);
    puStack_48 = (undefined *)0x0;
    lStack_40 = 0;
    uStack_38 = 0;
    if (lVar9 != 0) {
      lVar8 = func_0x0001802bf73c(lVar9);
      lVar1 = lVar8 + 1;
      puVar11 = (undefined *)0x0;
      if (lVar1 != 0) {
        puVar11 = (undefined *)func_0x0001802bcb31(&puStack_48,0,lVar1,1);
        puStack_48 = puVar11;
      }
      lStack_40 = lVar1;
      func_0x0001802bf6e8(puVar11,lVar9,lVar8);
      puStack_48[lVar8] = 0;
    }
    func_0x0001802bd041(puStack_48);
    lVar9 = func_0x0001802bd371(puStack_48);
    if (puStack_48 != (undefined *)0x0) {
      lStack_40 = 0;
      func_0x0001802bcb25();
      puStack_48 = (undefined *)0x0;
      uStack_38 = 0;
    }
    if (lVar9 == 0) goto code_r0x00018022981b;
  }
  uVar7 = FUN_18022a4a0(param_1,lVar9,param_1 + 0x520,0);
  *(undefined4 *)(param_1 + 0x538) = uVar7;
code_r0x00018022984b:
  if (*under_debugger_exref != (code)0x0) {
    *(uint *)(param_1 + 0x538) = *(uint *)(param_1 + 0x538) | 0x8000;
  }
  FUN_18025ec10(param_1);
  pbVar2 = (byte *)(*(longlong *)(param_1 + 0x348) + 0x11e);
  *pbVar2 = *pbVar2 | 2;
  if (alStack_30[0] != 0) {
    alStack_30[1] = 0;
    func_0x0001802bcb25();
  }
  return 1;
}

