// requested: apply_named_type
// resolved: apply_named_type @ 100270880


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined1 apply_named_type(longlong param_1,longlong param_2)

{
  undefined8 *puVar1;
  char cVar2;
  byte bVar3;
  undefined1 uVar4;
  uint uVar5;
  ulonglong uVar6;
  uint uVar7;
  undefined8 uStackX_10;
  
                    /* 0x270880  58  apply_named_type */
  puVar1 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  if ((param_1 == -1) || (param_2 == 0)) {
    return 0;
  }
  uVar6 = FUN_10006d8f0(puVar1,param_1,4);
  uVar7 = (uint)uVar6 & 0x600;
  if (uVar7 == 0x200) {
    return 0;
  }
  if ((_debug & 0x4000) != 0) {
    FUN_10004bc80(&UNK_1019b3238,param_1,param_2);
  }
  cVar2 = FUN_10026eba0(*puVar1,param_1,param_2);
  if (cVar2 != '\0') {
    return 1;
  }
  uStackX_10 = 0;
  cVar2 = FUN_100267b70(*puVar1,&uStackX_10,param_2,0);
  if (((cVar2 == '\0') &&
      ((cVar2 = is_spec_ea(param_1), cVar2 == '\0' ||
       (cVar2 = FUN_100267b70(*puVar1,&uStackX_10,param_2,8), cVar2 == '\0')))) ||
     (bVar3 = get_tinfo_property(uStackX_10,2), (bVar3 & 0x3f) == 0x2d)) goto code_r0x000100263c56;
  if ((uVar6 & 0x600) != 0) {
    uVar5 = get_tinfo_property(uStackX_10,2);
    if (((uVar5 & 0xf) == 0xc) != (uVar7 == 0x600)) {
      if ((uVar5 & 0xf) == 0xc) {
        cVar2 = FUN_1001da1c0(*puVar1,3,4);
        if (cVar2 == '\0') {
          cVar2 = func_0x0001000707f0(uVar6);
        }
        else {
          cVar2 = func_0x00010004bc00();
        }
        if (cVar2 != '\0') {
          FUN_1000cd770(&uStackX_10,&uStackX_10,0,10);
          goto code_r0x000100263c20;
        }
      }
code_r0x000100263c56:
      uVar4 = 0;
      goto code_r0x000100263c58;
    }
  }
code_r0x000100263c20:
  FUN_10028a9e0(puVar1,0,&uStackX_10,param_2,0);
  uVar4 = FUN_100263ed0(puVar1,param_1,&uStackX_10,3);
code_r0x000100263c58:
  clear_tinfo_t(&uStackX_10);
  return uVar4;
}

