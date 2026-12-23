// requested: 0x10025afe0
// resolved: FUN_10025afe0 @ 10025afe0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined8
FUN_10025afe0(longlong *param_1,undefined8 param_2,longlong param_3,longlong param_4,ushort param_5,
             longlong param_6)

{
  undefined8 *puVar1;
  char cVar2;
  int iVar3;
  uint uVar4;
  longlong lVar5;
  undefined8 uVar6;
  longlong lVar7;
  longlong lVar8;
  ulonglong uVar9;
  undefined8 uVar10;
  ulonglong *puVar11;
  undefined *puVar12;
  ulonglong uVar13;
  ulonglong uVar14;
  undefined *puVar15;
  undefined8 uStackX_18;
  undefined *puStack_48;
  longlong lStack_40;
  undefined8 uStack_38;
  
  if (param_3 != 0) {
    puVar1 = *(undefined8 **)(*param_1 + 0x668);
    if ((param_4 == 0) || (lVar5 = func_0x0001015f0e20(param_4), lVar5 == 0)) {
      puVar1[0x120] = 0;
    }
    else {
      FUN_10002b4d0(puVar1 + 0x11f,param_4,lVar5);
    }
    *(ushort *)(puVar1 + 0x122) = param_5;
    *(byte *)(param_1 + 1) = (byte)(param_5 >> 7) & 1;
    if ((param_5 >> 9 & 1) != 0) {
      *(undefined1 *)(param_1 + 1) = 0;
    }
    (*_callui)(0x19);
    if (param_6 != 0) {
      if ((char)param_1[1] != '\0') {
        uStackX_18 = 0xffffffffffffffff;
        netnode_check(&uStackX_18,&UNK_1019b21c0,0,1);
        puVar12 = &UNK_10198c24b;
        if (*(longlong *)(param_6 + 0x10) != 0) {
          puVar12 = *(undefined **)(param_6 + 8);
        }
        uVar6 = func_0x0001003b49f0(puVar12);
        netnode_supset(uStackX_18,0,uVar6,0,0x53);
        puVar12 = &UNK_10198c24b;
        if (*(longlong *)(param_6 + 0x28) != 0) {
          puVar12 = *(undefined **)(param_6 + 0x20);
        }
        uVar6 = func_0x0001003b49f0(puVar12);
        netnode_supset(uStackX_18,1,uVar6,0,0x53);
        FUN_10025ca90(*param_1,param_3);
        uVar6 = func_0x0001003bf630(param_3);
        FUN_1001dea50(*param_1,0x5f,uVar6);
      }
      puVar12 = &UNK_10198c24b;
      if (*(longlong *)(param_6 + 0x28) != 0) {
        puVar12 = *(undefined **)(param_6 + 0x20);
      }
      puVar15 = &UNK_10198c24b;
      if (*(longlong *)(param_6 + 0x10) != 0) {
        puVar15 = *(undefined **)(param_6 + 8);
      }
      cVar2 = FUN_10025aa00(param_1,param_3,puVar15,puVar12);
      if (cVar2 != '\0') {
        lVar5 = *param_1;
        if ((char)param_1[1] != '\0') {
          uVar6 = getinf(0x13);
          FUN_1001dea50(*puVar1,0x15,uVar6);
          uVar6 = getinf(0x14);
          FUN_1001dea50(*puVar1,0x16,uVar6);
          lVar7 = getinf(0xf);
          if (lVar7 == -1) {
            uVar14 = 0xffffffffffffffff;
          }
          else {
            lVar7 = FUN_1001da070(*puVar1,0xf);
            uVar6 = FUN_1001da070(*puVar1,0xe);
            lVar8 = sel2para(uVar6);
            uVar13 = lVar7 + lVar8 * 0x10;
            uVar9 = uVar13;
            if (uVar13 == *(ulonglong *)(*param_1 + 0x5c0)) {
              uVar9 = 0xffffffffffffffff;
            }
            uVar14 = *(ulonglong *)(*param_1 + 0x5c0) & uVar13;
            if (uVar9 == 0xffffffffffffffff) {
              uVar14 = uVar13;
            }
          }
          FUN_1001dea50(*puVar1,0x10,uVar14);
          lVar7 = FUN_1001da070(*puVar1,0xf);
          if (lVar7 != -1) {
            lVar7 = FUN_1001da070(*puVar1,0xd);
            uVar9 = lVar7 * 0x10;
            uVar13 = uVar9;
            if (uVar9 == *(ulonglong *)(*param_1 + 0x5c0)) {
              uVar13 = 0xffffffffffffffff;
            }
            uVar14 = uVar9 & *(ulonglong *)(*param_1 + 0x5c0);
            if (uVar13 == 0xffffffffffffffff) {
              uVar14 = uVar9;
            }
            lVar7 = FUN_10013ab00(puVar1 + 0xa7,uVar14);
            if (lVar7 != 0) {
              uVar6 = *(undefined8 *)(lVar7 + 0x30);
              iVar3 = *(int *)(lVar5 + 0x3c4);
              uVar10 = FUN_1001da070(*puVar1,0x10);
              FUN_10010b770(puVar1,uVar10,iVar3 + 2,uVar6,4,1);
            }
          }
          lVar5 = FUN_1001da070(*puVar1,0xd);
          if (lVar5 != -1) {
            uVar6 = getinf(0xd);
            uVar6 = func_0x000100084320(uVar6);
            puVar11 = (ulonglong *)FUN_100081160(puVar1,uVar6);
            if ((puVar11 != (ulonglong *)0x0) &&
               ((uVar13 = getinf(0x10), uVar13 < *puVar11 || (puVar11[1] <= uVar13)))) {
              puStack_48 = (undefined *)0x0;
              lStack_40 = 0;
              uStack_38 = 0;
              lVar5 = FUN_100081190(puVar1,&puStack_48,puVar11);
              puVar12 = puStack_48;
              if (0 < lVar5) {
                puVar15 = &UNK_10198c24b;
                if (lStack_40 != 0) {
                  puVar15 = puStack_48;
                }
                iVar3 = func_0x0001015f0e32(puVar15,&UNK_1019acd68);
                if (iVar3 == 0) {
                  create_data(*puVar11,0,puVar11[1] - *puVar11,0xffffffffffffffff);
                  puVar12 = puStack_48;
                }
              }
              if (puVar12 != (undefined *)0x0) {
                lStack_40 = 0;
                func_0x0001003afc60(puVar12);
              }
            }
          }
          uVar13 = getinf(0x17);
          if (uVar13 < 0x20) {
            FUN_1001dea50(*puVar1,0x17,0x20);
          }
          iVar3 = FUN_1001da070(*puVar1,5);
          if (((((iVar3 == 10) || (iVar3 == 0xb)) || (iVar3 == 0x12)) || (iVar3 == 0x19)) &&
             ((cVar2 = FUN_1001da1c0(*puVar1,3,4), cVar2 == '\0' &&
              (cVar2 = FUN_1001da1c0(*puVar1,3,0x1000), cVar2 == '\0')))) {
            uVar13 = FUN_1001da070(*puVar1,0x37);
            FUN_1001dea50(*puVar1,0x37,uVar13 & 0xffffffffffffffef);
          }
          uVar4 = FUN_1001da070(*puVar1,10);
          if ((uVar4 >> 0x17 & 1) != 0) {
            func_0x000100229ac0();
          }
          FUN_100265920(*param_1);
          FUN_10025bd40();
          if (((param_5 & 1) != 0) && (uVar13 = FUN_1001da070(*puVar1,10), (uVar13 & 2) != 0)) {
            uVar6 = FUN_1001da070(*puVar1,0x14);
            uVar10 = FUN_1001da070(*puVar1,0x13);
            FUN_10025ba10(param_1,uVar10,uVar6);
          }
          lVar5 = FUN_100073ac0(puVar1,0);
          if (((lVar5 == -1) && (cVar2 = is_mapped(0), cVar2 == '\0')) &&
             (iVar3 = (*_callui)(0x3ec), iVar3 == 0)) {
            FUN_100258aa0(0x4db,param_2);
          }
        }
        *(undefined1 *)(param_1 + 1) = 0;
        *(uint *)(*param_1 + 0x48) = *(uint *)(*param_1 + 0x48) & 0xfffffffe;
        flush_buffers();
        return 1;
      }
    }
  }
  return 0;
}

