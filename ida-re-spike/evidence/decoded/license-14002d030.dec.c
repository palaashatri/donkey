// keyword: license  string: 0x14038cfd8
// function: 14002d030
// decoded function: FUN_14002d030


/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */

undefined8 FUN_14002d030(int param_1)

{
  ulonglong uVar1;
  QLabel *pQVar2;
  code *pcVar3;
  bool bVar4;
  char cVar5;
  int iVar6;
  TimerType TVar7;
  undefined8 uVar8;
  size_t _Size;
  longlong *plVar9;
  undefined1 *puVar10;
  QCoreApplication *pQVar11;
  undefined8 *puVar12;
  QString *pQVar13;
  QPixmap *pQVar14;
  QString *pQVar15;
  undefined **ppuVar16;
  uint uVar17;
  undefined **ppuVar18;
  undefined1 auStackY_388 [32];
  undefined8 uStack_348;
  char *pcStack_340;
  QSlotObjectBase *pQStack_338;
  QTimer aQStack_330 [16];
  undefined **ppuStack_320;
  longlong lStack_318;
  undefined8 uStack_310;
  int *apiStack_308 [3];
  longlong alStack_2f0 [3];
  QSize aQStack_2d8 [24];
  QString aQStack_2c0 [24];
  QString aQStack_2a8 [24];
  QString aQStack_290 [24];
  QString aQStack_278 [24];
  QString aQStack_260 [24];
  undefined **appuStack_248 [2];
  undefined **ppuStack_238;
  void *pvStack_218;
  QString aQStack_208 [24];
  QString aQStack_1f0 [24];
  QString aQStack_1d8 [24];
  QString aQStack_1c0 [24];
  QString aQStack_1a8 [24];
  QString aQStack_190 [24];
  void *pvStack_178;
  char *pcStack_170;
  ulonglong uStack_168;
  char acStack_148 [272];
  ulonglong uStack_38;
  
  uStack_38 = DAT_140616640 ^ (ulonglong)auStackY_388;
  uStack_348 = (void *)((ulonglong)uStack_348 & 0xffffffff00000000);
  pvStack_178 = (void *)0x0;
  pcStack_170 = (char *)0x0;
  uStack_168 = 0;
  uVar8 = idadir(0);
  qmakepath(acStack_148,0x104,uVar8,"license.txt");
  cVar5 = qfileexist(acStack_148);
  if (cVar5 == '\0') {
    FUN_140028050();
    pcVar3 = (code *)swi(3);
    uVar8 = (*pcVar3)();
    return uVar8;
  }
  _Size = strlen(acStack_148);
  if (_Size == 0) {
    pcStack_170 = (char *)0x0;
  }
  else {
    uVar1 = _Size + 1;
    if (uStack_168 < uVar1) {
      pvStack_178 = (void *)qvector_reserve(&pvStack_178,pvStack_178,uVar1,1);
    }
    pcStack_170 = (char *)uVar1;
    memmove(pvStack_178,acStack_148,_Size);
    *(undefined1 *)((longlong)pvStack_178 + _Size) = 0;
  }
  iVar6 = reg_int_op("EULA 90",0,0,0);
  ppuVar18 = &PTR_14038bf10;
  if (iVar6 == 0) {
    if ((*batch_exref != (code)0x0) || (cVar5 = FUN_14005b240(), cVar5 != '\0')) {
      FUN_14002bcc0("License not yet accepted, cannot run in batch mode");
                    /* WARNING: Subroutine does not return */
      FUN_14002a2e0("License not yet accepted, cannot run in batch mode");
    }
    iVar6 = FUN_14010d510();
    if (iVar6 == 0) {
                    /* WARNING: Subroutine does not return */
      FUN_14002a2e0("You have to agree with the license in order to use IDA");
    }
    if (iVar6 != 1) {
      FUN_140028050();
      pcVar3 = (code *)swi(3);
      uVar8 = (*pcVar3)();
      return uVar8;
    }
    GetModuleFileNameA((HMODULE)0x0,acStack_148,0x104);
    FUN_14002dc60(acStack_148,"Interactive Disassembler (64-bit)",0);
    reg_int_op("EULA 90",1,1,0);
  }
  if (pvStack_178 != (void *)0x0) {
    pcStack_170 = (char *)0x0;
    qfree();
  }
  plVar9 = (longlong *)get_license_manager();
  puVar10 = (undefined1 *)(**(code **)(*plVar9 + 0x50))(plVar9,0,0);
  if ((puVar10 == (undefined1 *)0x0) || (*(int *)(puVar10 + 8) == 0)) {
    bVar4 = false;
  }
  else {
    bVar4 = true;
  }
  if ((param_1 == 0) || (*batch_exref != (code)0x0)) {
    QT::QEventLoop::QEventLoop((QEventLoop *)aQStack_330,(QObject *)0x0);
    TVar7 = QT::QTimer::defaultTypeFor(0);
    pQStack_338 = (QSlotObjectBase *)FUN_14036b364(0x18);
    *(undefined4 *)pQStack_338 = 1;
    *(code **)(pQStack_338 + 8) = FUN_14002b3c0;
    *(code **)(pQStack_338 + 0x10) = quit_exref;
    QT::QTimer::singleShotImpl(0,TVar7,(QObject *)aQStack_330,pQStack_338);
    QT::QEventLoop::exec((QEventLoop *)aQStack_330,0);
    QT::QEventLoop::~QEventLoop((QEventLoop *)aQStack_330);
  }
  else {
    pQVar11 = QT::QCoreApplication::instance();
    uVar8 = (**(code **)(*(longlong *)pQVar11 + 0x68))(pQVar11);
    FUN_1400275f0(appuStack_248,uVar8,param_1 == 2);
    uStack_348 = (void *)QT::QByteArrayView::lengthHelperCharArray
                                   (" Windows x64 (64-bit address size)",0x23);
    pcStack_340 = QT::QByteArrayView::castHelper(" Windows x64 (64-bit address size)");
    pvStack_178 = uStack_348;
    pcStack_170 = pcStack_340;
    QT::QString::fromUtf8(apiStack_308,&pvStack_178);
    puVar12 = (undefined8 *)FUN_14002aed0();
    if (puVar12[1] == 0) {
      ppuVar16 = &PTR_14038bf10;
    }
    else {
      ppuVar16 = (undefined **)*puVar12;
    }
    QT::QString::fromUtf8((char *)aQStack_2c0,(__int64)ppuVar16);
    uStack_348 = (void *)QT::QByteArrayView::lengthHelperCharArray("Version ",9);
    pcStack_340 = QT::QByteArrayView::castHelper("Version ");
    pvStack_178 = uStack_348;
    pcStack_170 = pcStack_340;
    QT::QString::fromUtf8(&ppuStack_320,&pvStack_178);
    pQVar13 = QT::QString::append((QString *)&ppuStack_320,aQStack_2c0);
    QT::QString::QString((QString *)alStack_2f0,pQVar13);
    pQVar13 = QT::QString::append((QString *)alStack_2f0,(QString *)apiStack_308);
    QT::QString::QString(aQStack_190,pQVar13);
    uStack_348 = (void *)CONCAT44(uStack_348._4_4_,0x70);
    QT::QString::~QString((QString *)alStack_2f0);
    QT::QString::~QString((QString *)&ppuStack_320);
    QT::QString::~QString(aQStack_2c0);
    QT::QString::~QString((QString *)apiStack_308);
    QT::QLabel::setText(*(QLabel **)((longlong)pvStack_218 + 0x38),aQStack_190);
    pQVar11 = QT::QCoreApplication::instance();
    (**(code **)(*(longlong *)pQVar11 + 0x98))(pQVar11,&pQStack_338);
    pQVar2 = *(QLabel **)((longlong)pvStack_218 + 0x20);
    plVar9 = (longlong *)QT::QIcon::availableSizes((QIcon *)&pQStack_338,(Mode)apiStack_308,0);
    if ((*plVar9 == 0) || (1 < *(int *)*plVar9)) {
      FUN_14002bd30(plVar9,0,0);
    }
    pQVar14 = (QPixmap *)QT::QIcon::pixmap((QIcon *)&pQStack_338,aQStack_2d8,(Mode)plVar9[1],0);
    QT::QLabel::setPixmap(pQVar2,pQVar14);
    QT::QPixmap::~QPixmap((QPixmap *)aQStack_2d8);
    if (apiStack_308[0] != (int *)0x0) {
      LOCK();
      iVar6 = *apiStack_308[0];
      *apiStack_308[0] = *apiStack_308[0] + -1;
      UNLOCK();
      if (iVar6 == 1) {
        free(apiStack_308[0]);
      }
    }
    if (bVar4) {
      pQVar2 = *(QLabel **)((longlong)pvStack_218 + 0x50);
      if (*(longlong *)(puVar10 + 0x70) == 0) {
        pvStack_178 = (void *)QT::QByteArrayView::lengthHelperCharArray("",1);
        pcStack_170 = QT::QByteArrayView::castHelper("");
        QT::QString::fromUtf8(aQStack_290,&pvStack_178);
        pQVar13 = aQStack_290;
        uVar17 = 0x78;
      }
      else {
        qstrftime(&pvStack_178,0x28,"%Y-%m-%d");
        QT::QString::fromUtf8((char *)aQStack_2d8,(__int64)&pvStack_178);
        uStack_348._0_4_ = 0x30071;
        pvStack_178 = (void *)QT::QByteArrayView::lengthHelperCharArray("License expires on ",0x14);
        pcStack_170 = QT::QByteArrayView::castHelper("License expires on ");
        QT::QString::fromUtf8(aQStack_260,&pvStack_178);
        uStack_348 = (void *)CONCAT44(uStack_348._4_4_,0x30073);
        pQVar13 = QT::QString::append(aQStack_260,(QString *)aQStack_2d8);
        QT::QString::QString(aQStack_278,pQVar13);
        pQVar13 = aQStack_278;
        uVar17 = 0x70077;
      }
      uStack_348._0_4_ = uVar17;
      pvStack_178 = (void *)QT::QByteArrayView::lengthHelperCharArray("\n",2);
      pcStack_170 = QT::QByteArrayView::castHelper("\n");
      QT::QString::fromUtf8(aQStack_2a8,&pvStack_178);
      puVar12 = (undefined8 *)FUN_14002a490(alStack_2f0,puVar10);
      if (puVar12[1] == 0) {
        ppuVar16 = &PTR_14038bf10;
      }
      else {
        ppuVar16 = (undefined **)*puVar12;
      }
      QT::QString::fromUtf8((char *)aQStack_1a8,(__int64)ppuVar16);
      uStack_348._0_4_ = uVar17 | 0x1000;
      ppuStack_320 = (undefined **)0x0;
      lStack_318 = 0;
      uStack_310 = 0;
      FUN_140026dc0(&ppuStack_320,"%02X-%02X%02X-%02X%02X-%02X",*puVar10,puVar10[1]);
      ppuVar16 = &PTR_14038bf10;
      if (lStack_318 != 0) {
        ppuVar16 = ppuStack_320;
      }
      QT::QString::fromUtf8((char *)aQStack_1c0,(__int64)ppuVar16);
      uStack_348._0_4_ = uVar17 | 0x1400;
      pvStack_178 = (void *)QT::QByteArrayView::lengthHelperCharArray("License: ",10);
      pcStack_170 = QT::QByteArrayView::castHelper("License: ");
      QT::QString::fromUtf8(aQStack_1d8,&pvStack_178);
      pQVar15 = QT::QString::append(aQStack_1d8,aQStack_1c0);
      QT::QString::QString(aQStack_1f0,pQVar15);
      uStack_348._0_4_ = uVar17 | 0x1c00;
      pQVar15 = QT::QString::append(aQStack_1f0,aQStack_1a8);
      QT::QString::QString(aQStack_208,pQVar15);
      uStack_348._0_4_ = uVar17 | 0x3c00;
      pQVar15 = QT::QString::append(aQStack_208,aQStack_2a8);
      QT::QString::QString(aQStack_2c0,pQVar15);
      uStack_348._0_4_ = uVar17 | 0x7c00;
      pQVar13 = QT::QString::append(aQStack_2c0,pQVar13);
      QT::QString::QString((QString *)apiStack_308,pQVar13);
      uStack_348 = (void *)(CONCAT44(uStack_348._4_4_,uVar17) | 0x7c80);
      QT::QLabel::setText(pQVar2,(QString *)apiStack_308);
      QT::QString::~QString((QString *)apiStack_308);
      QT::QString::~QString(aQStack_2c0);
      QT::QString::~QString(aQStack_208);
      QT::QString::~QString(aQStack_1f0);
      QT::QString::~QString(aQStack_1d8);
      QT::QString::~QString(aQStack_1c0);
      if (ppuStack_320 != (undefined **)0x0) {
        lStack_318 = 0;
        qfree();
        ppuStack_320 = (undefined **)0x0;
        uStack_310 = 0;
      }
      QT::QString::~QString(aQStack_1a8);
      if (alStack_2f0[0] != 0) {
        alStack_2f0[1] = 0;
        qfree();
        alStack_2f0[0] = 0;
        alStack_2f0[2] = 0;
      }
      QT::QString::~QString(aQStack_2a8);
      if ((uVar17 & 8) != 0) {
        uVar17 = uVar17 & 0xfffffff7;
        QT::QString::~QString(aQStack_290);
      }
      if ((uVar17 & 4) != 0) {
        uVar17 = uVar17 & 0xfffffffb;
        QT::QString::~QString(aQStack_278);
      }
      if ((uVar17 & 2) != 0) {
        uVar17 = uVar17 & 0xfffffffd;
        QT::QString::~QString(aQStack_260);
      }
      if ((uVar17 & 1) != 0) {
        QT::QString::~QString((QString *)aQStack_2d8);
      }
      pQVar2 = *(QLabel **)((longlong)pvStack_218 + 0x58);
      pvStack_178 = (void *)QT::QByteArrayView::lengthHelperCharArray("</b>",5);
      pcStack_170 = QT::QByteArrayView::castHelper("</b>");
      QT::QString::fromUtf8(aQStack_2a8,&pvStack_178);
      if (*(longlong *)(puVar10 + 0x28) != 0) {
        ppuVar18 = *(undefined ***)(puVar10 + 0x20);
      }
      QT::QString::fromUtf8((char *)aQStack_290,(__int64)ppuVar18);
      pvStack_178 = (void *)QT::QByteArrayView::lengthHelperCharArray("<b>",4);
      pcStack_170 = QT::QByteArrayView::castHelper("<b>");
      QT::QString::fromUtf8(aQStack_278,&pvStack_178);
      pQVar13 = QT::QString::append(aQStack_278,aQStack_290);
      QT::QString::QString(aQStack_260,pQVar13);
      pQVar13 = QT::QString::append(aQStack_260,aQStack_2a8);
      QT::QString::QString((QString *)aQStack_2d8,pQVar13);
      QT::QLabel::setText(pQVar2,(QString *)aQStack_2d8);
      QT::QString::~QString((QString *)aQStack_2d8);
      QT::QString::~QString(aQStack_260);
      QT::QString::~QString(aQStack_278);
      QT::QString::~QString(aQStack_290);
      QT::QString::~QString(aQStack_2a8);
    }
    else {
      (**(code **)(**(longlong **)((longlong)pvStack_218 + 0x50) + 0x58))();
      (**(code **)(**(longlong **)((longlong)pvStack_218 + 0x58) + 0x58))();
    }
    QT::QTimer::QTimer(aQStack_330,(QObject *)0x0);
    QT::QTimer::setSingleShot(aQStack_330,true);
    QT::QObject::connect
              ((QObject *)&uStack_348,(char *)aQStack_330,(QObject *)"2timeout()",
               (char *)appuStack_248,0x4038e358);
    QT::QMetaObject::Connection::~Connection((Connection *)&uStack_348);
    if (param_1 == 1) {
      QT::QTimer::start(aQStack_330,3000);
    }
    FUN_1402869c0(appuStack_248);
    QT::QTimer::~QTimer(aQStack_330);
    QT::QIcon::~QIcon((QIcon *)&pQStack_338);
    QT::QString::~QString(aQStack_190);
    appuStack_248[0] = AboutDialog::vftable;
    ppuStack_238 = AboutDialog::vftable;
    free(pvStack_218);
    appuStack_248[0] = ui_dialog_t::vftable;
    ppuStack_238 = ui_dialog_t::vftable;
    QT::QDialog::~QDialog((QDialog *)appuStack_248);
  }
  return 1;
}

