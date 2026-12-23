// keyword: License  string: 0x14038ce20
// function: 14002c4f0
// decoded function: FUN_14002c4f0


void FUN_14002c4f0(undefined8 *param_1,QWidget *param_2)

{
  QGroupBox *this;
  QLabel *pQVar1;
  QString *pQVar2;
  QString aQStack_28 [32];
  
  pQVar2 = (QString *)QT::QCoreApplication::translate((char *)aQStack_28,"AboutDialog","About",0);
  QT::QWidget::setWindowTitle(param_2,pQVar2);
  QT::QString::~QString(aQStack_28);
  this = (QGroupBox *)*param_1;
  pQVar2 = (QString *)QT::QString::QString(aQStack_28);
  QT::QGroupBox::setTitle(this,pQVar2);
  QT::QString::~QString(aQStack_28);
  pQVar1 = (QLabel *)param_1[4];
  pQVar2 = (QString *)QT::QString::QString(aQStack_28);
  QT::QLabel::setText(pQVar1,pQVar2);
  QT::QString::~QString(aQStack_28);
  pQVar1 = (QLabel *)param_1[6];
  pQVar2 = (QString *)
           QT::QCoreApplication::translate
                     ((char *)aQStack_28,"AboutDialog","<b>IDA - The Interactive Disassembler</b>",0
                     );
  QT::QLabel::setText(pQVar1,pQVar2);
  QT::QString::~QString(aQStack_28);
  pQVar1 = (QLabel *)param_1[7];
  pQVar2 = (QString *)QT::QCoreApplication::translate((char *)aQStack_28,"AboutDialog","Version",0);
  QT::QLabel::setText(pQVar1,pQVar2);
  QT::QString::~QString(aQStack_28);
  pQVar1 = (QLabel *)param_1[8];
  pQVar2 = (QString *)
           QT::QCoreApplication::translate
                     ((char *)aQStack_28,"AboutDialog","(c) 2026 Hex-Rays SA",0);
  QT::QLabel::setText(pQVar1,pQVar2);
  QT::QString::~QString(aQStack_28);
  pQVar1 = (QLabel *)param_1[9];
  pQVar2 = (QString *)QT::QString::QString(aQStack_28);
  QT::QLabel::setText(pQVar1,pQVar2);
  QT::QString::~QString(aQStack_28);
  pQVar1 = (QLabel *)param_1[10];
  pQVar2 = (QString *)QT::QCoreApplication::translate((char *)aQStack_28,"AboutDialog","License:",0)
  ;
  QT::QLabel::setText(pQVar1,pQVar2);
  QT::QString::~QString(aQStack_28);
  pQVar1 = (QLabel *)param_1[0xb];
  pQVar2 = (QString *)
           QT::QCoreApplication::translate
                     ((char *)aQStack_28,"AboutDialog","Experimental version",0);
  QT::QLabel::setText(pQVar1,pQVar2);
  QT::QString::~QString(aQStack_28);
  pQVar1 = (QLabel *)param_1[0xc];
  pQVar2 = (QString *)
           QT::QCoreApplication::translate
                     ((char *)aQStack_28,"AboutDialog",
                      "<b><a href=\"https://www.hex-rays.com/\">www.hex-rays.com</a></b>",0);
  QT::QLabel::setText(pQVar1,pQVar2);
  QT::QString::~QString(aQStack_28);
  return;
}

