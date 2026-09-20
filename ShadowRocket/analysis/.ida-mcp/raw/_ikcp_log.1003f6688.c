// _ikcp_log @ 0x1003f6688
__int64 __fastcall ikcp_log(__int64 result, int a2, char *a3, int a4, int a5, int a6, int a7, int a8, char a9)
{
  __int64 v9; // x19
  char v10[1024]; // [xsp+8h] [xbp-418h] BYREF

  if ( (*(_DWORD *)(result + 248) & a2) != 0 )
  {
    v9 = result;
    if ( *(_QWORD *)(result + 264) )
    {
      __vsprintf_chk(v10, 0, 0x400u, a3, &a9);
      return (*(__int64 (__fastcall **)(char *, __int64, _QWORD))(v9 + 264))(v10, v9, *(_QWORD *)(v9 + 216));
    }
  }
  return result;
}
