// _nghttp3_map_insert @ 0x100466724
__int64 __fastcall nghttp3_map_insert(_QWORD *a1, __int64 a2, __int64 a3)
{
  __int64 v6; // x8
  __int64 result; // x0
  __int64 v8; // x1
  __int64 v9; // x0

  if ( !a3 )
    sub_1005269F8();
  v6 = a1[6];
  if ( a1[5] + 1LL >= (1LL << v6) - ((unsigned __int64)(1LL << v6) >> 3) )
  {
    if ( v6 )
      v8 = v6 + 1;
    else
      v8 = 4;
    result = sub_1004667EC(a1, v8);
    if ( !(_DWORD)result )
    {
      v9 = sub_1004668DC(a1, a2, a3);
      return (unsigned int)v9 & (unsigned int)(v9 >> 63);
    }
  }
  else
  {
    result = sub_1004668DC(a1, a2, a3);
    if ( (result & 0x8000000000000000LL) == 0 )
    {
      if ( *(unsigned __int8 *)(a1[2] + result) >= 0x81u )
        return sub_1004667EC(a1, a1[6] + 1LL);
      else
        return 0;
    }
  }
  return result;
}
