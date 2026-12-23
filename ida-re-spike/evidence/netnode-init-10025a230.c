{
  "function": {
    "name": "FUN_10025a230",
    "address": "10025a230"
  },
  "code": "\r\n/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */\r\n\r\nvoid FUN_10025a230(longlong param_1)\r\n\r\n{\r\n  longlong lVar1;\r\n  undefined1 auStack_158 [32];\r\n  undefined4 local_138;\r\n  undefined1 local_128 [272];\r\n  ulonglong local_18;\r\n  \r\n  local_18 = DAT_101fb7140 ^ (ulonglong)auStack_158;\r\n  lVar1 = *(longlong *)(param_1 + 0x668);\r\n  if (*(char *)(lVar1 + 0x990) == '\\0') {\r\n    get_root_filename(local_128,0x104);\r\n    FUN_10013d3f0(lVar1 + 0x940,local_128,\"$ fileregions\",0x18);\r\n    local_138 = 0x18;\r\n    *(code **)(lVar1 + 0x978) = FUN_100259de0;\r\n    *(code **)(lVar1 + 0x980) = FUN_100259f20;\r\n    FUN_10013d520(*(undefined8 *)(lVar1 + 0x970),lVar1 + 0x940,local_128,\"$ fileregions\");\r\n    *(undefined1 *)(lVar1 + 0x990) = 1;\r\n    if ((DAT_101fde194 & 0x200000) != 0) {\r\n      FUN_10013b390(lVar1 + 0x940);\r\n    }\r\n  }\r\n  return;\r\n}\r\n\r\n",
  "truncated": false
}