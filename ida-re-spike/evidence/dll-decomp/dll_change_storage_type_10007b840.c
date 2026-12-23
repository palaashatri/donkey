// requested: change_storage_type
// resolved: change_storage_type @ 10007b840


int change_storage_type(ulonglong param_1,ulonglong param_2,uint param_3)

{
  longlong *plVar1;
  undefined8 *puVar2;
  longlong *plVar3;
  char cVar4;
  uint uVar5;
  int iVar6;
  ulonglong uVar7;
  undefined8 *puVar8;
  undefined8 uStack_70;
  undefined8 uStack_68;
  undefined8 uStack_60;
  undefined8 uStack_58;
  undefined8 *puStack_50;
  longlong lStack_48;
  undefined8 uStack_40;
  undefined8 uStack_38;
  undefined4 uStack_30;
  
                    /* 0x7b840  161  change_storage_type */
  puVar2 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  uVar5 = FUN_10006d8f0(puVar2,param_1,4);
  if ((uVar5 & 0x600) != 0x200) {
    uVar7 = 0x100000000;
    if (*(int *)(puVar2[3] + 0x18) == 8) {
      uVar7 = 0xffffffffffffffff;
    }
    if ((uVar7 <= param_2) || (uVar5 = FUN_10006d8f0(puVar2,param_2,4), (uVar5 & 0x600) != 0x200)) {
      iVar6 = 0;
      puStack_50 = (undefined8 *)0x0;
      lStack_48 = 0;
      uStack_40 = 0;
      uStack_38 = 0;
      uStack_30 = 0xffffffff;
      if (param_1 < param_2) {
        uStack_70 = param_1;
        uStack_68 = param_2;
        puStack_50 = (undefined8 *)qvector_reserve(&puStack_50,0,1,0x10);
        puVar8 = puStack_50 + lStack_48 * 2;
        *(undefined4 *)puVar8 = (undefined4)uStack_70;
        *(undefined4 *)((longlong)puVar8 + 4) = uStack_70._4_4_;
        *(undefined4 *)(puVar8 + 1) = (undefined4)uStack_68;
        *(undefined4 *)((longlong)puVar8 + 0xc) = uStack_68._4_4_;
        lStack_48 = lStack_48 + 1;
      }
      rangeset_t_intersect(&puStack_50,puVar2 + 0x66);
      if ((param_3 & 0xffffff7f) == 0) {
        rangeset_t_intersect();
        if (puStack_50 != puStack_50 + lStack_48 * 2) {
          puVar8 = puStack_50;
          do {
            rangeset_t_sub(puVar2 + 0x70,puVar8);
            rangeset_t_sub(puVar2 + 0x66,puVar8);
            iVar6 = FUN_100072cb0(puVar2,puVar2 + 0x5f,puVar2 + 0x75,puVar8,
                                  ~(byte)(param_3 >> 7) & 1);
            rangeset_t_add(puVar2 + 0x70,puVar8);
            if (iVar6 != 0) {
              rangeset_t_add(puVar2 + 0x66,puVar8);
              break;
            }
            FUN_100076aa0(puVar2,*puVar8,puVar8[1]);
            FUN_1000791c0(puVar2);
            puVar8 = puVar8 + 2;
          } while (puVar8 != puStack_50 + lStack_48 * 2);
        }
      }
      else {
        rangeset_t_sub2(&puStack_50,puVar2 + 0x70);
        puVar8 = puStack_50;
        if (puStack_50 != puStack_50 + lStack_48 * 2) {
          do {
            uStack_70 = 0;
            uStack_68 = 0;
            uStack_70 = FUN_1015ef998(0x38);
            *(ulonglong *)uStack_70 = uStack_70;
            *(ulonglong *)(uStack_70 + 8) = uStack_70;
            *(ulonglong *)(uStack_70 + 0x10) = uStack_70;
            *(undefined2 *)(uStack_70 + 0x18) = 0x101;
            FUN_100067730(puVar2,&uStack_70,puVar8,1);
            iVar6 = FUN_10006aa80(puVar2[99],*puVar8,puVar8[1]);
            if (iVar6 != 0) {
              cVar4 = *(char *)((longlong)*(longlong **)(uStack_70 + 8) + 0x19);
              plVar3 = *(longlong **)(uStack_70 + 8);
              while (cVar4 == '\0') {
                FUN_100060fa0(&uStack_70,&uStack_70,plVar3[2]);
                plVar1 = (longlong *)*plVar3;
                func_0x0001015ef9d4(plVar3,0x38);
                plVar3 = plVar1;
                cVar4 = *(char *)((longlong)plVar1 + 0x19);
              }
              func_0x0001015ef9d4(uStack_70,0x38);
              break;
            }
            FUN_100065b50(puVar2,puVar2 + 0x5f,&uStack_70,0x9f);
            uStack_60 = *puVar8;
            uStack_58 = puVar8[1];
            cVar4 = rangeset_t_add(puVar2 + 0x70,&uStack_60);
            if (cVar4 != '\0') {
              puVar2[0x7b] = 0xffffffffffffffff;
              *(undefined1 *)(puVar2 + 0x7a) = 1;
            }
            cVar4 = *(char *)((longlong)*(longlong **)(uStack_70 + 8) + 0x19);
            plVar3 = *(longlong **)(uStack_70 + 8);
            while (cVar4 == '\0') {
              FUN_100060fa0(&uStack_70,&uStack_70,plVar3[2]);
              plVar1 = (longlong *)*plVar3;
              func_0x0001015ef9d4(plVar3,0x38);
              plVar3 = plVar1;
              cVar4 = *(char *)((longlong)plVar1 + 0x19);
            }
            func_0x0001015ef9d4(uStack_70,0x38);
            puVar8 = puVar8 + 2;
          } while (puVar8 != puStack_50 + lStack_48 * 2);
        }
      }
      if (lStack_48 != 0) {
        *(undefined1 *)(puVar2 + 0x7a) = 1;
        puVar2[100] = 0xffffffffffffffff;
        if (*(char *)(puVar2 + 0x62) != '\0') {
          FUN_10007aeb0(puVar2);
          FUN_10042a4e0(puVar2[99]);
          FUN_100141090(*puVar2);
          FUN_10042a4e0(puVar2[0xf2]);
        }
      }
      if (puStack_50 != (undefined8 *)0x0) {
        lStack_48 = 0;
        func_0x0001003afc60();
      }
      return iVar6;
    }
  }
  return 0x5f8;
}

