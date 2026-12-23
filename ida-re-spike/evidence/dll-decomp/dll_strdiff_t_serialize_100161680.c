// requested: strdiff_t_serialize
// resolved: strdiff_t_serialize @ 100161680


void strdiff_t_serialize(longlong param_1,longlong *param_2)

{
  int iVar1;
  longlong lVar2;
  undefined8 uVar3;
  undefined8 *puVar4;
  undefined8 *puVar5;
  undefined *puVar6;
  
                    /* 0x161680  1751  strdiff_t_serialize */
  (**(code **)(*param_2 + 8))(param_2,0);
  puVar4 = *(undefined8 **)(param_1 + 0x38);
  puVar5 = puVar4 + *(longlong *)(param_1 + 0x40) * 7;
  do {
    if (puVar4 == puVar5) {
                    /* WARNING: Could not recover jumptable at 0x000100161742. Too many branches */
                    /* WARNING: Treating indirect jump as call */
      (**(code **)(*param_2 + 8))(param_2,1);
      return;
    }
    iVar1 = *(int *)(puVar4 + 6);
    if (iVar1 == 0) {
      puVar6 = &UNK_10198c24b;
      lVar2 = *param_2;
      if (puVar4[1] != 0) {
        puVar6 = (undefined *)*puVar4;
      }
      uVar3 = 2;
code_r0x000100161714:
      (**(code **)(lVar2 + 8))(param_2,uVar3,puVar6);
    }
    else {
      if (iVar1 == 1) {
        puVar6 = &UNK_10198c24b;
        lVar2 = *param_2;
        if (puVar4[1] != 0) {
          puVar6 = (undefined *)*puVar4;
        }
        uVar3 = 3;
        goto code_r0x000100161714;
      }
      if (iVar1 == 2) {
        puVar6 = &UNK_10198c24b;
        lVar2 = *param_2;
        if (puVar4[1] != 0) {
          puVar6 = (undefined *)*puVar4;
        }
        uVar3 = 4;
        goto code_r0x000100161714;
      }
    }
    puVar4 = puVar4 + 7;
  } while( true );
}

