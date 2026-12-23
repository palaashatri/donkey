// requested: change_codepage
// resolved: change_codepage @ 1003b29d0


undefined8 change_codepage(undefined8 *param_1,longlong param_2,undefined4 param_3,int param_4)

{
  ulonglong uVar1;
  undefined4 uVar2;
  int iVar3;
  longlong lVar4;
  undefined8 uVar5;
  int iVar6;
  undefined1 *puVar7;
  undefined1 auStackX_20 [8];
  longlong lStack_40;
  ulonglong uStack_38;
  ulonglong uStack_30;
  
                    /* 0x3b29d0  159  change_codepage */
  lStack_40 = 0;
  uStack_38 = 0;
  uStack_30 = 0;
  auStackX_20[0] = 0x5f;
  puVar7 = auStackX_20;
  if (param_4 == 0xfde9) {
    puVar7 = (undefined1 *)0x0;
  }
  uVar2 = func_0x0001015f0e20(param_2);
  iVar3 = MultiByteToWideChar(param_3,0,param_2,uVar2,0,0);
  if (0 < iVar3) {
    uVar1 = (longlong)iVar3 + 1;
    if (uStack_38 < uVar1) {
      if (uStack_30 < uVar1) {
        lStack_40 = qvector_reserve(&lStack_40,lStack_40,uVar1,2);
      }
      func_0x0001015f0dcc(lStack_40 + uStack_38 * 2,0,(uVar1 - uStack_38) * 2);
code_r0x0001003b2aa3:
      uStack_38 = uVar1;
    }
    else if ((uVar1 != uStack_38) && (uVar1 < uStack_38)) goto code_r0x0001003b2aa3;
    *(undefined2 *)(lStack_40 + (longlong)iVar3 * 2) = 0;
    iVar3 = MultiByteToWideChar(param_3,0,param_2,uVar2,lStack_40,iVar3);
    if (0 < iVar3) {
      iVar3 = (int)uStack_38 + -1;
      if (uStack_38 == 0) {
        iVar3 = 0;
      }
      iVar3 = WideCharToMultiByte(param_4,0,lStack_40,iVar3,0,0,puVar7,0);
      if (0 < iVar3) {
        FUN_10002c780(param_1,(longlong)iVar3);
        iVar3 = (int)param_1[1] + -1;
        if (param_1[1] == 0) {
          iVar3 = 0;
        }
        iVar6 = (int)uStack_38 + -1;
        if (uStack_38 == 0) {
          iVar6 = 0;
        }
        iVar3 = WideCharToMultiByte(param_4,0,lStack_40,iVar6,*param_1,iVar3,puVar7,0);
        if (0 < iVar3) {
          uVar5 = 1;
          goto code_r0x0001003b2b93;
        }
      }
    }
  }
  if ((param_2 == 0) || (lVar4 = func_0x0001015f0e20(param_2), lVar4 == 0)) {
    param_1[1] = 0;
  }
  else {
    FUN_10002b4d0(param_1,param_2,lVar4);
  }
  uVar5 = 0;
code_r0x0001003b2b93:
  if (lStack_40 != 0) {
    uStack_38 = 0;
    func_0x0001003afc60();
  }
  return uVar5;
}

