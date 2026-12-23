// keyword: hexrays  string: 0x1403cdc00
// function: 14019f200
// decoded function: FUN_14019f200


ulonglong FUN_14019f200(longlong param_1)

{
  int iVar1;
  longlong lVar2;
  char *_Str1;
  undefined4 extraout_var;
  undefined4 extraout_var_00;
  undefined4 extraout_var_01;
  undefined4 extraout_var_02;
  ulonglong uVar3;
  
  lVar2 = FUN_14009bc00(param_1 + 0x180);
  _Str1 = (char *)(**(code **)(**(longlong **)(lVar2 + 0x28) + 0x78))();
  iVar1 = strcmp(_Str1,"simpleline_place_t");
  uVar3 = CONCAT44(extraout_var,iVar1);
  if (iVar1 != 0) {
    iVar1 = strcmp(_Str1,"srcdbg_place_t");
    uVar3 = CONCAT44(extraout_var_00,iVar1);
    if (iVar1 != 0) {
      iVar1 = strcmp(_Str1,"hexrays_place_t");
      uVar3 = CONCAT44(extraout_var_01,iVar1);
      if (iVar1 != 0) {
        iVar1 = strcmp(_Str1,"mbui_place_t");
        uVar3 = CONCAT44(extraout_var_02,iVar1);
        if (iVar1 != 0) {
          return uVar3 & 0xffffffffffffff00;
        }
      }
    }
  }
  return CONCAT71((int7)(uVar3 >> 8),1);
}

