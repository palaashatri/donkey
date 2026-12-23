// requested: hvui_get_idaexe_path
// resolved: hvui_get_idaexe_path @ 10194ebf0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void hvui_get_idaexe_path(undefined8 param_1,undefined *param_2)

{
  longlong lVar1;
  longlong lVar2;
  undefined *puVar3;
  longlong lVar4;
  undefined *puVar5;
  undefined1 auStack_198 [32];
  undefined8 uStack_178;
  undefined *puStack_168;
  longlong lStack_160;
  undefined8 uStack_158;
  longlong lStack_150;
  longlong lStack_148;
  undefined8 uStack_140;
  undefined1 auStack_138 [272];
  ulonglong uStack_28;
  
                    /* 0x194ebf0  898  hvui_get_idaexe_path */
  uStack_28 = _DAT_101fb7140 ^ (ulonglong)auStack_198;
  puVar5 = &UNK_101990360;
  if (param_2 != (undefined *)0x0) {
    puVar5 = param_2;
  }
  puStack_168 = (undefined *)0x0;
  lStack_160 = 0;
  uStack_158 = 0;
  if (puVar5 != (undefined *)0x0) {
    lVar2 = func_0x0001015f0e20(puVar5);
    lVar1 = lVar2 + 1;
    puVar3 = (undefined *)0x0;
    if (lVar1 != 0) {
      puVar3 = (undefined *)qvector_reserve(&puStack_168,0,lVar1,1);
      puStack_168 = puVar3;
    }
    lStack_160 = lVar1;
    func_0x0001015f0dc6(puVar3,puVar5,lVar2);
    puStack_168[lVar2] = 0;
  }
  puVar5 = &UNK_10198c24b;
  if (lStack_160 != 0) {
    puVar5 = puStack_168;
  }
  uStack_178 = 0;
  qmakepath(auStack_138,0x104,&UNK_101e2a108,puVar5);
  lStack_150 = 0;
  lStack_148 = 0;
  uStack_140 = 0;
  lVar2 = func_0x0001015f0e20(auStack_138);
  lVar1 = lVar2 + 1;
  lVar4 = 0;
  if (lVar1 != 0) {
    lVar4 = qvector_reserve(&lStack_150,0,lVar1,1);
    lStack_150 = lVar4;
  }
  lStack_148 = lVar1;
  func_0x0001015f0dc6(lVar4,auStack_138,lVar2);
  *(undefined1 *)(lStack_150 + lVar2) = 0;
  FUN_10004c400(param_1,&lStack_150);
  if (lStack_150 != 0) {
    lStack_148 = 0;
    func_0x0001003afc60();
  }
  if (puStack_168 != (undefined *)0x0) {
    lStack_160 = 0;
    func_0x0001003afc60();
  }
  FUN_1015efaf0(uStack_28 ^ (ulonglong)auStack_198);
  return;
}

