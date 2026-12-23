// requested: get_idcv_class_name
// resolved: get_idcv_class_name @ 100346580


/* WARNING: Removing unreachable block (ram,0x0001003b409d) */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined8 get_idcv_class_name(undefined8 *param_1,char *param_2)

{
  longlong lVar1;
  longlong lVar2;
  longlong unaff_GS_OFFSET;
  
                    /* 0x346580  657  get_idcv_class_name */
  if ((param_2 == (char *)0x0) || (*param_2 != '\x05')) {
    *(undefined4 *)
     (*(longlong *)(*(longlong *)(unaff_GS_OFFSET + 0x58) + (ulonglong)__tls_index * 8) + 0x108) =
         0x5fc;
    return 0x5fc;
  }
  if (param_1 != (undefined8 *)0x0) {
    lVar1 = FUN_10034a590();
    if (param_1 != (undefined8 *)(lVar1 + 0x18)) {
      lVar2 = *(longlong *)(lVar1 + 0x20) + -1;
      if (*(longlong *)(lVar1 + 0x20) == 0) {
        lVar2 = 0;
      }
      if (lVar2 != 0) {
        FUN_10002b4d0(param_1,*(undefined8 *)(lVar1 + 0x18));
        return 0;
      }
      param_1[1] = 0;
    }
  }
  return 0;
}

