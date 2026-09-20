// _nghttp2_http_record_request_method @ 0x100457fdc
__int64 __fastcall nghttp2_http_record_request_method(__int64 result, __int64 a2)
{
  int v2; // w8
  __int64 v3; // x9
  __int64 v4; // x8
  __int64 v5; // x9
  _QWORD *i; // x8
  int *v7; // x12
  int v8; // w13
  int v9; // w12
  __int64 v11; // x9
  int *v12; // x8
  int v13; // w9
  int v14; // w8
  int v16; // w8

  v2 = *(unsigned __int8 *)(a2 + 12);
  if ( v2 == 1 )
  {
    v3 = 48;
    v4 = 40;
  }
  else
  {
    if ( v2 != 5 )
      return result;
    v3 = 32;
    v4 = 24;
  }
  v5 = *(_QWORD *)(a2 + v3);
  if ( v5 )
  {
    for ( i = (_QWORD *)(*(_QWORD *)(a2 + v4) + 16LL); ; i += 5 )
    {
      if ( *i == 7 )
      {
        v7 = (int *)*(i - 2);
        if ( *((_BYTE *)v7 + 6) == 100 )
        {
          v8 = *v7;
          v9 = *((unsigned __int16 *)v7 + 2);
          if ( v8 == 1952804154 && v9 == 28520 )
            break;
        }
      }
      if ( !--v5 )
        return result;
    }
    v11 = i[1];
    if ( v11 == 4 )
    {
      if ( *(_DWORD *)*(i - 1) != 1145128264 )
        return result;
      v16 = 256;
    }
    else
    {
      if ( v11 != 7 )
        return result;
      v12 = (int *)*(i - 1);
      v13 = *v12;
      v14 = *(int *)((char *)v12 + 3);
      if ( v13 != 1313754947 || v14 != 1413694798 )
        return result;
      v16 = 128;
    }
    *(_DWORD *)(result + 112) |= v16;
  }
  return result;
}
