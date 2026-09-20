// _magicsock_get_peer_path_rtt @ 0x10039e89c
__int64 __fastcall magicsock_get_peer_path_rtt(__int64 a1, _QWORD *a2, _DWORD *a3, _DWORD *a4)
{
  __int64 result; // x0
  int v8; // w8

  if ( a3 )
    *a3 = 0;
  if ( a4 )
    *a4 = 0;
  result = 0;
  if ( a1 )
  {
    if ( a2 )
    {
      result = endpoint_get_peer(*(_QWORD *)(a1 + 263824), a2);
      if ( result )
      {
        result = endpoint_get_best(result);
        if ( result )
        {
          if ( a3 )
          {
            v8 = *(_DWORD *)result;
            if ( (unsigned int)(*(_DWORD *)result - 1) >= 4 )
              v8 = 0;
            *a3 = v8;
          }
          if ( a4 )
          {
            if ( *(_DWORD *)result != 3 )
              *a4 = *(_DWORD *)(result + 96);
          }
          return 1;
        }
      }
    }
  }
  return result;
}
