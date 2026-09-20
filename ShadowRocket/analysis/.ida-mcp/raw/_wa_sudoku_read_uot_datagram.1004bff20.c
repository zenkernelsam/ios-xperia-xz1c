// _wa_sudoku_read_uot_datagram @ 0x1004bff20
__int64 __fastcall wa_sudoku_read_uot_datagram(
        unsigned __int8 *a1,
        unsigned __int64 a2,
        unsigned __int16 **a3,
        unsigned __int64 *a4,
        _QWORD *a5,
        _QWORD *a6,
        unsigned __int64 *a7,
        __int64 a8,
        __int64 a9,
        int a10,
        __int16 a11,
        __int16 a12,
        __int64 a13,
        __int64 a14,
        int a15,
        __int16 a16,
        char a17,
        char a18,
        unsigned __int64 a19)
{
  __int64 result; // x0
  unsigned __int64 v26; // x24
  __int64 v27; // x26
  unsigned __int64 v28; // x27
  unsigned __int16 *v29; // x25
  int v30; // w8
  char *v31; // x8
  __int16 v32; // [xsp+Eh] [xbp-72h] BYREF
  __int64 v33; // [xsp+10h] [xbp-70h] BYREF
  __int64 v34; // [xsp+18h] [xbp-68h] BYREF
  char v35; // [xsp+27h] [xbp-59h] BYREF
  unsigned __int64 v36; // [xsp+28h] [xbp-58h] BYREF

  result = 0xFFFFFFFFLL;
  if ( a1 && a3 && a4 && a5 && a6 && a7 )
  {
    *a3 = 0;
    *a4 = 0;
    *a5 = 0;
    *a6 = 0;
    *a7 = 0;
    if ( a2 < 4 )
      return 0;
    v26 = __rev16(*(unsigned __int16 *)a1);
    if ( (_DWORD)v26 )
    {
      v27 = __rev16(*((unsigned __int16 *)a1 + 1));
      v28 = v26 + v27 + 4;
      if ( v28 > a2 )
        return 0;
      v29 = (unsigned __int16 *)(a1 + 4);
      v30 = wa_sudoku_read_address(a1 + 4, v26, &v35, &v34, &v33, &v32, &v36);
      result = 0xFFFFFFFFLL;
      if ( v30 == 1 && v36 == v26 )
      {
        *a3 = v29;
        *a4 = v26;
        v31 = (char *)v29 + v26;
        if ( !v27 )
          v31 = 0;
        *a5 = v31;
        *a6 = v27;
        *a7 = v28;
        return 1;
      }
    }
    else
    {
      return 0xFFFFFFFFLL;
    }
  }
  return result;
}
