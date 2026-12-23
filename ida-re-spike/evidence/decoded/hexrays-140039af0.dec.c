// keyword: hexrays  string: 0x14038e8d0
// function: 140039af0
// decoded function: FUN_140039af0


void FUN_140039af0(void)

{
  longlong lVar1;
  
  lVar1 = FUN_14028b8d0("hx:GenPseudo");
  if (lVar1 == 0) {
    FUN_14028e100(&DAT_14038e890);
  }
  else {
    FUN_14028f5a0("dummy_hexrays:warn");
  }
  lVar1 = FUN_14028b8d0("LicenseManagerAutoSwitchDecompiler");
  if (lVar1 == 0) {
    FUN_14028e100(&DAT_14038e910);
    return;
  }
  return;
}

