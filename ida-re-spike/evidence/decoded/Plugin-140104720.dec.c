// keyword: Plugin  string: 0x1403b6fc8
// function: 140104720
// decoded function: FUN_140104720


void FUN_140104720(QSplitter *param_1)

{
  ulonglong uVar1;
  longlong lVar2;
  longlong *plVar3;
  int iVar4;
  longlong lVar5;
  QWidget *pQVar6;
  char *pcVar7;
  size_t sVar8;
  QString *this;
  longlong lVar9;
  undefined8 uVar10;
  QHBoxLayout *this_00;
  undefined8 uVar11;
  byte bVar12;
  code *pcVar13;
  undefined **ppuVar14;
  ulonglong uVar15;
  undefined1 auStackX_8 [8];
  longlong lStackX_10;
  QHBoxLayout *pQStackX_18;
  undefined8 uStack_88;
  undefined8 uStack_80;
  undefined **ppuStack_70;
  ulonglong uStack_68;
  ulonglong uStack_60;
  QString aQStack_58 [32];
  
  lVar5 = FUN_140106310();
  lVar9 = 0;
  if ((lVar5 != 0) && (lVar5 = *(longlong *)(lVar5 + 0x70), lVar9 = 0, lVar5 != 0)) {
    if (*(int *)(param_1 + 0x40) == 0) {
      lVar9 = *(longlong *)(lVar5 + 0x38);
    }
    else if (*(int *)(param_1 + 0x40) == 1) {
      lVar9 = *(longlong *)(lVar5 + 0x40);
    }
    else {
      lVar9 = *(longlong *)(lVar5 + 0x48);
    }
  }
  FUN_1401053c0(auStackX_8);
  iVar4 = QT::QSplitter::count(param_1);
  while (0 < iVar4) {
    pQVar6 = QT::QSplitter::widget(param_1,0);
    FUN_140155d30(0);
    if (pQVar6 != (QWidget *)0x0) {
      (**(code **)(*(longlong *)pQVar6 + 0x18))(pQVar6);
    }
    iVar4 = QT::QSplitter::count(param_1);
  }
  *(undefined8 *)(param_1 + 0x28) = 0;
  *(undefined8 *)(param_1 + 0x30) = 0;
  *(undefined8 *)(param_1 + 0x38) = 0;
  lStackX_10 = FUN_140106310();
  lVar5 = lStackX_10;
  if (((*(int *)(param_1 + 0x40) == 0) || (*(int *)(param_1 + 0x40) - 1U < 2)) &&
     (lVar2 = *(longlong *)(lStackX_10 + 0x70), lVar2 != 0)) {
    if (lVar9 == 0) {
      lVar9 = FUN_1402e2440(param_1);
      lVar5 = lStackX_10;
      if (lVar9 != 0) {
        FUN_14029c8b0(DAT_14063ab28,lVar9);
        uVar10 = FUN_140106310();
        FUN_1401077f0(uVar10,param_1,0);
        lVar5 = lStackX_10;
      }
    }
    else {
      if (((*(longlong *)(lVar2 + 0x18) != 0) && (0x11 < *(longlong *)(lVar2 + 0x18) - 1U)) &&
         ((iVar4 = strncmp(*(char **)(lVar2 + 0x10),"Plugins/Decompiler",0x12), iVar4 == 0 &&
          (pcVar7 = strrchr(*(char **)(lVar2 + 0x10),0x2f), pcVar7 != (char *)0x0)))) {
        ppuVar14 = &PTR_s_Numforms_1403b6ed0;
        do {
          sVar8 = strlen(*ppuVar14);
          iVar4 = strncmp(pcVar7 + 1,*ppuVar14,sVar8);
          if (iVar4 == 0) {
            pcVar13 = FUN_140103340;
            goto LAB_1401048f2;
          }
          ppuVar14 = ppuVar14 + 1;
        } while (ppuVar14 != (undefined **)"Numforms");
      }
      switch(*(undefined4 *)(lVar2 + 0x28)) {
      case 0xb:
        pcVar13 = FUN_1401036b0;
        break;
      case 0xc:
        pcVar13 = FUN_1401036e0;
        break;
      default:
        pcVar13 = FUN_140102e10;
        break;
      case 0x11:
        pcVar13 = FUN_140103680;
        break;
      case 0x17:
      case 0x1d:
      case 0x1e:
      case 0x1f:
      case 0x20:
      case 0x27:
      case 0x28:
      case 0x29:
      case 0x2a:
        pcVar13 = FUN_140102f80;
        break;
      case 0x1a:
        pcVar13 = FUN_140102f50;
        break;
      case 0x24:
        pcVar13 = FUN_140103310;
      }
LAB_1401048f2:
      this = (QString *)QT::QWidget::windowTitle((QWidget *)param_1);
      QT::QString::toUtf8(this);
      sVar8 = QT::QByteArray::size((QByteArray *)&uStack_88);
      pcVar7 = QT::QByteArray::constData((QByteArray *)&uStack_88);
      ppuStack_70 = (undefined **)0x0;
      uStack_68 = 0;
      uStack_60 = 0;
      if (sVar8 != 0) {
        lVar5 = sVar8 + 1;
        if (lVar5 != 0) {
          ppuStack_70 = (undefined **)qvector_reserve(&ppuStack_70,0,lVar5,1);
        }
        uStack_68 = lVar5;
        memmove(ppuStack_70,pcVar7,sVar8);
        *(undefined1 *)((longlong)ppuStack_70 + sVar8) = 0;
      }
      QT::QByteArray::~QByteArray((QByteArray *)&uStack_88);
      QT::QString::~QString(aQStack_58);
      uVar15 = uStack_68;
      if (uStack_68 != 0) {
        uVar15 = uStack_68 + -1;
      }
      uVar1 = uVar15 + 2;
      if (uStack_60 < uVar1) {
        ppuStack_70 = (undefined **)qvector_reserve(&ppuStack_70,ppuStack_70,uVar1,1);
      }
      *(undefined1 *)((longlong)ppuStack_70 + uVar15) = 0x3a;
      *(undefined1 *)((longlong)ppuStack_70 + uVar15 + 1) = 0;
      ppuVar14 = &PTR_14038bf10;
      if (uVar1 != 0) {
        ppuVar14 = ppuStack_70;
      }
      uStack_68 = uVar1;
      lVar9 = (*pcVar13)(lVar9,lVar2 + 8,ppuVar14);
      *(longlong *)(param_1 + 0x28) = lVar9;
      lVar5 = lStackX_10;
      if (lVar9 != 0) {
        *(QSplitter **)(lVar9 + 0x30) = param_1;
        *(uint *)(*(longlong *)(param_1 + 0x28) + 0x10) =
             *(uint *)(*(longlong *)(param_1 + 0x28) + 0x10) | 1;
        uVar10 = FUN_140105ca0(*(undefined8 *)(param_1 + 0x28));
        this_00 = (QHBoxLayout *)FUN_14036b364(0x20);
        pQStackX_18 = this_00;
        QT::QHBoxLayout::QHBoxLayout(this_00);
        *(undefined ***)this_00 = QT::QHBoxLayout::vftable;
        *(undefined ***)(this_00 + 0x10) = QT::QHBoxLayout::vftable;
        uStack_88 = 0;
        uStack_80 = 0;
        QT::QLayout::setContentsMargins((QLayout *)this_00,(QMargins *)&uStack_88);
        if ((*(int *)(param_1 + 0x40) == 1) || (*(int *)(param_1 + 0x40) == 2)) {
          pQStackX_18 = (QHBoxLayout *)FUN_14036b364(0x90);
          pQVar6 = (QWidget *)FUN_140100360(pQStackX_18,param_1);
          *(QWidget **)(param_1 + 0x30) = pQVar6;
          QT::QWidget::setFixedWidth(pQVar6,0x32);
          QT::QBoxLayout::addWidget((QBoxLayout *)this_00,*(undefined8 *)(param_1 + 0x30),0,0);
        }
        QT::QBoxLayout::addWidget((QBoxLayout *)this_00,uVar10,0,0);
        pQVar6 = (QWidget *)FUN_14036b364(0x28);
        pQStackX_18 = (QHBoxLayout *)pQVar6;
        QT::QWidget::QWidget(pQVar6,0,0);
        *(undefined ***)pQVar6 = QT::QWidget::vftable;
        *(undefined ***)(pQVar6 + 0x10) = QT::QWidget::vftable;
        QT::QWidget::setLayout(pQVar6,(QLayout *)this_00);
        QT::QSplitter::addWidget(param_1,pQVar6);
        pQStackX_18 = (QHBoxLayout *)FUN_14036b364(0x58);
        uVar11 = FUN_1400fea10(pQStackX_18,param_1);
        lVar5 = lStackX_10;
        *(undefined8 *)(param_1 + 0x38) = uVar11;
        bVar12 = 0;
        if (*(int *)(lStackX_10 + 0x88) == 1) {
          lVar9 = FUN_140106310();
          if ((lVar9 != 0) && (*(longlong *)(lVar9 + 0x70) != 0)) {
            bVar12 = ~(byte)((uint)*(undefined4 *)(*(longlong *)(lVar9 + 0x70) + 0x30) >> 8) & 1;
          }
        }
        else if (*(int *)(lStackX_10 + 0x88) == 2) {
          bVar12 = 1;
        }
        plVar3 = *(longlong **)(param_1 + 0x38);
        if (plVar3 != (longlong *)0x0) {
          (**(code **)(*plVar3 + 0x58))(plVar3,bVar12);
        }
        QT::QSplitter::addWidget(param_1,*(QWidget **)(param_1 + 0x38));
        FUN_1402b10d0(param_1,param_1 + 0x48);
        FUN_140103e30(param_1,uVar10);
      }
      if (ppuStack_70 != (undefined **)0x0) {
        uStack_68 = 0;
        qfree();
      }
    }
  }
  FUN_140107520(lVar5,param_1);
  FUN_140105660(auStackX_8);
  return;
}

