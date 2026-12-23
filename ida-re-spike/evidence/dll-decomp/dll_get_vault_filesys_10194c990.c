// requested: get_vault_filesys
// resolved: get_vault_filesys @ 10194c990


undefined8 get_vault_filesys(undefined8 param_1,code *param_2,uint param_3,undefined8 param_4)

{
  undefined8 *puVar1;
  longlong lVar2;
  longlong *plVar3;
  undefined8 *puVar4;
  longlong lVar5;
  undefined1 auStack_30 [24];
  
                    /* 0x194c990  835  get_vault_filesys */
  plVar3 = (longlong *)FUN_101944b20(0x101ff58a0,auStack_30,param_1);
  lVar2 = *plVar3;
  if (*(longlong *)(lVar2 + 0x38) == 0) {
    if ((param_3 & 8) == 0) {
      puVar4 = (undefined8 *)FUN_1015ef998(0x20);
      if (puVar4 == (undefined8 *)0x0) {
        puVar4 = (undefined8 *)0x0;
      }
      else {
        puVar4[1] = 0;
        puVar4[2] = 0;
        puVar4[3] = 0;
        *puVar4 = &UNK_101e29360;
      }
    }
    else {
      puVar4 = (undefined8 *)FUN_1015ef998(0x98);
      if (puVar4 == (undefined8 *)0x0) {
        puVar4 = (undefined8 *)0x0;
      }
      else {
        puVar4[1] = 0;
        puVar4[2] = 0;
        puVar4[3] = 0;
        *puVar4 = &UNK_101e29458;
        puVar4[4] = 0;
        puVar1 = puVar4 + 5;
        *puVar1 = 0;
        puVar4[6] = 0;
        puVar4[7] = 0;
        FUN_10002b4d0(puVar1,&UNK_101e29634,6,param_4,puVar1);
        *(undefined4 *)(puVar4 + 8) = 7;
        *(undefined1 *)((longlong)puVar4 + 0x44) = 0;
        *(undefined4 *)(puVar4 + 9) = 0;
        puVar4[10] = 0;
        puVar4[0xb] = 0;
        lVar5 = FUN_1015ef998(0x40);
        *(longlong *)lVar5 = lVar5;
        *(longlong *)(lVar5 + 8) = lVar5;
        *(longlong *)(lVar5 + 0x10) = lVar5;
        *(undefined2 *)(lVar5 + 0x18) = 0x101;
        puVar4[10] = lVar5;
        puVar4[0xc] = 0;
        puVar4[0xd] = 0;
        puVar4[0xe] = 0;
        puVar4[0xf] = 0;
        puVar4[0x10] = 0;
        puVar4[0x11] = 0;
        puVar4[0x12] = 0;
      }
    }
    *(undefined8 **)(lVar2 + 0x38) = puVar4;
    if ((param_3 & 0x10) != 0) {
      FUN_101959c20(puVar4);
    }
    if (param_2 != (code *)0x0) {
      (*param_2)(*(undefined8 *)(lVar2 + 0x38));
    }
  }
  return *(undefined8 *)(lVar2 + 0x38);
}

