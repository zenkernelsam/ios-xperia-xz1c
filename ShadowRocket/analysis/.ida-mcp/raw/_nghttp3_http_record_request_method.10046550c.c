// _nghttp3_http_record_request_method @ 0x10046550c
__int64 __fastcall nghttp3_http_record_request_method(__int64 result, __int64 a2, __int64 a3)
{
  _QWORD *i; // x8
  int *v4; // x11
  int v5; // w12
  int v6; // w11
  __int64 v8; // x9
  int *v9; // x8
  int v10; // w9
  int v11; // w8
  int v13; // w8

  if ( !a3 )
    return result;
  for ( i = (_QWORD *)(a2 + 16); ; i += 5 )
  {
    if ( *i == 7 )
    {
      v4 = (int *)*(i - 2);
      if ( *((_BYTE *)v4 + 6) == 100 )
      {
        v5 = *v4;
        v6 = *((unsigned __int16 *)v4 + 2);
        if ( v5 == 1952804154 && v6 == 28520 )
          break;
      }
    }
    if ( !--a3 )
      return result;
  }
  v8 = i[1];
  if ( v8 == 4 )
  {
    if ( *(_DWORD *)*(i - 1) != 1145128264 )
      return result;
    v13 = 256;
LABEL_21:
    *(_DWORD *)(result + 636) |= v13;
    return result;
  }
  if ( v8 == 7 )
  {
    v9 = (int *)*(i - 1);
    v10 = *v9;
    v11 = *(int *)((char *)v9 + 3);
    if ( v10 == 1313754947 && v11 == 1413694798 )
    {
      v13 = 128;
      goto LABEL_21;
    }
  }
  return result;
}
