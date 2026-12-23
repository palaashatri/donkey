// requested: 0x180004210
// resolved: FUN_180004210 @ 180004210


undefined1
FUN_180004210(longlong *param_1,char *param_2,undefined8 param_3,char *param_4,longlong *param_5)

{
  bool bVar1;
  undefined1 uVar2;
  undefined4 uVar3;
  int iVar4;
  longlong lVar5;
  undefined8 uVar6;
  size_t sVar7;
  undefined1 *puVar8;
  void *_Dst;
  longlong lVar9;
  ulonglong uVar10;
  undefined8 in_stack_ffffffffffffff68;
  undefined4 uVar11;
  undefined1 *local_88;
  ulonglong local_80;
  ulonglong local_78;
  undefined1 *local_70;
  ulonglong local_68;
  ulonglong local_60;
  void *local_58;
  longlong lStack_50;
  undefined8 local_48;
  undefined8 local_40;
  
  uVar11 = (undefined4)((ulonglong)in_stack_ffffffffffffff68 >> 0x20);
  uVar3 = (**(code **)(DAT_180020328 + 0x230))();
  lVar5 = (**(code **)(DAT_180020328 + 0x248))("__main__");
  if (lVar5 == 0) {
    uVar6 = 0;
  }
  else {
    uVar6 = (**(code **)(DAT_180020328 + 0x2d0))(lVar5);
  }
  bVar1 = false;
  local_70 = (undefined1 *)0x0;
  local_68 = 0;
  local_60 = 0;
  if (param_4 != (char *)0x0) {
    sVar7 = strlen(param_4);
    lVar5 = sVar7 + 1;
    puVar8 = (undefined1 *)0x0;
    if (lVar5 != 0) {
      puVar8 = (undefined1 *)qvector_reserve(&local_70,0,lVar5,1);
      local_70 = puVar8;
    }
    local_68 = lVar5;
    memmove(puVar8,param_4,sVar7);
    local_70[sVar7] = 0;
  }
  sVar7 = local_68 - 1;
  if (local_68 == 0) {
    sVar7 = 0;
  }
  uVar10 = sVar7 + 0x19;
  if (local_60 < uVar10) {
    local_70 = (undefined1 *)qvector_reserve(&local_70,local_70,uVar10,1);
  }
  local_70[sVar7 + 0x18] = 0;
  local_68 = uVar10;
  if (sVar7 != 0) {
    memmove(local_70 + 0x18,local_70,sVar7);
  }
  memmove(local_70,"# -*- coding: UTF-8 -*-\n",0x18);
  puVar8 = &DAT_18001a5ea;
  if (local_68 != 0) {
    puVar8 = local_70;
  }
  lVar5 = (**(code **)(DAT_180020328 + 1000))(puVar8,"<string>",0x102,0,CONCAT44(uVar11,0xffffffff))
  ;
  if (lVar5 == 0) {
    if ((param_5 != (longlong *)0x0) && (*param_5 != 0)) {
      param_5[1] = 0;
      qfree();
      *param_5 = 0;
      param_5[2] = 0;
    }
    lVar5 = (**(code **)(DAT_180020328 + 0x1c0))();
    if (lVar5 != 0) {
      PyW_GetError(param_5,'\x01');
    }
    local_88 = (undefined1 *)0x0;
    local_80 = 0;
    local_78 = 0;
    local_58 = (void *)0x0;
    lStack_50 = 0;
    local_48 = 0;
    if (param_4 != (char *)0x0) {
      sVar7 = strlen(param_4);
      lVar5 = sVar7 + 1;
      _Dst = (void *)0x0;
      if (lVar5 != 0) {
        _Dst = (void *)qvector_reserve(&local_58,0,lVar5,1);
        local_58 = _Dst;
      }
      lStack_50 = lVar5;
      memmove(_Dst,param_4,sVar7);
      *(undefined1 *)((longlong)local_58 + sVar7) = 0;
    }
    FUN_18000e470((longlong *)&local_88,&local_58,param_2);
    if (local_58 != (void *)0x0) {
      lStack_50 = 0;
      qfree();
    }
    sVar7 = local_80 - 1;
    if (local_80 == 0) {
      sVar7 = 0;
    }
    uVar10 = sVar7 + 0x19;
    if (local_78 < uVar10) {
      local_88 = (undefined1 *)qvector_reserve(&local_88,local_88,uVar10,1);
    }
    local_88[sVar7 + 0x18] = 0;
    local_80 = uVar10;
    if (sVar7 != 0) {
      memmove(local_88 + 0x18,local_88,sVar7);
    }
    memmove(local_88,"# -*- coding: UTF-8 -*-\n",0x18);
    puVar8 = &DAT_18001a5ea;
    if (local_80 != 0) {
      puVar8 = local_88;
    }
    lVar5 = (**(code **)(DAT_180020328 + 1000))(puVar8,"<string>",0x101,0,0xffffffff);
    if (lVar5 != 0) {
      bVar1 = true;
      if (local_88 != (undefined1 *)0x0) {
        local_80 = 0;
        qfree();
        local_88 = (undefined1 *)0x0;
        local_78 = 0;
      }
      goto LAB_180004595;
    }
    if ((param_5 != (longlong *)0x0) && (*param_5 != 0)) {
      param_5[1] = 0;
      qfree();
      *param_5 = 0;
      param_5[2] = 0;
    }
    lVar5 = (**(code **)(DAT_180020328 + 0x1c0))();
    if (lVar5 != 0) {
      PyW_GetError(param_5,'\x01');
    }
    if (local_88 != (undefined1 *)0x0) {
      local_80 = 0;
      qfree();
    }
  }
  else {
LAB_180004595:
    lVar9 = (*(code *)param_1[0x45])(lVar5,uVar6);
    if (lVar9 != 0) {
      iVar4 = (**(code **)(DAT_180020328 + 0x1a0))(uVar6,param_2,lVar9);
      (**(code **)(DAT_180020328 + 0x3f0))(lVar9);
      if (iVar4 == 0) {
        if (bVar1) {
          local_58 = (void *)CONCAT71(local_58._1_7_,2);
          local_48 = 0;
          local_40 = 0;
          lStack_50 = 0;
          uVar10 = FUN_1800035a0(param_1,(undefined1 *)&local_58,param_2,0,0,param_5);
          uVar2 = (undefined1)uVar10;
          free_idcv(&local_58);
        }
        else {
          uVar2 = 1;
        }
        goto LAB_180004690;
      }
    }
    if ((param_5 != (longlong *)0x0) && (*param_5 != 0)) {
      param_5[1] = 0;
      qfree();
      *param_5 = 0;
      param_5[2] = 0;
    }
    lVar9 = (**(code **)(DAT_180020328 + 0x1c0))();
    if (lVar9 != 0) {
      PyW_GetError(param_5,'\x01');
    }
    if (lVar5 != 0) {
      (**(code **)(DAT_180020328 + 0x3f0))(lVar5);
    }
  }
  uVar2 = 0;
LAB_180004690:
  if (local_70 != (undefined1 *)0x0) {
    local_68 = 0;
    qfree();
    local_70 = (undefined1 *)0x0;
    local_60 = 0;
  }
  (**(code **)(DAT_180020328 + 0x240))(uVar3);
  return uVar2;
}

