// sub_10017B7B0 @ 0x10017b7b0
__int64 __fastcall sub_10017B7B0(__int64 a1, __int64 a2)
{
  __int64 v2; // x21
  __int64 result; // x0
  _BYTE *v6; // x22
  bool v7; // zf
  int v8; // w0
  unsigned int v9; // w9
  unsigned int v10; // w8
  unsigned int v11; // w10
  __int64 v12; // x8
  char v13; // w23
  __int64 v14; // [xsp+8h] [xbp-38h] BYREF

  v2 = *(_QWORD *)(a1 + 16);
  if ( !*(_BYTE *)(v2 + 112) )
    return 1;
  if ( dword_10055F6C0[*(unsigned __int8 *)(v2 + 112)] )
  {
    if ( *(_BYTE *)(a1 + 25) )
      return sub_1001108A8(a1, a2);
    else
      return sub_100110978(a1, a2);
  }
  if ( *(_BYTE *)(v2 + 112) == 1 )
  {
    sub_1001D9E9C(*(_QWORD *)(a1 + 16), *(_QWORD *)(a2 + 32), *(_QWORD *)(a2 + 16));
    return 1;
  }
  if ( *(_BYTE *)(a1 + 24) != 2 && !*(_BYTE *)(a1 + 25) )
  {
    sub_10017A670(a1, a2);
    return 1;
  }
  v6 = *(_BYTE **)a1;
  if ( *(_BYTE *)(v2 + 117) )
    v7 = v6 == 0;
  else
    v7 = 1;
  if ( !v7 && *v6 != 3 )
  {
    v14 = 0;
    v8 = sub_10017A4E0(v6, *(_QWORD *)(a2 + 32), *(_QWORD *)(a2 + 16), &v14);
    if ( v8 )
    {
      if ( v8 == 1 )
      {
        sub_1000C189C(a2, 0);
        goto LABEL_20;
      }
      result = 0;
    }
    else
    {
      result = 1;
    }
    *(_QWORD *)(a2 + 16) = 0;
    return result;
  }
LABEL_20:
  v9 = *(unsigned __int8 *)(a1 + 30);
  v10 = *(unsigned __int8 *)(a1 + 27);
  if ( v9 < v10 )
  {
    v11 = v10 - v9;
    v12 = a1 + *(unsigned __int8 *)(a1 + 30);
    if ( *(_QWORD *)(a2 + 16) < (unsigned __int64)(int)v11 )
    {
      sub_1000C17A8(a2, (void *)(v12 + 32));
      *(_BYTE *)(a1 + 30) += *(_BYTE *)(a2 + 16);
      return 1;
    }
    v13 = v11;
    sub_1000C17A8(a2, (void *)(v12 + 32));
    *(_BYTE *)(a1 + 30) += v13;
    v10 = *(unsigned __int8 *)(a1 + 27);
  }
  sub_10017A8E4(a1, (void *)(a1 + 32), v10);
  if ( *(_QWORD *)(a2 + 16) )
    sub_10017A670(a1, a2);
  if ( !*(_BYTE *)(a1 + 25) )
    return 1;
  *(_BYTE *)(a1 + 30) = 0;
  result = 1;
  if ( *(_BYTE *)(v2 + 117) && v6 )
    *v6 = 0;
  return result;
}
