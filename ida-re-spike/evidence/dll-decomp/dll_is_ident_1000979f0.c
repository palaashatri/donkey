// requested: is_ident
// resolved: is_ident @ 1000979f0


undefined8 is_ident(char *param_1)

{
  char cVar1;
  bool bVar2;
  int iVar3;
  char extraout_var;
  longlong lVar4;
  longlong lVar5;
  char *pcStackX_8;
  
                    /* 0x979f0  1001  is_ident */
  if (((param_1 != (char *)0x0) && (*param_1 != '\0')) &&
     ((lVar4 = get_ph(), (*(byte *)(lVar4 + 8) & 8) != 0 || (iVar3 = str2reg(param_1), iVar3 == -1))
     )) {
    bVar2 = true;
    cVar1 = *param_1;
    pcStackX_8 = param_1;
    while( true ) {
      if (cVar1 == '\0') {
        return 1;
      }
      iVar3 = get_utf8_char(&pcStackX_8);
      if (iVar3 == -1) break;
      if ((bVar2) && (FUN_100424680(iVar3), (byte)(extraout_var - 0xfU) < 3)) {
        return 0;
      }
      lVar4 = lRam0000000101fddb40;
      bVar2 = false;
      lVar5 = FUN_1001d24a0(lRam0000000101fddb40,2);
      if (iVar3 == 0) {
        return 0;
      }
      if ((*(longlong *)(lVar5 + 0x38) != 0) &&
         (lVar5 = rangeset_t_find_range(lVar5 + 0x30,iVar3), lVar5 == 0)) {
        lVar5 = FUN_1001d24a0(lVar4,4);
        if ((*(longlong *)(lVar5 + 0x38) == 0) ||
           (lVar5 = rangeset_t_find_range(lVar5 + 0x30,iVar3), lVar5 == 0)) {
          if (*(longlong *)(lVar4 + 0xc0) == 0) {
            return 0;
          }
          lVar4 = rangeset_t_find_range(lVar4 + 0xb8,iVar3);
          if (lVar4 == 0) {
            return 0;
          }
        }
      }
      cVar1 = *pcStackX_8;
    }
  }
  return 0;
}

