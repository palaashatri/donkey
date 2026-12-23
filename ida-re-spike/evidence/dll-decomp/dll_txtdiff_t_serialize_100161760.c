// requested: txtdiff_t_serialize
// resolved: txtdiff_t_serialize @ 100161760


void txtdiff_t_serialize(longlong param_1,longlong *param_2)

{
  int iVar1;
  longlong lVar2;
  undefined8 *puVar3;
  undefined8 uVar4;
  longlong lVar5;
  int iVar6;
  longlong *plVar7;
  undefined *puVar8;
  undefined8 uVar9;
  longlong *plVar10;
  
  (**(code **)(*param_2 + 8))(param_2,0);
  plVar7 = *(longlong **)(param_1 + 0x38);
  uVar9 = 1;
  plVar10 = plVar7 + *(longlong *)(param_1 + 0x40) * 7;
  do {
    if (plVar7 == plVar10) {
                    /* WARNING: Could not recover jumptable at 0x00010015fc73. Too many branches */
                    /* WARNING: Treating indirect jump as call */
      (**(code **)(*param_2 + 8))(param_2,1);
      return;
    }
    iVar6 = 0;
    if (plVar7[1] != 0) {
      lVar5 = 0;
      do {
        (**(code **)(*param_2 + 8))(param_2,2,uVar9);
        uVar9 = 0;
        iVar1 = (int)plVar7[6];
        puVar3 = (undefined8 *)(*plVar7 + lVar5);
        if (iVar1 == 0) {
          puVar8 = &UNK_10198c24b;
          lVar2 = *param_2;
          if (puVar3[1] != 0) {
            puVar8 = (undefined *)*puVar3;
          }
          uVar4 = 3;
code_r0x00010015fc25:
          (**(code **)(lVar2 + 8))(param_2,uVar4,puVar8);
        }
        else {
          if (iVar1 == 1) {
            puVar8 = &UNK_10198c24b;
            lVar2 = *param_2;
            if (puVar3[1] != 0) {
              puVar8 = (undefined *)*puVar3;
            }
            uVar4 = 4;
            goto code_r0x00010015fc25;
          }
          if (iVar1 == 2) {
            puVar8 = &UNK_10198c24b;
            lVar2 = *param_2;
            if (puVar3[1] != 0) {
              puVar8 = (undefined *)*puVar3;
            }
            uVar4 = 5;
            goto code_r0x00010015fc25;
          }
          if (iVar1 == 3) {
            puVar8 = &UNK_10198c24b;
            if (puVar3[1] != 0) {
              puVar8 = (undefined *)*puVar3;
            }
            if (*(longlong *)(plVar7[3] + 8 + lVar5) == 0) {
              (**(code **)(*param_2 + 8))(param_2,6,&UNK_10198c24b);
            }
            else {
              (**(code **)(*param_2 + 8))(param_2,6,*(undefined8 *)(plVar7[3] + lVar5),puVar8);
            }
          }
        }
        iVar6 = iVar6 + 1;
        lVar5 = lVar5 + 0x18;
      } while ((ulonglong)(longlong)iVar6 < (ulonglong)plVar7[1]);
    }
    plVar7 = plVar7 + 7;
  } while( true );
}

