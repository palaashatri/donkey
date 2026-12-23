// keyword: Plugin  string: 0x14039a2b0
// function: 14003b2d0
// decoded function: FUN_14003b2d0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_14003b2d0(void)

{
  undefined8 *puVar1;
  int iVar2;
  int *piVar3;
  longlong lVar4;
  undefined8 uVar5;
  QWidget *this;
  longlong *plVar6;
  longlong lVar7;
  QString *pQVar8;
  QByteArray *pQVar9;
  char *pcVar10;
  size_t _Size;
  QAction *pQVar11;
  void *pvVar12;
  longlong *plVar13;
  undefined **ppuVar14;
  undefined8 *puVar15;
  undefined8 uVar16;
  QAction *pQVar17;
  longlong lVar18;
  QAction *pQVar19;
  QAction *pQVar20;
  QAction *pQStackX_8;
  undefined **ppuStack_f8;
  QAction *pQStack_f0;
  QAction *pQStack_e8;
  longlong lStack_e0;
  longlong lStack_d8;
  ulonglong uStack_d0;
  undefined **ppuStack_c8;
  undefined8 *puStack_c0;
  longlong lStack_b8;
  undefined8 uStack_b0;
  QAction *pQStack_a8;
  longlong lStack_a0;
  undefined8 uStack_98;
  void *pvStack_90;
  QAction *pQStack_88;
  undefined8 uStack_80;
  undefined4 auStack_78 [2];
  undefined **ppuStack_70;
  QAction *pQStack_68;
  QAction *pQStack_60;
  undefined8 uStack_58;
  undefined8 uStack_50;
  undefined8 uStack_48;
  undefined4 uStack_40;
  undefined4 uStack_3c;
  
  pQVar20 = (QAction *)0x0;
  if (DAT_14063a4d8 != 0) {
    this = (QWidget *)FUN_1402e9420();
    QT::QWidget::setEnabled(this,false);
    ppuStack_c8 = `void___cdecl_delete_plugin_actions(void)'::__l2::my_visitor_t::vftable;
    puStack_c0 = (undefined8 *)0x0;
    lStack_b8 = 0;
    uStack_b0 = 0;
    puStack_c0 = (undefined8 *)qvector_reserve(&puStack_c0,0,100,8);
    FUN_14028c2e0(&ppuStack_c8);
    puVar1 = puStack_c0 + lStack_b8;
    for (puVar15 = puStack_c0; puVar15 != puVar1; puVar15 = puVar15 + 1) {
      FUN_14028a6c0(*puVar15);
    }
    ppuStack_c8 = `void___cdecl_delete_plugin_actions(void)'::__l2::my_visitor_t::vftable;
    if (puStack_c0 != (undefined8 *)0x0) {
      lStack_b8 = 0;
      qfree(puStack_c0);
    }
    QT::QMenu::clear((QMenu *)this);
    plVar6 = (longlong *)get_plugins();
    if (plVar6 != (longlong *)0x0) {
      uVar16 = 0;
      plVar13 = plVar6;
      do {
        if ((*(byte *)(plVar13 + 0x12) & 0x10) == 0) {
          uVar16 = 1;
          QT::QWidget::setEnabled(this,true);
          QT::QWidget::addAction(this,DAT_140625380);
          QT::QMenu::addSeparator((QMenu *)this);
          break;
        }
        plVar13 = (longlong *)*plVar13;
      } while (plVar13 != (longlong *)0x0);
      lVar7 = FUN_14028b910(DAT_140625380);
      if (lVar7 != 0) {
        FUN_14028e440(lVar7,uVar16);
      }
      lVar7 = DAT_14063a4d8;
      if (*(longlong *)(DAT_14063a4d8 + 0x168) != 0) {
        if ((*(int **)(DAT_14063a4d8 + 0x158) == (int *)0x0) ||
           (1 < **(int **)(DAT_14063a4d8 + 0x158))) {
          pQVar11 = pQVar20;
          if (*(longlong *)(DAT_14063a4d8 + 0x158) != 0) {
            pQVar11 = *(QAction **)(*(longlong *)(DAT_14063a4d8 + 0x158) + 8);
          }
          pvVar12 = QT::QArrayData::allocate((QArrayData **)&pQStackX_8,8,8,(__int64)pQVar11,1);
          piVar3 = *(int **)(lVar7 + 0x158);
          *(QAction **)(lVar7 + 0x158) = pQStackX_8;
          *(void **)(lVar7 + 0x160) = pvVar12;
          *(undefined8 *)(lVar7 + 0x168) = 0;
          if (piVar3 != (int *)0x0) {
            LOCK();
            iVar2 = *piVar3;
            *piVar3 = *piVar3 + -1;
            UNLOCK();
            if (iVar2 == 1) {
              free(piVar3);
            }
          }
        }
        else {
          *(undefined8 *)(DAT_14063a4d8 + 0x168) = 0;
        }
      }
      pvStack_90 = (void *)0x0;
      pQStack_88 = (QAction *)0x0;
      uStack_80 = 0;
      pQVar8 = (QString *)QT::QMenu::title((QMenu *)this);
      pQVar9 = (QByteArray *)QT::QString::toUtf8(pQVar8);
      pcVar10 = QT::QByteArray::constData(pQVar9);
      FUN_140026dc0(&pvStack_90,"Edit/%s/",pcVar10);
      QT::QByteArray::~QByteArray((QByteArray *)&ppuStack_c8);
      QT::QString::~QString((QString *)&pQStack_a8);
      uVar5 = _UNK_14039a658;
      uVar16 = _DAT_14039a650;
      do {
        if ((*(byte *)(plVar6 + 0x12) & 0x10) == 0) {
          pQVar8 = (QString *)FUN_1402b3460(&lStack_e0,plVar6[3],0);
          pQVar9 = (QByteArray *)QT::QString::toUtf8(pQVar8);
          pcVar10 = QT::QByteArray::constData(pQVar9);
          pQStack_a8 = (QAction *)0x0;
          lStack_a0 = 0;
          uStack_98 = 0;
          if (pcVar10 != (char *)0x0) {
            _Size = strlen(pcVar10);
            lVar7 = _Size + 1;
            pQVar11 = pQVar20;
            if (lVar7 != 0) {
              pQVar11 = (QAction *)qvector_reserve(&pQStack_a8,0,lVar7,1);
              pQStack_a8 = pQVar11;
            }
            lStack_a0 = lVar7;
            memmove(pQVar11,pcVar10,_Size);
            pQStack_a8[_Size] = (QAction)0x0;
          }
          QT::QByteArray::~QByteArray((QByteArray *)&ppuStack_c8);
          QT::QString::~QString((QString *)&lStack_e0);
          pQVar11 = pQStack_88;
          ppuStack_f8 = (undefined **)0x0;
          pQStack_f0 = (QAction *)0x0;
          pQStack_e8 = (QAction *)0x0;
          if (pQStack_88 != (QAction *)0x0) {
            ppuStack_f8 = (undefined **)qalloc_or_throw(pQStack_88);
            pQStack_e8 = pQVar11;
            memcpy(ppuStack_f8,pvStack_90,(size_t)pQVar11);
            pQStack_f0 = pQVar11;
          }
          pQVar11 = (QAction *)(lStack_a0 + -1);
          if (lStack_a0 == 0) {
            pQVar11 = pQVar20;
          }
          if (pQVar11 != (QAction *)0x0) {
            pQVar19 = pQStack_f0 + -1;
            if (pQStack_f0 == (QAction *)0x0) {
              pQVar19 = pQVar20;
            }
            pQVar17 = pQVar11 + 1 + (longlong)pQVar19;
            if (pQStack_e8 < pQVar17) {
              ppuStack_f8 = (undefined **)qvector_reserve(&ppuStack_f8,ppuStack_f8,pQVar17,1);
            }
            ((QAction *)((longlong)ppuStack_f8 + (longlong)pQVar11))[(longlong)pQVar19] =
                 (QAction)0x0;
            pQStack_f0 = pQVar17;
            memcpy((QAction *)((longlong)ppuStack_f8 + (longlong)pQVar19),pQStack_a8,(size_t)pQVar11
                  );
          }
          auStack_78[0] = 0x40;
          ppuStack_70 = &PTR_14038bf10;
          if (pQStack_f0 != (QAction *)0x0) {
            ppuStack_70 = ppuStack_f8;
          }
          pQStack_68 = (QAction *)&PTR_14038bf10;
          if (lStack_a0 != 0) {
            pQStack_68 = pQStack_a8;
          }
          pQStackX_8 = (QAction *)qalloc_or_throw(0x18);
          pQStack_60 = pQVar20;
          if (pQStackX_8 != (QAction *)0x0) {
            *(undefined4 *)(pQStackX_8 + 8) = 1;
            *(undefined ***)pQStackX_8 = plugin_action_handler_t::vftable;
            *(longlong **)(pQStackX_8 + 0x10) = plVar6;
            pQStack_60 = pQStackX_8;
          }
          uStack_58 = uVar16;
          uStack_50 = uVar5;
          uStack_48 = 0;
          uStack_40 = 0xffffffff;
          uStack_3c = 1;
          lVar7 = FUN_14028e100(auStack_78);
          if (lVar7 != 0) {
            *(undefined4 *)(lVar7 + 0x74) = 2;
            if (*(short *)((longlong)plVar6 + 0x22) != 0) {
              FUN_1402ade00(&ppuStack_c8);
              puVar1 = puStack_c0;
              if ((undefined8 *)0x1 < puStack_c0) {
                lStack_e0 = 0;
                lStack_d8 = 0;
                uStack_d0 = 0;
                pvVar12 = (void *)qalloc_or_throw(puStack_c0);
                memcpy(pvVar12,ppuStack_c8,(size_t)puVar1);
                if (uStack_d0 < lStack_d8 + 1U) {
                  lStack_e0 = qvector_reserve(&lStack_e0,lStack_e0,lStack_d8 + 1U,0x18);
                }
                *(void **)(lStack_e0 + lStack_d8 * 0x18) = pvVar12;
                *(undefined8 **)(lStack_e0 + 8 + lStack_d8 * 0x18) = puVar1;
                *(undefined8 **)(lStack_e0 + 0x10 + lStack_d8 * 0x18) = puVar1;
                lStack_d8 = lStack_d8 + 1;
                ppuVar14 = &PTR_14038bf10;
                if (*(longlong *)(lVar7 + 0x28) != 0) {
                  ppuVar14 = *(undefined ***)(lVar7 + 0x20);
                }
                FUN_1402b06d0(ppuVar14,&lStack_e0,0);
                pQVar11 = pQVar20;
                lVar18 = lStack_e0;
                lVar4 = lStack_d8;
                if (lStack_e0 != 0) {
                  for (; lVar4 != 0; lVar4 = lVar4 + -1) {
                    if (*(longlong *)(pQVar11 + lVar18) != 0) {
                      *(undefined8 *)(pQVar11 + lVar18 + 8) = 0;
                      qfree();
                      *(undefined8 *)(pQVar11 + lVar18) = 0;
                      *(undefined8 *)(pQVar11 + lVar18 + 0x10) = 0;
                      lVar18 = lStack_e0;
                    }
                    pQVar11 = pQVar11 + 0x18;
                  }
                  lStack_d8 = 0;
                  qfree(lVar18);
                }
              }
              if (ppuStack_c8 != (undefined **)0x0) {
                puStack_c0 = (undefined8 *)0x0;
                qfree();
              }
            }
            FUN_14028ee20(lVar7);
            *(undefined1 *)(lVar7 + 0x94) = 1;
            pQVar11 = *(QAction **)(lVar7 + 0xb8);
            if (plVar6[0x13] != 0) {
              QT::QString::fromUtf8((char *)&ppuStack_c8,plVar6[0x13]);
              QT::QAction::setStatusTip(pQVar11,(QString *)&ppuStack_c8);
              QT::QString::~QString((QString *)&ppuStack_c8);
            }
            QT::QWidget::addAction(this,pQVar11);
            lVar7 = DAT_14063a4d8;
            pQStackX_8 = pQVar11;
            FUN_1400332c0(DAT_14063a4d8 + 0x158,*(undefined8 *)(DAT_14063a4d8 + 0x168));
            piVar3 = *(int **)(lVar7 + 0x158);
            if ((piVar3 == (int *)0x0) || (1 < *piVar3)) {
              FUN_1400322f0(lVar7 + 0x158,0,0,0);
            }
          }
          if (ppuStack_f8 != (undefined **)0x0) {
            pQStack_f0 = (QAction *)0x0;
            qfree();
            ppuStack_f8 = (undefined **)0x0;
            pQStack_e8 = (QAction *)0x0;
          }
          if (pQStack_a8 != (QAction *)0x0) {
            lStack_a0 = 0;
            qfree();
          }
        }
        plVar6 = (longlong *)*plVar6;
      } while (plVar6 != (longlong *)0x0);
      if (pvStack_90 != (void *)0x0) {
        pQStack_88 = (QAction *)0x0;
        qfree();
      }
    }
  }
  return;
}

