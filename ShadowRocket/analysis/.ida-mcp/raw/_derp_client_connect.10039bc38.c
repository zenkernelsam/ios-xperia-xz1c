// _derp_client_connect @ 0x10039bc38
__int64 __fastcall derp_client_connect(__int64 a1, const char *a2, __int16 a3, char *a4, size_t a5)
{
  int v9; // w0
  __int64 v10; // x8

  *(_WORD *)(a1 + 65680) = a3;
  strncpy((char *)(a1 + 65682), a2, 0xFFu);
  *(_DWORD *)a1 = 1;
  v9 = snprintf(a4, a5, "GET /derp HTTP/1.1\r\nHost: %s\r\nUpgrade: DERP\r\nConnection: Upgrade\r\n\r\n", a2);
  v10 = (unsigned int)v9;
  if ( (unsigned int)v9 >= a5 )
    v10 = 0;
  if ( v9 >= 0 )
    return v10;
  else
    return 0;
}
