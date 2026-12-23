// requested: get_tid_name
// resolved: get_tid_name @ 1002004c0


undefined8 get_tid_name(ulonglong *param_1,ulonglong param_2)

{
  ulonglong uVar1;
  undefined8 *puVar2;
  int iVar3;
  longlong lVar4;
  longlong lVar5;
  ulonglong uVar6;
  ulonglong uVar7;
  undefined8 uVar8;
  undefined8 uStackX_8;
  ulonglong uStack_48;
  ulonglong uStack_40;
  ulonglong uStack_38;
  longlong lStack_30;
  longlong lStack_28;
  undefined8 uStack_20;
  
                    /* 0x2004c0  810  get_tid_name */
  puVar2 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  lStack_30 = 0;
  lStack_28 = 0;
  uStack_20 = 0;
  uStack_48 = 0;
  uStack_40 = 0;
  FUN_1001da150(*puVar2,0x1a,&uStack_48,0x10);
  if ((uStack_48 <= param_2) && (param_2 < uStack_40)) {
    uStackX_8 = FUN_10006ac40(puVar2,param_2);
    lVar4 = func_0x000100363b30(&uStackX_8,*puVar2,&lStack_30);
    if (0 < lVar4) {
      uVar7 = lStack_28 - 1;
      if (lStack_28 == 0) {
        uVar7 = 0;
      }
      if (2 < uVar7) {
        iVar3 = strncmp(lStack_30,&UNK_1019ab598,3);
        if (iVar3 == 0) {
          if (param_1 != (ulonglong *)0x0) {
            uStack_48 = 0;
            uStack_40 = 0;
            uStack_38 = 0;
            lVar4 = lStack_30 + 3;
            uVar7 = 0;
            if (lVar4 != 0) {
              lVar5 = func_0x0001015f0e20(lVar4);
              uVar7 = lVar5 + 1;
              uVar6 = 0;
              if (uVar7 != 0) {
                uVar6 = qvector_reserve(&uStack_48,0,uVar7,1);
                uStack_48 = uVar6;
              }
              uStack_40 = uVar7;
              func_0x0001015f0dc6(uVar6,lVar4,lVar5);
              *(undefined1 *)(uStack_48 + lVar5) = 0;
              uVar7 = uStack_38;
            }
            uVar6 = *param_1;
            uVar1 = param_1[1];
            uStack_38 = param_1[2];
            *param_1 = uStack_48;
            param_1[1] = uStack_40;
            param_1[2] = uVar7;
            uStack_48 = uVar6;
            uStack_40 = uVar1;
            if (uVar6 != 0) {
              uStack_40 = 0;
              func_0x0001003afc60();
            }
          }
          uVar8 = 1;
          goto code_r0x0001001ff805;
        }
      }
    }
  }
  uVar8 = 0;
code_r0x0001001ff805:
  if (lStack_30 != 0) {
    lStack_28 = 0;
    func_0x0001003afc60();
  }
  return uVar8;
}

