// _endpoint_addr_equal @ 0x10039d640
bool __fastcall endpoint_addr_equal(__int64 a1, __int64 a2)
{
  __int64 v2; // x8
  int v3; // w9
  int v5; // w8
  int v6; // w9

  v2 = 0;
  if ( a1 && a2 )
  {
    v3 = *(_DWORD *)a1;
    if ( *(_DWORD *)a1 != *(_DWORD *)a2 )
      return 0;
    v2 = 0;
    if ( v3 > 2 )
    {
      if ( v3 != 3 )
      {
        if ( v3 != 4 )
          return v2;
        if ( *(unsigned __int8 *)(a1 + 68) != *(unsigned __int8 *)(a2 + 68)
          || *(unsigned __int16 *)(a1 + 24) != *(unsigned __int16 *)(a2 + 24)
          || *(_DWORD *)(a1 + 32) != *(_DWORD *)(a2 + 32) )
        {
          return 0;
        }
        if ( *(_QWORD *)(a1 + 8) != *(_QWORD *)(a2 + 8) || *(_QWORD *)(a1 + 16) != *(_QWORD *)(a2 + 16) )
          return 0;
        return *(_QWORD *)(a1 + 36) == *(_QWORD *)(a2 + 36)
            && *(_QWORD *)(a1 + 44) == *(_QWORD *)(a2 + 44)
            && *(_QWORD *)(a1 + 52) == *(_QWORD *)(a2 + 52)
            && *(_QWORD *)(a1 + 60) == *(_QWORD *)(a2 + 60);
      }
      v5 = *(unsigned __int16 *)(a1 + 8);
      v6 = *(unsigned __int16 *)(a2 + 8);
    }
    else
    {
      if ( v3 != 1 )
      {
        if ( v3 != 2 )
          return v2;
        if ( *(_QWORD *)(a1 + 8) != *(_QWORD *)(a2 + 8) || *(_QWORD *)(a1 + 16) != *(_QWORD *)(a2 + 16) )
          return 0;
        v5 = *(unsigned __int16 *)(a1 + 24);
        v6 = *(unsigned __int16 *)(a2 + 24);
        return v5 == v6;
      }
      if ( *(_DWORD *)(a1 + 8) != *(_DWORD *)(a2 + 8) )
        return 0;
      v5 = *(unsigned __int16 *)(a1 + 12);
      v6 = *(unsigned __int16 *)(a2 + 12);
    }
    return v5 == v6;
  }
  return v2;
}
