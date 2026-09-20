// _control_find_peer_by_stable_id @ 0x1003956d0
__int64 __fastcall control_find_peer_by_stable_id(__int64 a1, char *__s2)
{
  __int64 i; // x20
  __int64 v4; // x21

  i = 0;
  if ( a1 && __s2 )
  {
    if ( *__s2 && *(_BYTE *)(a1 + 128040) == 1 && (v4 = *(unsigned int *)(a1 + 64264), (int)v4 >= 1) )
    {
      for ( i = a1 + 1800; strcmp((const char *)(i + 8), __s2); i += 976 )
      {
        if ( !--v4 )
          return 0;
      }
    }
    else
    {
      return 0;
    }
  }
  return i;
}
