// requested: create_align
// resolved: create_align @ 10007bc10


undefined8 create_align(ulonglong param_1,ulonglong param_2,uint param_3)

{
  undefined8 uVar1;
  undefined8 *puVar2;
  longlong lVar3;
  char cVar4;
  uint uVar5;
  int iVar6;
  ulonglong uVar7;
  longlong lVar8;
  int iVar9;
  int aiStackX_18 [4];
  undefined4 uVar10;
  undefined1 auStack_68 [56];
  undefined8 uStack_30;
  
                    /* 0x7bc10  213  create_align */
  uVar1 = *(undefined8 *)(lRam0000000101fddb40 + 0x668);
  if (param_3 < 0x21) {
    if (param_2 != 0) {
code_r0x00010007bc6c:
      iVar9 = 0;
      uVar7 = param_2;
      do {
        iVar9 = iVar9 + 1;
        uVar7 = uVar7 >> 1;
      } while (uVar7 != 0);
      iVar6 = FUN_100065e80(uVar1,param_2 + param_1);
      if (param_3 == 0) {
        param_3 = FUN_100065de0(uVar1,param_1,iVar9,iVar6);
      }
      if ((iVar9 <= (int)param_3) && ((int)param_3 <= iVar6)) {
        uStack_30 = 0;
        uVar10 = 0xffffffff;
        cVar4 = FUN_100068080(uVar1,param_1,0xb0000000,param_2,0xffffffffffffffff,auStack_68);
        if (cVar4 != '\0') {
          aiStackX_18[0] = param_3 + 1;
          puVar2 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
          if (param_1 != 0xffffffffffffffff) {
            lVar8 = FUN_1001da070(*puVar2,0x1d);
            lVar3 = puVar2[3];
            param_1 = lVar8 + param_1;
            if ((*(int *)(lVar3 + 0x18) == 4) &&
               ((iVar9 = (int)(param_1 >> 0x20), iVar9 == -1 || (iVar9 == 1)))) {
              param_1 = param_1 & *(ulonglong *)(lVar3 + 0x10);
            }
          }
          netnode_supset(param_1,0x11,aiStackX_18,4,CONCAT44(uVar10,0x41));
          return 1;
        }
      }
      return 0;
    }
    if (param_3 != 0) {
      uVar5 = (int)(1L << ((byte)param_3 & 0x3f)) - 1;
      param_2 = ((longlong)(int)uVar5 + param_1 & (longlong)(int)~uVar5) - param_1;
      if (param_2 != 0) goto code_r0x00010007bc6c;
    }
  }
  return 0;
}

