// keyword: plugin  string: 0x14039a2e8
// function: 140039070

{
  "function": {
    "name": "FUN_140039070",
    "address": "140039070"
  },
  "code": "\r\nvoid FUN_140039070(longlong param_1,longlong param_2)\r\n\r\n{\r\n  int iVar1;\r\n  undefined8 *puVar2;\r\n  size_t sVar3;\r\n  char *_Str;\r\n  longlong lVar4;\r\n  \r\n  lVar4 = *(longlong *)(param_2 + 0x88);\r\n  if ((lVar4 == 0) || (lVar4 == 2)) {\r\n    _Str = \"built-in\";\r\n    if (*(int *)(param_2 + 0x74) == 2) {\r\n      _Str = \"built-in (run plugin)\";\r\n    }\r\n    sVar3 = strlen(_Str);\r\n    if (sVar3 == 0) {\r\n      *(undefined8 *)(param_1 + 8) = 0;\r\n      return;\r\n    }\r\n    FUN_140025690(param_1,_Str,sVar3);\r\n    return;\r\n  }\r\n  if (lVar4 == 1) {\r\n    FUN_140025690(param_1,\"current processor module\",0x18);\r\n    return;\r\n  }\r\n  iVar1 = *(int *)(param_2 + 0x90);\r\n  if (iVar1 != 1) {\r\n    if (iVar1 != 2) {\r\n      if (iVar1 != 3) {\r\n        return;\r\n      }\r\n      puVar2 = *(undefined8 **)(*(longlong *)(lVar4 + 0x10) + 0x18);\r\n      if (puVar2 == (undefined8 *)0x0) {\r\n        FUN_140026dc0(param_1,\"processor module \\\"%s\\\"\",&DAT_14038cf18);\r\n        return;\r\n      }\r\n      FUN_140026dc0(param_1,\"processor module \\\"%s\\\"\",*puVar2);\r\n      return;\r\n    }\r\n    lVar4 = *(longlong *)(lVar4 + 0x60);\r\n  }\r\n  FUN_140026dc0(param_1,\"plugin \\\"%s\\\"\",*(undefined8 *)(lVar4 + 0x30));\r\n  return;\r\n}\r\n\r\n",
  "truncated": false
}