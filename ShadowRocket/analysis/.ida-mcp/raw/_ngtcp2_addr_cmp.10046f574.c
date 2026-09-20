// _ngtcp2_addr_cmp @ 0x10046f574
__int64 __fastcall ngtcp2_addr_cmp(__int64 *a1, __int64 *a2)
{
  __int64 v2; // x8
  __int64 v3; // x9
  int v4; // w10
  unsigned int v5; // w10
  unsigned int v6; // w11
  bool v7; // cf
  _BOOL4 v8; // w10
  int v9; // w11
  int v10; // w10
  unsigned __int64 v12; // x10
  unsigned __int64 v13; // x11
  bool v14; // zf
  _BOOL4 v15; // w10
  int v16; // w8
  int v17; // w9
  unsigned int v18; // w11
  __int64 v19; // x0

  v2 = *a1;
  v3 = *a2;
  v4 = *(unsigned __int8 *)(*a1 + 1);
  if ( v4 != *(unsigned __int8 *)(*a2 + 1) )
    return 4;
  if ( v4 == 30 )
  {
    v12 = bswap64(*(_QWORD *)(v2 + 8));
    v13 = bswap64(*(_QWORD *)(v3 + 8));
    if ( v12 == v13 && (v12 = bswap64(*(_QWORD *)(v2 + 16)), v13 = bswap64(*(_QWORD *)(v3 + 16)), v12 == v13) )
    {
      v10 = 0;
    }
    else if ( v12 < v13 )
    {
      v10 = -1;
    }
    else
    {
      v10 = 1;
    }
  }
  else
  {
    if ( v4 != 2 )
    {
      v19 = ngtcp2_unreachable_fail("ngtcp2_addr.c", 113, "ngtcp2_addr_cmp");
      return ngtcp2_addr_empty(v19);
    }
    v5 = bswap32(*(_DWORD *)(v2 + 4));
    v6 = bswap32(*(_DWORD *)(v3 + 4));
    v7 = v5 >= v6;
    v8 = v5 > v6;
    v9 = !v7;
    v10 = v8 - v9;
  }
  v14 = v10 == 0;
  v15 = v10 != 0;
  v16 = *(unsigned __int16 *)(v2 + 2);
  v17 = *(unsigned __int16 *)(v3 + 2);
  if ( v14 )
    v18 = 2;
  else
    v18 = 3;
  if ( v16 == v17 )
    return v15;
  else
    return v18;
}
