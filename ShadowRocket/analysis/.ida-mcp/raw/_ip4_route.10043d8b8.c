// _ip4_route @ 0x10043d8b8
__int64 __fastcall ip4_route(_DWORD *a1)
{
  __int64 result; // x0
  int v3; // w10
  int v4; // w12

  result = netif_list;
  if ( netif_list )
  {
    while ( 1 )
    {
      v3 = *(unsigned __int8 *)(result + 211);
      if ( (~v3 & 5) == 0 )
      {
        v4 = *(_DWORD *)(result + 8);
        if ( v4 )
        {
          if ( ((*a1 ^ v4) & *(_DWORD *)(result + 32)) == 0 || (v3 & 2) == 0 && *a1 == *(_DWORD *)(result + 56) )
            break;
        }
      }
      result = *(_QWORD *)result;
      if ( !result )
        goto LABEL_8;
    }
  }
  else
  {
LABEL_8:
    if ( netif_default && (~*(unsigned __int8 *)(netif_default + 211) & 5) == 0 && *(_DWORD *)(netif_default + 8) )
    {
      if ( *(_BYTE *)a1 == 127 )
        return 0;
      else
        return netif_default;
    }
    else
    {
      return 0;
    }
  }
  return result;
}
