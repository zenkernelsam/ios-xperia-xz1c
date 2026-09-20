// _http_simple_client_decode @ 0x1004a0a80
__int64 __fastcall http_simple_client_decode(__int64 a1, char **a2, __int64 a3, __int64 a4, _DWORD *a5)
{
  char *v6; // x20
  __int64 v7; // x21
  char *v8; // x0

  v6 = *a2;
  v7 = *(_QWORD *)(a1 + 72);
  *a5 = 0;
  if ( !*(_DWORD *)(v7 + 4) )
  {
    v8 = strstr(v6, "\r\n\r\n");
    if ( v8 )
    {
      *(_DWORD *)(v7 + 4) = 1;
      a3 = (unsigned int)((_DWORD)v6 - ((_DWORD)v8 + 4) + a3);
      memmove(v6, v8 + 4, (int)a3);
    }
    else
    {
      return 0;
    }
  }
  return a3;
}
