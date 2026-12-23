// requested: idcv_object
// resolved: idcv_object @ 100346f70


/* WARNING: Removing unreachable block (ram,0x0001003b409d) */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined8 idcv_object(undefined1 *param_1,longlong param_2)

{
  longlong lVar1;
  undefined8 uVar2;
  longlong unaff_GS_OFFSET;
  
                    /* 0x346f70  929  idcv_object */
  if (param_1 == (undefined1 *)0x0) {
    *(undefined4 *)
     (*(longlong *)(*(longlong *)(unaff_GS_OFFSET + 0x58) + (ulonglong)__tls_index * 8) + 0x108) =
         0x5fc;
    return 0x5fc;
  }
  free_idcv();
  *param_1 = 5;
  lVar1 = FUN_1015ef998(0x18);
  uVar2 = 0;
  if (lVar1 != 0) {
    if (param_2 == 0) {
      uVar2 = FUN_100348ac0(lVar1,0);
    }
    else {
      uVar2 = FUN_100348ac0(lVar1,*(undefined4 *)(param_2 + 0x14));
    }
  }
  *(undefined8 *)(param_1 + 8) = uVar2;
  return 0;
}

