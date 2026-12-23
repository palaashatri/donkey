// requested: numop2str
// resolved: numop2str @ 1000aaa00


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void numop2str(char *param_1,longlong param_2,undefined8 param_3,undefined4 param_4,
              undefined8 param_5,undefined4 param_6,int param_7)

{
  longlong lVar1;
  char cVar2;
  undefined1 uVar3;
  int iVar4;
  undefined4 uVar5;
  int iVar6;
  uint uVar7;
  undefined8 uVar8;
  undefined8 uVar9;
  undefined1 auStack_158 [32];
  int iStack_138;
  int aiStack_128 [2];
  undefined1 auStack_120 [40];
  undefined1 auStack_f8 [80];
  undefined1 auStack_a8 [40];
  undefined1 auStack_80 [40];
  ulonglong uStack_58;
  
                    /* 0xaaa00  1244  numop2str */
  uVar3 = is_lzero(param_3,param_4);
  uVar5 = param_6;
  uVar7 = (uint)param_5;
  uVar8 = CONCAT44(param_5._4_4_,(uint)param_5);
  param_6 = CONCAT31(param_6._1_3_,uVar3);
  param_5._0_4_ = param_7;
  uStack_58 = _DAT_101fb7140 ^ (ulonglong)auStack_158;
  if (param_2 < 2) goto DAT_1000aa243;
  iVar4 = FUN_1003bd0c0(param_7);
  param_5._0_4_ = iVar4;
  uVar5 = func_0x0001003bd0a0(uVar5,8);
  lVar1 = lRam0000000101fddb40;
  cVar2 = (char)param_6;
  if (((char)param_6 == '\0') &&
     ((param_5._4_4_ == 0 ||
      ((iVar4 == 0x10 && ((*(uint *)(lRam0000000101fddb40 + 0x410) & 0xe00) == 0xa00)))))) {
    if (uVar7 < 2) {
      param_1[1] = '\0';
      *param_1 = (char)uVar7 + '0';
      goto DAT_1000aa243;
    }
    aiStack_128[0] = FUN_1003bd0c0(iVar4);
    lVar1 = lRam0000000101fddb40;
    uVar8 = FUN_1000a9c10(lRam0000000101fddb40 + 0x410,uVar7,aiStack_128,auStack_a8);
    iVar4 = aiStack_128[0];
    if ((aiStack_128[0] == 0x10) && ((*(uint *)(lVar1 + 0x410) & 0xe00) == 0xa00)) {
      qstpncpy(param_1,uVar8,param_2);
      goto DAT_1000aa243;
    }
    num2str_uint32(auStack_120,uVar7,aiStack_128[0],0);
    iVar6 = qsnprintf(param_1,param_2,uVar8,auStack_120);
    if (iVar4 != 0x10) goto DAT_1000aa243;
    uVar7 = *(uint *)(lVar1 + 0x410);
  }
  else {
    uVar9 = FUN_1000a9c10(lRam0000000101fddb40 + 0x410,0x22b,&param_5,auStack_80);
    iVar4 = (uint)param_5;
    if (cVar2 == '\0') {
      num2str_uint64(auStack_f8,uVar8,(uint)param_5,0);
    }
    else {
      iStack_138 = (uint)param_5;
      b2a64(auStack_f8,0x41,uVar8,uVar5);
    }
    iVar6 = qsnprintf(param_1,param_2,uVar9,auStack_f8);
    if (iVar4 != 0x10) goto DAT_1000aa243;
    uVar7 = *(uint *)(lVar1 + 0x410);
  }
  if (((((uVar7 & 0xe00) == 0) || ((uVar7 & 0xe00) == 0x400)) && (-1 < param_1[1])) &&
     (iVar4 = isdigit(param_1[1]), iVar4 != 0)) {
    func_0x0001015f0dc6(param_1,param_1 + 1,(longlong)iVar6 + 1);
  }
DAT_1000aa243:
  FUN_1015efaf0(uStack_58 ^ (ulonglong)auStack_158);
  return;
}

