// requested: bookmarks_t_get_by_inode
// resolved: bookmarks_t_get_by_inode @ 100103760


uint bookmarks_t_get_by_inode(longlong param_1,longlong param_2,longlong param_3,undefined8 param_4)

{
  char cVar1;
  uint uVar2;
  longlong lVar3;
  uint uVar4;
  undefined8 uStackX_8;
  undefined8 uStack_48;
  undefined8 uStack_40;
  undefined8 uStack_38;
  undefined8 uStack_30;
  byte bStack_24;
  
                    /* 0x103760  103  bookmarks_t_get_by_inode */
  if (((param_1 != 0) && (*(longlong *)(param_1 + 0x28) != 0)) && (param_3 != -1)) {
    FUN_1000fa460(&uStack_48,**(undefined8 **)(lRam0000000101fddb40 + 0x668),param_1,param_4,0);
    if ((bStack_24 & 1) != 0) {
      uVar4 = 0;
      uStackX_8 = uStack_30;
      uVar2 = func_0x000100363820(&uStackX_8,uStack_48,1,0x41);
      if (uVar2 != 0) {
        do {
          cVar1 = FUN_1000fe1b0(uStack_48,param_1,uStack_30,uVar4);
          if ((cVar1 != '\0') &&
             (lVar3 = (**(code **)(**(longlong **)(param_1 + 0x28) + 8))
                                (*(longlong **)(param_1 + 0x28),uStack_38), lVar3 == param_3)) {
            if (param_2 != 0) {
              netnode_qsupstr(uStack_30,param_2,uVar4,0x52);
            }
            goto code_r0x000100103858;
          }
          uVar4 = uVar4 + 1;
        } while (uVar4 < uVar2);
      }
      uVar4 = 0xffffffff;
code_r0x000100103858:
      func_0x0001003afc60(uStack_40);
      return uVar4;
    }
    func_0x0001003afc60(uStack_40);
  }
  return 0xffffffff;
}

