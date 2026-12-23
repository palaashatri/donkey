// requested: gen_file
// resolved: gen_file @ 100059f20


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void gen_file(int param_1,longlong param_2,undefined8 param_3,undefined8 param_4,uint param_5)

{
  code *pcVar1;
  char cVar2;
  int iVar3;
  longlong *plVar4;
  undefined8 uVar5;
  longlong lVar6;
  longlong lVar7;
  bool bVar8;
  bool bVar9;
  undefined1 auStack_1d8 [32];
  int aiStack_1b8 [2];
  undefined8 uStack_1b0;
  longlong *plStack_1a8;
  longlong lStack_1a0;
  undefined8 uStack_198;
  undefined8 uStack_190;
  undefined8 uStack_188;
  uint uStack_180;
  undefined1 uStack_17c;
  longlong lStack_178;
  longlong lStack_170;
  undefined8 uStack_168;
  undefined1 auStack_158 [272];
  ulonglong uStack_48;
  
                    /* 0x59f20  514  gen_file */
  uStack_48 = _DAT_101fb7140 ^ (ulonglong)auStack_1d8;
  uStack_1b0 = param_4;
  if ((param_2 == 0) && (param_1 != 1)) goto code_r0x00010005a187;
  plVar4 = (longlong *)get_license_manager();
  pcVar1 = *(code **)(*plVar4 + 0x58);
  uVar5 = _time64(0);
  cVar2 = (*pcVar1)(plVar4,uVar5,aiStack_1b8);
  uVar5 = uRam0000000101fddb40;
  if ((cVar2 != '\0') && (4 < aiStack_1b8[0] - 1U)) goto code_r0x00010005a187;
  plStack_1a8 = (longlong *)create_encoding_helper(0xffffffff,1);
  uStack_198 = uVar5;
  uStack_188 = uStack_1b0;
  uStack_180 = param_5;
  uStack_17c = 0;
  lStack_1a0 = param_2;
  uStack_190 = param_3;
  uVar5 = qftell(param_2);
  bVar8 = false;
  iVar3 = qfseek(param_2,0,2);
  if (-1 < iVar3) {
    lVar6 = qftell(param_2);
    bVar8 = lVar6 == 0;
    qfseek(param_2,uVar5,0);
  }
  bVar9 = false;
  if (bVar8) {
    lStack_178 = 0;
    lStack_170 = 0;
    uStack_168 = 0;
    cVar2 = (**(code **)(*plStack_1a8 + 8))(plStack_1a8,&lStack_178);
    lVar6 = lStack_170;
    if (cVar2 != '\0') {
      lVar7 = qfwrite(param_2,lStack_178,lStack_170);
      bVar9 = lVar7 != lVar6;
    }
    if (lStack_178 != 0) {
      lStack_170 = 0;
      func_0x0001003afc60();
    }
    if (!bVar9) goto code_r0x00010005a0a9;
  }
  else {
code_r0x00010005a0a9:
    switch(param_1) {
    case 0:
      FUN_1000589d0(&plStack_1a8);
      break;
    case 1:
      gen_exe_file(param_2);
      break;
    case 2:
      FUN_10005a690(param_2,param_3,uStack_1b0,(byte)(param_5 >> 3) & 1);
      break;
    case 3:
      FUN_1000587d0(&plStack_1a8,0);
      break;
    case 4:
      FUN_1000587d0(&plStack_1a8,0x100000001);
      break;
    case 5:
      get_root_filename(auStack_158,0x104);
      (**(code **)(*plStack_1a8 + 0x18))(plStack_1a8,lStack_1a0,&UNK_101991078,auStack_158);
      visit_patched_bytes(uStack_190,uStack_188,FUN_100058560,&plStack_1a8);
    }
  }
  if (plStack_1a8 != (longlong *)0x0) {
    (**(code **)*plStack_1a8)(plStack_1a8,1);
  }
code_r0x00010005a187:
  FUN_1015efaf0(uStack_48 ^ (ulonglong)auStack_1d8);
  return;
}

