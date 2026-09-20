// _netif_find @ 0x100441d7c
__int64 __fastcall netif_find(__int64 result)
{
  unsigned __int8 *v1; // x19
  unsigned __int8 v2; // w8

  if ( result )
  {
    v1 = (unsigned __int8 *)result;
    v2 = atoi((const char *)(result + 2));
    if ( v2 || v1[2] == 48 )
    {
      for ( result = netif_list; result; result = *(_QWORD *)result )
      {
        if ( *(unsigned __int8 *)(result + 214) == v2
          && *v1 == *(unsigned __int8 *)(result + 212)
          && v1[1] == *(unsigned __int8 *)(result + 213) )
        {
          break;
        }
      }
    }
    else
    {
      return 0;
    }
  }
  return result;
}
