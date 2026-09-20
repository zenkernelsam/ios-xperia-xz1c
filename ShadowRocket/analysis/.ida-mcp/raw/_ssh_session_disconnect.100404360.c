// _ssh_session_disconnect @ 0x100404360 size=0xec
__int64 __fastcall ssh_session_disconnect(__int64 result, char *__s)
{
  __int64 v2; // x19
  const char *v3; // x20
  size_t v4; // x21
  int v5; // [xsp+8h] [xbp-138h] BYREF
  char v6; // [xsp+Ch] [xbp-134h]
  char v7; // [xsp+Dh] [xbp-133h]
  char v8; // [xsp+Eh] [xbp-132h]
  char v9; // [xsp+Fh] [xbp-131h]
  char v10; // [xsp+10h] [xbp-130h]
  _BYTE v11[247]; // [xsp+11h] [xbp-12Fh] BYREF

  if ( result )
  {
    v2 = result;
    if ( *(_DWORD *)(result + 1864) )
    {
      v3 = __s;
      if ( __s )
      {
        v4 = strlen(__s);
      }
      else
      {
        v4 = 0;
        v3 = "";
      }
      v5 = 1;
      v6 = 11;
      v7 = BYTE3(v4);
      v8 = BYTE2(v4);
      v9 = BYTE1(v4);
      v10 = v4;
      __memcpy_chk(v11, v3, v4, 247);
      *(_DWORD *)&v11[v4] = 0;
      return sub_100401CA4(v2, &v5, v4 + 13);
    }
  }
  return result;
}