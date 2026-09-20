// _wa_sudoku_httpmask_mode_parse @ 0x1004bac68
__int64 __fastcall wa_sudoku_httpmask_mode_parse(
        __int64 a1,
        int *a2,
        __int64 a3,
        __int64 a4,
        __int64 a5,
        __int64 a6,
        __int64 a7,
        __int64 a8,
        __int64 a9,
        __int64 a10)
{
  __int64 v11; // x20
  __int64 v12; // x21
  int v13; // w8
  __int64 result; // x0
  __int64 v15; // [xsp+0h] [xbp-30h] BYREF
  __int64 v16; // [xsp+8h] [xbp-28h] BYREF

  if ( !a2 )
    return 0;
  sub_1004BAD74(a1, &v16, &v15);
  v11 = v15;
  if ( !v15 || (v12 = v16, (unsigned int)sub_1004B8D20(v16, v15, "legacy")) )
  {
    v13 = 0;
LABEL_9:
    *a2 = v13;
    return 1;
  }
  if ( (unsigned int)sub_1004B8D20(v12, v11, "ws") || (unsigned int)sub_1004B8D20(v12, v11, "websocket") )
  {
    v13 = 1;
    goto LABEL_9;
  }
  if ( (unsigned int)sub_1004B8D20(v12, v11, "stream") )
  {
    v13 = 2;
    goto LABEL_9;
  }
  if ( (unsigned int)sub_1004B8D20(v12, v11, "poll") )
  {
    v13 = 3;
    goto LABEL_9;
  }
  result = sub_1004B8D20(v12, v11, "auto");
  if ( (_DWORD)result )
  {
    v13 = 4;
    goto LABEL_9;
  }
  return result;
}
