// keyword: loader  string: 0x1403c46b8
// function: 14016a920
// decoded function: FUN_14016a920


/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */

void FUN_14016a920(QWidget *param_1)

{
  bool bVar1;
  bool bVar2;
  int iVar3;
  uint uVar4;
  longlong lVar5;
  size_t _Size;
  undefined **ppuVar6;
  int *piVar7;
  longlong lVar8;
  undefined **_Str1;
  char *pcVar9;
  undefined **_Str1_00;
  undefined1 auStack_78 [32];
  undefined **ppuStack_58;
  longlong lStack_50;
  undefined8 uStack_48;
  char acStack_40 [16];
  ulonglong uStack_30;
  
  uStack_30 = DAT_140616640 ^ (ulonglong)auStack_78;
  lVar5 = FUN_14015a890(*(undefined8 *)(param_1 + 0x48));
  ppuVar6 = (undefined **)0x0;
  bVar2 = false;
  _Str1_00 = &PTR_14038bf10;
  if (lVar5 != 0) {
    _Str1 = &PTR_14038bf10;
    if (*(longlong *)(lVar5 + 0x38) != 0) {
      _Str1 = *(undefined ***)(lVar5 + 0x30);
    }
    lVar5 = getinf_buf(1,acStack_40,0x10);
    if (lVar5 == 0) {
      acStack_40[0] = '\0';
    }
    uStack_48 = 0;
    ppuStack_58 = (undefined **)0x0;
    lStack_50 = 0;
    _Size = strlen(acStack_40);
    lVar5 = _Size + 1;
    if (lVar5 != 0) {
      ppuVar6 = (undefined **)qvector_reserve(&ppuStack_58,0,lVar5,1);
      ppuStack_58 = ppuVar6;
    }
    lStack_50 = lVar5;
    memmove(ppuVar6,acStack_40,_Size);
    *(undefined1 *)((longlong)ppuStack_58 + _Size) = 0;
    ppuVar6 = &PTR_14038bf10;
    if (lStack_50 != 0) {
      ppuVar6 = ppuStack_58;
    }
    iVar3 = _stricmp((char *)_Str1,(char *)ppuVar6);
    if (ppuStack_58 != (undefined **)0x0) {
      lStack_50 = 0;
      qfree();
    }
    if (iVar3 != 0) {
      iVar3 = FUN_140025640(1,"Do you want to change the processor type to %s?",_Str1);
      if (iVar3 == 1) {
        FUN_14016c840(param_1,3);
      }
      else if (iVar3 == -1) {
        return;
      }
    }
  }
  piVar7 = (int *)QT::QAbstractItemView::currentIndex
                            (*(QAbstractItemView **)(*(longlong *)(param_1 + 0x40) + 0x10));
  iVar3 = *piVar7;
  lVar5 = (longlong)iVar3;
  uVar4 = getinf(5);
  if ((iVar3 < 0) || (*(longlong *)(param_1 + 0x68) <= lVar5)) {
    if ((uVar4 == 0x11) || ((uVar4 == 2 || (iVar3 != 0)))) {
      uVar4 = 2;
    }
  }
  else {
    lVar8 = FUN_140169290(param_1 + 0x58,lVar5);
    if ((*(int **)(param_1 + 0x58) == (int *)0x0) || (1 < **(int **)(param_1 + 0x58))) {
      FUN_14016bc50(param_1 + 0x58,0,0,0);
    }
    if (*(int *)(lVar5 * 0x60 + 0x50 + *(longlong *)(param_1 + 0x60)) == 1) {
      uVar4 = 0x11;
    }
    else {
      lVar5 = FUN_140169290(param_1 + 0x58,lVar5);
      uVar4 = *(uint *)(lVar5 + 0x50);
    }
    if (lVar8 != 0) {
      if (*(longlong *)(lVar8 + 0x28) != 0) {
        _Str1_00 = *(undefined ***)(lVar8 + 0x20);
      }
      iVar3 = strcmp((char *)_Str1_00,"Dump file");
      if (iVar3 == 0) {
        bVar1 = true;
        goto LAB_14016ab1c;
      }
    }
  }
  bVar1 = false;
LAB_14016ab1c:
  if (((uVar4 < 0xe) && ((0x2024U >> (uVar4 & 0x1f) & 1) != 0)) || (bVar1)) {
    bVar2 = true;
  }
  pcVar9 = "LoadDialog_preferences_for_known_loaders";
  if (bVar2) {
    pcVar9 = "LoadDialog_preferences_for_binaries";
  }
  iVar3 = QT::QWidget::width(param_1);
  reg_int_op("width",1,iVar3,pcVar9);
  iVar3 = QT::QWidget::height(param_1);
  reg_int_op("height",1,iVar3,pcVar9);
  (**(code **)(*(longlong *)param_1 + 0x178))(param_1,1);
  return;
}

