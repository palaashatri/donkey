// requested: get_tinfo_by_edm_name
// resolved: get_tinfo_by_edm_name @ 100200500


ulonglong get_tinfo_by_edm_name(undefined8 *param_1,longlong param_2,undefined8 param_3)

{
  ulonglong uVar1;
  undefined8 uVar2;
  longlong lVar3;
  char cVar4;
  byte bVar5;
  int iVar6;
  undefined8 *puVar7;
  undefined *puVar8;
  ulonglong uVar9;
  undefined8 uStackX_10;
  char *apcStackX_18 [2];
  undefined *puStack_68;
  longlong lStack_60;
  undefined8 uStack_58;
  longlong lStack_50;
  undefined *puStack_48;
  undefined2 uStack_40;
  
                    /* 0x200500  815  get_tinfo_by_edm_name */
  lVar3 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  if (param_2 == 0) {
    param_2 = *(longlong *)(lVar3 + 8);
  }
  if (param_1 != (undefined8 *)0x0) {
    clear_tinfo_t(param_1);
  }
  uStackX_10 = 0;
  puStack_68 = (undefined *)0x0;
  lStack_60 = 0;
  uStack_58 = 0;
  iVar6 = FUN_10027c340(lVar3,param_2,param_3,2,apcStackX_18,0,0,0,0,0);
  if ((iVar6 != 0) &&
     (cVar4 = *apcStackX_18[0], apcStackX_18[0] = apcStackX_18[0] + 1, cVar4 == '=')) {
    cVar4 = FUN_10018eec0(&puStack_68,apcStackX_18);
    if (cVar4 != '\0') {
      if (lStack_60 == 0) {
        puVar8 = &UNK_10198c24b;
      }
      else {
        puVar8 = puStack_68;
        if (puStack_68 == (undefined *)0x0) goto code_r0x0001001f8da5;
      }
      uStack_40 = 0x100;
      puStack_48 = puVar8;
      if (param_2 == 0) {
        lStack_50 = get_idati();
      }
      else {
        lStack_50 = param_2;
      }
      cVar4 = create_tinfo(&uStackX_10,0x3d,0x3d,&lStack_50);
      if (cVar4 != '\0') {
        bVar5 = get_tinfo_property(uStackX_10,2);
        if ((bVar5 & 0x3f) == 0x2d) {
          puVar7 = (undefined8 *)get_tinfo_property(uStackX_10,0x136);
          uVar9 = 0;
          uVar1 = puVar7[1];
          if (uVar1 != 0) {
            puVar7 = (undefined8 *)*puVar7;
            do {
              puVar8 = &UNK_10198c24b;
              if (puVar7[1] != 0) {
                puVar8 = (undefined *)*puVar7;
              }
              iVar6 = func_0x0001015f0e32(puVar8,param_3);
              if (iVar6 == 0) {
                if (param_1 != (undefined8 *)0x0) {
                  uVar2 = *param_1;
                  *param_1 = uStackX_10;
                  uStackX_10 = uVar2;
                }
                goto code_r0x0001001f8dac;
              }
              uVar9 = uVar9 + 1;
              puVar7 = puVar7 + 7;
            } while (uVar9 < uVar1);
          }
        }
      }
    }
  }
code_r0x0001001f8da5:
  uVar9 = 0xffffffffffffffff;
code_r0x0001001f8dac:
  if (puStack_68 != (undefined *)0x0) {
    lStack_60 = 0;
    func_0x0001003afc60();
    puStack_68 = (undefined *)0x0;
    uStack_58 = 0;
  }
  clear_tinfo_t(&uStackX_10);
  return uVar9;
}

