// requested: dstr_tinfo
// resolved: dstr_tinfo @ 10029a8b0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

longlong dstr_tinfo(byte *param_1)

{
  ulonglong uVar1;
  longlong lVar2;
  longlong *plVar3;
  undefined8 uVar4;
  longlong lVar5;
  char cVar6;
  longlong lVar7;
  longlong unaff_GS_OFFSET;
  undefined8 uStack_68;
  char cStack_60;
  undefined4 uStack_5c;
  longlong lStack_58;
  ulonglong uStack_50;
  ulonglong uStack_48;
  undefined8 uStack_40;
  undefined8 uStack_38;
  undefined8 uStack_30;
  undefined8 uStack_28;
  undefined8 uStack_20;
  
                    /* 0x29a8b0  373  dstr_tinfo */
  if ((*(int *)(*(longlong *)(*(longlong *)(unaff_GS_OFFSET + 0x58) + (ulonglong)__tls_index * 8) +
               0x138) < iRam0000000101fddf00) &&
     (FUN_1015f06f0(0x101fddf00), iRam0000000101fddf00 == -1)) {
    FUN_1015efb3c(0x101fddea0,0x18,4,&UNK_10002a520,FUN_10002a820);
    FUN_1015effcc(&UNK_10197f800);
    FUN_1015f0684(0x101fddf00);
  }
  lVar5 = lRam0000000101fddb40;
  if (3 < uRam0000000101fddf04) {
    uRam0000000101fddf04 = 0;
  }
  lVar2 = (ulonglong)uRam0000000101fddf04 * 0x18;
  plVar3 = (longlong *)(lVar2 + 0x101fddea0);
  uRam0000000101fddf04 = uRam0000000101fddf04 + 1;
  uStack_68 = 0xffffffffffffffff;
  cStack_60 = '\0';
  lStack_58 = 0;
  uStack_50 = 0;
  uStack_48 = 0;
  uStack_40 = 0;
  uStack_38 = 0;
  uStack_30 = 0;
  uStack_28 = 0;
  uStack_20 = 0;
  uStack_5c = 0;
  if ((*param_1 & 0xf) == 0xc) {
    uStack_5c = 4;
  }
  cVar6 = FUN_1002957b0(*(undefined8 *)(lRam0000000101fddb40 + 0x700),FUN_1002988a0,&uStack_68,
                        param_1,0,0,0x114);
  if ((cVar6 == '\0') && (cStack_60 == '\0')) {
    if (lStack_58 != 0) {
      uStack_50 = 0;
      func_0x0001003afc60();
    }
    FUN_10002b4d0(plVar3,&UNK_10198c268,1);
  }
  else {
    if (plVar3 != (longlong *)0x0) {
      if (cStack_60 != '\0') {
        lVar7 = uStack_50 - 1;
        if (uStack_50 == 0) {
          lVar7 = 0;
        }
        uVar1 = lVar7 + 4;
        if (uStack_48 < uVar1) {
          lStack_58 = qvector_reserve(&lStack_58,lStack_58,uVar1,1);
        }
        *(undefined1 *)(lVar7 + 3 + lStack_58) = 0;
        uStack_50 = uVar1;
        func_0x0001015f0dc6(lStack_58 + lVar7,&UNK_10198fc58,3);
      }
      lVar7 = *plVar3;
      uVar4 = *(undefined8 *)(lVar2 + 0x101fddea8);
      uVar1 = *(ulonglong *)(lVar2 + 0x101fddeb0);
      *plVar3 = lStack_58;
      *(ulonglong *)(lVar2 + 0x101fddea8) = uStack_50;
      *(ulonglong *)(lVar2 + 0x101fddeb0) = uStack_48;
      lStack_58 = lVar7;
      uStack_50 = uVar4;
      uStack_48 = uVar1;
      FUN_10008a680(lVar5,plVar3);
    }
    if (lStack_58 != 0) {
      uStack_50 = 0;
      func_0x0001003afc60();
    }
  }
  return *plVar3;
}

