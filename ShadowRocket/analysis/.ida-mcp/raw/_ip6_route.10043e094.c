// _ip6_route @ 0x10043e094
__int64 __fastcall ip6_route(__int64 a1, __int64 a2)
{
  __int64 result; // x0
  __int64 v4; // x9
  __int64 v5; // x10
  _BYTE *v6; // x10
  __int64 v7; // x11
  unsigned __int8 *v8; // x10
  __int64 v9; // x11

  result = netif_list;
  if ( netif_list )
  {
    if ( !*(_QWORD *)netif_list )
    {
      if ( (~*(unsigned __int8 *)(netif_list + 211) & 5) == 0
        && (!*(_BYTE *)(a2 + 16) || *(unsigned __int8 *)(a2 + 16) == (unsigned __int8)(*(_BYTE *)(netif_list + 214) + 1)) )
      {
        return result;
      }
      return 0;
    }
    if ( *(_BYTE *)(a2 + 16) )
    {
      do
      {
        if ( *(unsigned __int8 *)(a2 + 16) == (unsigned __int8)(*(_BYTE *)(result + 214) + 1)
          && (~*(unsigned __int8 *)(result + 211) & 5) == 0 )
        {
          break;
        }
        result = *(_QWORD *)result;
      }
      while ( result );
      return result;
    }
  }
  else if ( *(_BYTE *)(a2 + 16) )
  {
    return 0;
  }
  if ( (*(_DWORD *)a2 & 0xC0FF) != 0x80FE
    && (*(_DWORD *)a2 & 0x8FFF) != 0x1FF
    && (*(_DWORD *)a2 & 0x8FFF) != 0x2FF
    && (*(_DWORD *)a1 & 0xC0FF) != 0x80FE
    && (*(_DWORD *)a1 || *(_DWORD *)(a1 + 4) || *(_DWORD *)(a1 + 8) || *(_DWORD *)(a1 + 12) != 0x1000000) )
  {
    if ( netif_list )
    {
      while ( (~*(unsigned __int8 *)(result + 211) & 5) != 0 )
      {
LABEL_47:
        result = *(_QWORD *)result;
        if ( !result )
          goto LABEL_48;
      }
      v6 = (_BYTE *)(result + 96);
      v7 = 152;
      while ( (*(_BYTE *)(result + v7) & 0x10) == 0
           || *(_DWORD *)a2 != *((_DWORD *)v6 - 4)
           || *(_DWORD *)(a2 + 4) != *((_DWORD *)v6 - 3)
           || *v6 )
      {
        ++v7;
        v6 += 24;
        if ( v7 == 155 )
          goto LABEL_47;
      }
      return result;
    }
LABEL_48:
    result = nd6_find_route(a2);
    if ( result )
      return result;
    if ( *(_DWORD *)a1 || *(_DWORD *)(a1 + 4) || *(_DWORD *)(a1 + 8) || *(_DWORD *)(a1 + 12) )
    {
      result = netif_list;
      if ( netif_list )
      {
        while ( (~*(unsigned __int8 *)(result + 211) & 5) != 0 )
        {
LABEL_63:
          result = *(_QWORD *)result;
          if ( !result )
            goto LABEL_64;
        }
        v8 = (unsigned __int8 *)(result + 96);
        v9 = 152;
        while ( (*(_BYTE *)(result + v9) & 0x10) == 0
             || *(_DWORD *)a1 != *((_DWORD *)v8 - 4)
             || *(_DWORD *)(a1 + 4) != *((_DWORD *)v8 - 3)
             || *(_DWORD *)(a1 + 8) != *((_DWORD *)v8 - 2)
             || *(_DWORD *)(a1 + 12) != *((_DWORD *)v8 - 1)
             || *(unsigned __int8 *)(a1 + 16) != *v8 )
        {
          v8 += 24;
          if ( ++v9 == 155 )
            goto LABEL_63;
        }
        return result;
      }
    }
LABEL_64:
    if ( netif_default )
    {
      if ( (~*(unsigned __int8 *)(netif_default + 211) & 5) != 0 )
        return 0;
      else
        return netif_default;
    }
    return 0;
  }
  if ( *(_BYTE *)(a1 + 16) )
  {
    if ( netif_list )
    {
      do
      {
        if ( (~*(unsigned __int8 *)(result + 211) & 5) == 0
          && *(unsigned __int8 *)(a1 + 16) == (unsigned __int8)(*(_BYTE *)(result + 214) + 1) )
        {
          break;
        }
        result = *(_QWORD *)result;
      }
      while ( result );
    }
  }
  else if ( netif_list )
  {
    while ( (~*(unsigned __int8 *)(result + 211) & 5) != 0 )
    {
LABEL_33:
      result = *(_QWORD *)result;
      if ( !result )
        return result;
    }
    v4 = 80;
    v5 = 152;
    while ( (*(_BYTE *)(result + v5) & 0x10) == 0
         || *(_DWORD *)a1 != *(_DWORD *)(result + v4)
         || *(_DWORD *)(a1 + 4) != *(_DWORD *)(result + v4 + 4)
         || *(_DWORD *)(a1 + 8) != *(_DWORD *)(result + v4 + 8)
         || *(_DWORD *)(a1 + 12) != *(_DWORD *)(result + v4 + 12) )
    {
      ++v5;
      v4 += 24;
      if ( v5 == 155 )
        goto LABEL_33;
    }
  }
  return result;
}
