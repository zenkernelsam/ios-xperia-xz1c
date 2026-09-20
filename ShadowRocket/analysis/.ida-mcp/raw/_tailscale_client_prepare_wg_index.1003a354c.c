// _tailscale_client_prepare_wg_index @ 0x1003a354c
__int64 __fastcall tailscale_client_prepare_wg_index(__int64 a1, __int64 a2, int a3)
{
  __int64 v3; // x21
  __int64 v7; // x0
  __int64 v8; // x20
  int v9; // w8
  int v10; // w22
  unsigned __int16 v12; // [xsp+Ch] [xbp-34h] BYREF
  unsigned __int8 v13; // [xsp+Eh] [xbp-32h]

  v3 = 0;
  if ( !a1 || !a2 )
    return v3;
  sub_1003A366C(a1);
  v7 = sub_1003A373C(a1, a2 + 72);
  if ( v7 )
  {
    v8 = v7;
LABEL_6:
    v9 = *(_DWORD *)(v8 + 112);
    v3 = v9 & 0xFFFFFF;
    if ( (v9 & 0xFFFFFF) != 0 && !(unsigned int)sub_1003A386C(a1, v9 & 0xFFFFFF, v8) )
      return v3;
    goto LABEL_8;
  }
  v8 = sub_1003A37C8(a1, (char *)(a2 + 8));
  if ( v8 )
    goto LABEL_6;
LABEL_8:
  v3 = a3 & 0xFFFFFF;
  if ( (a3 & 0xFFFFFF) == 0 || (unsigned int)sub_1003A386C(a1, a3 & 0xFFFFFF, v8) )
  {
    v10 = 128;
    while ( 1 )
    {
      sub_1002E7330(&v12, 4);
      v3 = v12 | (v13 << 16);
      if ( (_DWORD)v3 )
      {
        if ( (sub_1003A386C(a1, v12 | (v13 << 16), v8) & 1) == 0 )
          break;
      }
      if ( !--v10 )
      {
        v3 = 1;
        while ( (unsigned int)sub_1003A386C(a1, v3, v8) )
        {
          v3 = (unsigned int)(v3 + 1);
          if ( (_DWORD)v3 == 0x1000000 )
            return 0;
        }
        return v3;
      }
    }
  }
  return v3;
}
