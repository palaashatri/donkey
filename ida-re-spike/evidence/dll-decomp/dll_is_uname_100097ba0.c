// requested: is_uname
// resolved: is_uname @ 100097ba0


ulonglong is_uname(char *param_1)

{
  char cVar1;
  bool bVar2;
  byte bVar3;
  int iVar4;
  ulonglong in_RAX;
  longlong lVar5;
  undefined2 extraout_var;
  longlong lVar6;
  ulonglong uVar7;
  char *pcStackX_8;
  
                    /* 0x97ba0  1034  is_uname */
  if (((param_1 != (char *)0x0) && (*param_1 != '\0')) &&
     ((lVar5 = get_ph(), (*(byte *)(lVar5 + 8) & 8) != 0 ||
      (in_RAX = str2reg(param_1), (int)in_RAX == -1)))) {
    bVar2 = true;
    cVar1 = *param_1;
    pcStackX_8 = param_1;
    while (cVar1 != '\0') {
      in_RAX = get_utf8_char(&pcStackX_8);
      iVar4 = (int)in_RAX;
      uVar7 = in_RAX & 0xffffffff;
      if (iVar4 == -1) goto code_r0x000100097cb9;
      if (bVar2) {
        FUN_100424680(uVar7);
        bVar3 = (char)extraout_var - 0xf;
        in_RAX = (ulonglong)CONCAT11((char)((ushort)extraout_var >> 8),bVar3);
        if (bVar3 < 3) goto code_r0x000100097cb9;
      }
      lVar5 = lRam0000000101fddb40;
      bVar2 = false;
      in_RAX = FUN_1001d24a0(lRam0000000101fddb40,2);
      if (iVar4 == 0) goto code_r0x000100097cb9;
      if ((*(longlong *)(in_RAX + 0x38) != 0) &&
         (lVar6 = rangeset_t_find_range(in_RAX + 0x30,uVar7), lVar6 == 0)) {
        in_RAX = FUN_1001d24a0(lVar5,4);
        if (*(longlong *)(in_RAX + 0x38) != 0) {
          lVar6 = rangeset_t_find_range(in_RAX + 0x30,uVar7);
          in_RAX = 0;
          if (lVar6 != 0) goto code_r0x000100097c9a;
        }
        if (*(longlong *)(lVar5 + 0xc0) == 0) goto code_r0x000100097cb9;
        lVar5 = rangeset_t_find_range(lVar5 + 0xb8,uVar7);
        in_RAX = 0;
        if (lVar5 == 0) goto code_r0x000100097cb9;
      }
code_r0x000100097c9a:
      cVar1 = *pcStackX_8;
    }
    in_RAX = FUN_100095910(param_1);
    if (in_RAX == 0) {
      return 1;
    }
  }
code_r0x000100097cb9:
  return in_RAX & 0xffffffffffffff00;
}

