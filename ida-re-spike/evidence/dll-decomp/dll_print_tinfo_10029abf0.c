// requested: print_tinfo
// resolved: print_tinfo @ 10029abf0


undefined8
print_tinfo(longlong *param_1,undefined8 param_2,undefined4 param_3,undefined4 param_4,uint param_5,
           byte *param_6,undefined8 param_7,undefined8 param_8)

{
  ulonglong uVar1;
  longlong lVar2;
  longlong lVar3;
  uint uVar4;
  char cVar5;
  code *pcVar6;
  undefined8 uVar7;
  longlong lVar8;
  uint uVar9;
  uint uVar10;
  undefined8 uStack_78;
  char cStack_70;
  uint uStack_6c;
  longlong lStack_68;
  ulonglong uStack_60;
  ulonglong uStack_58;
  undefined8 uStack_50;
  undefined4 uStack_48;
  undefined4 uStack_44;
  undefined8 uStack_40;
  undefined8 uStack_38;
  undefined8 uStack_30;
  
                    /* 0x29abf0  1319  print_tinfo */
  lVar3 = lRam0000000101fddb40;
  uStack_78 = 0xffffffffffffffff;
  cStack_70 = '\0';
  lStack_68 = 0;
  uStack_60 = 0;
  uStack_58 = 0;
  uStack_50 = 0;
  uStack_38 = 0;
  uStack_30 = 0;
  uStack_6c = (uint)((param_5 & 0x2000) != 0);
  if ((param_5 >> 0xb & 1) != 0) {
    uStack_6c = ((param_5 & 0x2000) != 0) + 2;
  }
  if ((param_5 >> 0x10 & 1) != 0) {
    uStack_78 = 0x400;
  }
  uVar9 = ~(param_5 * 4) & 0x10 | param_5 & 0x8006dbee;
  uVar10 = uVar9 | 4;
  if ((*param_6 & 0xf) == 0xc) {
    uVar4 = uStack_6c | 4;
    if ((param_5 >> 0xe & 1) != 0) {
      uVar4 = uStack_6c | 0xc;
    }
    uStack_6c = uVar4;
    if ((param_5 >> 0x11 & 1) != 0) {
      uStack_6c = uStack_6c | 0x10;
    }
    if ((param_5 & 0x24001) != 0) {
      uVar10 = uVar9 | 0x10004;
    }
  }
  pcVar6 = FUN_1002988a0;
  if ((param_5 & 1) != 0) {
    pcVar6 = FUN_100297fc0;
  }
  uStack_48 = param_3;
  uStack_44 = param_4;
  uStack_40 = param_2;
  cVar5 = FUN_1002957b0(*(undefined8 *)(lRam0000000101fddb40 + 0x700),pcVar6,&uStack_78,param_6,
                        param_7,param_8,uVar10);
  if ((cVar5 == '\0') && (cStack_70 == '\0')) {
    uVar7 = 0;
  }
  else {
    if (param_1 != (longlong *)0x0) {
      if (cStack_70 != '\0') {
        lVar8 = uStack_60 - 1;
        if (uStack_60 == 0) {
          lVar8 = 0;
        }
        uVar1 = lVar8 + 4;
        if (uStack_58 < uVar1) {
          lStack_68 = qvector_reserve(&lStack_68,lStack_68,uVar1,1);
        }
        *(undefined1 *)(lVar8 + 3 + lStack_68) = 0;
        uStack_60 = uVar1;
        func_0x0001015f0dc6(lStack_68 + lVar8,&UNK_10198fc58,3);
      }
      lVar8 = *param_1;
      lVar2 = param_1[1];
      uVar1 = param_1[2];
      *param_1 = lStack_68;
      param_1[1] = uStack_60;
      param_1[2] = uStack_58;
      lStack_68 = lVar8;
      uStack_58 = uVar1;
      if ((param_5 & 0x400) == 0) {
        uStack_60 = lVar2;
        FUN_10008a680(lVar3,param_1);
      }
    }
    uVar7 = 1;
  }
  if (lStack_68 != 0) {
    uStack_60 = 0;
    func_0x0001003afc60();
  }
  return uVar7;
}

