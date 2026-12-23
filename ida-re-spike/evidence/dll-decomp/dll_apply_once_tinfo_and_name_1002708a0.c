// requested: apply_once_tinfo_and_name
// resolved: apply_once_tinfo_and_name @ 1002708a0


bool apply_once_tinfo_and_name(ulonglong param_1,char *param_2,longlong param_3)

{
  longlong lVar1;
  char cVar2;
  byte bVar3;
  uint uVar4;
  uint uVar5;
  uint uVar6;
  longlong lVar7;
  bool bVar8;
  ulonglong uStackX_10;
  
                    /* 0x2708a0  59  apply_once_tinfo_and_name */
  lVar1 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  if (param_1 != 0xffffffffffffffff) {
    bVar8 = *param_2 != '\0';
    if (*param_2 != '\0') {
      uVar4 = func_0x00010006c820();
      uStackX_10 = 0;
      if (((uVar4 >> 0xb & 1) != 0) &&
         (cVar2 = FUN_1002038c0(lVar1,&uStackX_10,param_1), cVar2 != '\0')) {
        cVar2 = FUN_10026c460(&uStackX_10,param_2,1);
        if (cVar2 == '\0') {
          cVar2 = FUN_10026c460(param_2,&uStackX_10,1);
          if (cVar2 == '\0') {
            uVar5 = score_tinfo(&uStackX_10);
            uVar6 = score_tinfo(param_2);
            if ((uVar5 < uVar6) ||
               ((uVar5 == uVar6 &&
                (((uVar4 & 0xc2000000) == 0x40000000 ||
                 (((uVar4 & 0xc2000000) + 0x80000000 & 0xbfffffff) == 0)))))) {
              bVar8 = true;
            }
            else {
              bVar8 = false;
            }
          }
        }
        else {
          bVar8 = false;
        }
      }
      clear_tinfo_t(&uStackX_10);
    }
    uVar4 = FUN_10006d8f0(lVar1,param_1,4);
    if ((bVar8) && ((uVar4 & 0x600) != 0x200)) {
      uStackX_10 = 0;
      copy_tinfo_t(&uStackX_10,param_2);
      set_tinfo_property(&uStackX_10,6,0xc0);
      bVar3 = get_tinfo_property(uStackX_10,2);
      if (((bVar3 & 0xf) != 0xc) &&
         ((((lVar7 = FUN_10013ab00(lVar1 + 0x538,param_1), lVar7 != 0 &&
            (*(byte *)(lVar7 + 0x2a) != 0)) && ((*(byte *)(lVar7 + 0x2a) & 2) == 0)) &&
          ((char)uStackX_10 != '\0')))) {
        uStackX_10 = uStackX_10 | 0x40;
      }
      cVar2 = FUN_100263ed0(lVar1,param_1,&uStackX_10,2);
      if (cVar2 == '\0') {
        clear_tinfo_t(&uStackX_10);
        return false;
      }
      clear_tinfo_t(&uStackX_10);
    }
    if (param_3 == 0) {
      return true;
    }
    if (((uVar4 & 0xc000) != 0x4000) && (cVar2 = FUN_10026c640(param_3), cVar2 != '\0')) {
      bVar3 = get_tinfo_property(*(undefined8 *)param_2,2);
      if (((bVar3 & 0xf) == 0xc) &&
         (((*(byte *)(lRam0000000101fddb40 + 0x38c) & 8) != 0 && ((param_1 & 1) != 0)))) {
        param_1 = param_1 - 1;
      }
      cVar2 = FUN_100094aa0(lVar1,param_1,param_3,0x120);
      return cVar2 != '\0';
    }
  }
  return false;
}

