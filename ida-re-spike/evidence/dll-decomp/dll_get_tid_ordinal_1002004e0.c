// requested: get_tid_ordinal
// resolved: get_tid_ordinal @ 1002004e0


/* WARNING: Removing unreachable block (ram,0x0001001f8b71) */
/* WARNING: Removing unreachable block (ram,0x0001001f8b6a) */
/* WARNING: Removing unreachable block (ram,0x0001001f8b75) */
/* WARNING: Removing unreachable block (ram,0x0001001f8b8b) */
/* WARNING: Removing unreachable block (ram,0x0001001f8b90) */
/* WARNING: Removing unreachable block (ram,0x0001001f8ba9) */
/* WARNING: Removing unreachable block (ram,0x0001001f8bae) */
/* WARNING: Removing unreachable block (ram,0x0001001f8bc2) */
/* WARNING: Removing unreachable block (ram,0x0001001f8bd9) */
/* WARNING: Removing unreachable block (ram,0x0001001f8bde) */
/* WARNING: Removing unreachable block (ram,0x0001001f8bf7) */
/* WARNING: Removing unreachable block (ram,0x0001001f8bfa) */
/* WARNING: Removing unreachable block (ram,0x0001001f8bfc) */

int get_tid_ordinal(undefined8 param_1)

{
  longlong lVar1;
  undefined *puVar2;
  char cVar3;
  int iVar4;
  longlong lVar5;
  undefined *puVar6;
  bool bVar7;
  undefined8 uStack_70;
  undefined8 auStack_68 [4];
  undefined *puStack_48;
  longlong lStack_40;
  undefined8 uStack_38;
  
                    /* 0x2004e0  811  get_tid_ordinal */
  lVar1 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  puStack_48 = (undefined *)0x0;
  lStack_40 = 0;
  uStack_38 = 0;
  cVar3 = FUN_1001ff690(lVar1,&puStack_48,param_1);
  puVar2 = puStack_48;
  iVar4 = 0;
  if (cVar3 != '\0') {
    bVar7 = lStack_40 != 0;
    puVar6 = &UNK_10198c24b;
    if (lStack_40 != 0) {
      puVar6 = puStack_48;
    }
    iVar4 = FUN_10027ca50(lVar1,*(undefined8 *)(lVar1 + 8),puVar6);
    if (iVar4 == 0) {
      uStack_70 = 0;
      puVar6 = &UNK_10198c24b;
      if (bVar7) {
        puVar6 = puVar2;
      }
      lVar5 = FUN_1001f8c40(*(undefined8 *)(lRam0000000101fddb40 + 0x668),&uStack_70,0,puVar6);
      if (lVar5 == -1) {
        puVar6 = &UNK_10198c24b;
        if (bVar7) {
          puVar6 = puVar2;
        }
        iVar4 = FUN_1001f8680(lVar1,puVar6,0,0);
      }
      else {
        iVar4 = get_tinfo_property(uStack_70,7);
      }
      if (iVar4 == 0) {
        clear_tinfo_t(&uStack_70);
        iVar4 = 0;
        goto code_r0x0001001f8c0a;
      }
      clear_tinfo_t(&uStack_70);
    }
    auStack_68[0] = 0;
    clear_tinfo_t(auStack_68);
  }
code_r0x0001001f8c0a:
  if (puVar2 != (undefined *)0x0) {
    func_0x0001003afc60(puVar2);
  }
  return iVar4;
}

