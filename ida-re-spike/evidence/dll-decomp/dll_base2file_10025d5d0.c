// requested: base2file
// resolved: base2file @ 10025d5d0


undefined8 base2file(undefined8 param_1,undefined8 param_2,longlong param_3,longlong param_4)

{
  longlong lVar1;
  int iVar2;
  undefined8 uVar3;
  longlong lVar4;
  ulonglong uVar5;
  int iVar6;
  longlong lVar7;
  
                    /* 0x25d5d0  85  base2file */
  iVar2 = qfseek(param_1,param_2,0);
  if (iVar2 != 0) {
    return 0;
  }
  iVar2 = nbits(param_3);
  iVar2 = (int)(iVar2 + 7 + (iVar2 + 7 >> 0x1f & 7U)) >> 3;
  uVar3 = qalloc(iVar2 << 0x10);
  lVar1 = lRam0000000101fddb40;
  uVar5 = param_4 - param_3;
  while( true ) {
    if ((longlong)uVar5 < 1) {
      func_0x0001003afc60(uVar3);
      return 1;
    }
    iVar6 = (int)uVar5;
    if (0x10000 < uVar5) {
      iVar6 = 0x10000;
    }
    show_auto(param_3,0);
    lVar7 = (longlong)(iVar6 * iVar2);
    FUN_10006cc30(*(undefined8 *)(lVar1 + 0x668),uVar3,lVar7,param_3,1,0);
    lVar4 = qfwrite(param_1,uVar3,lVar7);
    if (lVar4 != lVar7) break;
    param_3 = param_3 + iVar6;
    uVar5 = uVar5 - (longlong)iVar6;
  }
  func_0x0001003afc60(uVar3);
  return 0;
}

