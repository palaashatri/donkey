// requested: idb_utf8
// resolved: idb_utf8 @ 1001d5390


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void idb_utf8(undefined8 *param_1,undefined8 param_2,int param_3,ulonglong param_4)

{
  longlong lVar1;
  undefined1 uVar2;
  char cVar3;
  int iVar4;
  undefined8 uVar5;
  char *pcVar6;
  undefined *puVar7;
  char *pcVar8;
  ulonglong uVar9;
  undefined1 auStack_b8 [32];
  uint uStack_98;
  undefined4 auStack_88 [2];
  undefined *puStack_80;
  undefined8 uStack_78;
  undefined8 uStack_70;
  longlong lStack_68;
  undefined8 uStack_60;
  longlong *aplStack_58 [6];
  char acStack_28 [8];
  ulonglong uStack_20;
  
                    /* 0x1d5390  923  idb_utf8 */
  uStack_20 = _DAT_101fb7140 ^ (ulonglong)auStack_b8;
  if (param_3 < 0) {
    lStack_68 = func_0x0001015f0e20(param_2);
  }
  else {
    lStack_68 = (longlong)param_3;
  }
  puStack_80 = &UNK_101992ae8;
  puVar7 = (undefined *)0x0;
  uStack_60 = 0;
  uStack_78 = 0;
  lVar1 = *(longlong *)(lRam0000000101fddb40 + 0x618);
  uVar9 = (ulonglong)*(byte *)(lVar1 + 0x20);
  if ((*(byte *)(lVar1 + 0x20) != 0) && (uVar9 < *(ulonglong *)(lVar1 + 0x10))) {
    puVar7 = &UNK_10198c24b;
    if (*(longlong *)(*(longlong *)(lVar1 + 8) + 8 + uVar9 * 0x18) != 0) {
      puVar7 = *(undefined **)(*(longlong *)(lVar1 + 8) + uVar9 * 0x18);
    }
  }
  uStack_70 = param_2;
  uVar2 = getinf_flag(3,0x20);
  uStack_98 = uStack_98 & 0xffffff00;
  FUN_1004252b0(aplStack_58,&puStack_80,puVar7,uVar2);
  cVar3 = (**(code **)(*aplStack_58[0] + 8))();
  while (cVar3 == '\0') {
    iVar4 = FUN_100425440(aplStack_58,acStack_28,auStack_88);
    if (iVar4 == 0) {
      if ((param_4 & 1) == 0) {
        uVar5 = func_0x0001015f0e20(acStack_28);
        FUN_10002b430(param_1,acStack_28,uVar5);
      }
      else {
        uStack_98 = 2;
        put_cstring_cp(param_1,auStack_88[0],acStack_28,0xffffffffffffffff);
      }
    }
    else if (iVar4 != 1) {
      if ((param_4 & 1) == 0) break;
      uVar9 = param_1[1] + 0xf;
      if (param_1[1] == 0) {
        uVar9 = 0x10;
      }
      if ((ulonglong)param_1[2] < uVar9) {
        uVar5 = qvector_reserve(param_1,*param_1,uVar9,1);
        *param_1 = uVar5;
      }
      pcVar6 = (char *)func_0x0001015f0dd2(acStack_28,0);
      for (pcVar8 = acStack_28; (pcVar8 < pcVar6 && (*pcVar8 != '\0')); pcVar8 = pcVar8 + 1) {
        FUN_10002b590(param_1,&UNK_10198c244,*pcVar8);
      }
    }
    cVar3 = (**(code **)(*aplStack_58[0] + 8))();
  }
  FUN_1015efaf0(uStack_20 ^ (ulonglong)auStack_b8);
  return;
}

