// requested: 0x130005a80
// resolved: FUN_130005a80 @ 130005a80


/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */

undefined8 FUN_130005a80(longlong *param_1,undefined4 param_2)

{
  longlong lVar1;
  char cVar2;
  int iVar3;
  undefined4 extraout_var;
  undefined8 uVar4;
  undefined4 uVar5;
  char *_Str1;
  longlong lVar6;
  ulonglong uVar7;
  undefined *puVar8;
  undefined *puVar9;
  undefined1 auStack_168 [32];
  undefined **local_148;
  longlong *local_140;
  undefined1 local_138 [272];
  ulonglong local_28;
  
  local_28 = DAT_1300100c0 ^ (ulonglong)auStack_168;
  if (param_1[2] == 0) {
    _Str1 = "";
  }
  else {
    _Str1 = (char *)param_1[1];
  }
  iVar3 = strcmp(_Str1,"NONE");
  uVar4 = CONCAT44(extraout_var,iVar3);
  if (iVar3 != 0) {
    (**(code **)(*param_1 + 0x48))(param_1,local_138,0x104);
    uVar7 = 0;
    param_1[8] = 0;
    cVar2 = (**(code **)(*param_1 + 0x10))(param_1);
    uVar5 = 0;
    if (cVar2 != '\0') {
      uVar5 = param_2;
    }
    *(undefined4 *)(param_1 + 10) = uVar5;
    if (param_1[4] != 0) {
      FUN_130006b70(param_1 + 4,0);
      qfree(param_1[4]);
      param_1[4] = 0;
      param_1[6] = 0;
    }
    local_148 = &PTR_FUN_13000dba0;
    local_140 = param_1;
    uVar4 = read_ioports(param_1 + 4,param_1 + 1,local_138,&local_148);
    if (((*(byte *)(param_1 + 10) & 1) != 0) && (param_1[5] != 0)) {
      lVar6 = 0;
      do {
        lVar1 = param_1[4];
        puVar9 = &DAT_13000bdc4;
        if (*(longlong *)(lVar6 + 0x28 + lVar1) != 0) {
          puVar9 = *(undefined **)(lVar6 + 0x20 + lVar1);
        }
        puVar8 = &DAT_13000bdc4;
        if (*(longlong *)(lVar6 + 0x10 + lVar1) != 0) {
          puVar8 = *(undefined **)(lVar6 + 8 + lVar1);
        }
        uVar4 = (**(code **)(*param_1 + 0x20))(param_1,*(undefined8 *)(lVar6 + lVar1),puVar8,puVar9)
        ;
        uVar7 = uVar7 + 1;
        lVar6 = lVar6 + 0x58;
      } while (uVar7 < (ulonglong)param_1[5]);
    }
  }
  return CONCAT71((int7)((ulonglong)uVar4 >> 8),1);
}

