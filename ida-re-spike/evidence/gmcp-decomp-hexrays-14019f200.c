// keyword: hexrays  string: 0x1403cdc00
// function: 14019f200

{
  "function": {
    "name": "FUN_14019f200",
    "address": "14019f200"
  },
  "code": "\r\nulonglong FUN_14019f200(longlong param_1)\r\n\r\n{\r\n  int iVar1;\r\n  longlong lVar2;\r\n  char *_Str1;\r\n  undefined4 extraout_var;\r\n  undefined4 extraout_var_00;\r\n  undefined4 extraout_var_01;\r\n  undefined4 extraout_var_02;\r\n  ulonglong uVar3;\r\n  \r\n  lVar2 = FUN_14009bc00(param_1 + 0x180);\r\n  _Str1 = (char *)(**(code **)(**(longlong **)(lVar2 + 0x28) + 0x78))();\r\n  iVar1 = strcmp(_Str1,\"simpleline_place_t\");\r\n  uVar3 = CONCAT44(extraout_var,iVar1);\r\n  if (iVar1 != 0) {\r\n    iVar1 = strcmp(_Str1,\"srcdbg_place_t\");\r\n    uVar3 = CONCAT44(extraout_var_00,iVar1);\r\n    if (iVar1 != 0) {\r\n      iVar1 = strcmp(_Str1,\"hexrays_place_t\");\r\n      uVar3 = CONCAT44(extraout_var_01,iVar1);\r\n      if (iVar1 != 0) {\r\n        iVar1 = strcmp(_Str1,\"mbui_place_t\");\r\n        uVar3 = CONCAT44(extraout_var_02,iVar1);\r\n        if (iVar1 != 0) {\r\n          return uVar3 & 0xffffffffffffff00;\r\n        }\r\n      }\r\n    }\r\n  }\r\n  return CONCAT71((int7)(uVar3 >> 8),1);\r\n}\r\n\r\n",
  "truncated": false
}