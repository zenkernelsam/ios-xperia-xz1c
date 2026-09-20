// _ZSTD_getFrameContentSize @ 0x1004e0dc4
__int64 __fastcall ZSTD_getFrameContentSize(char *__src, size_t __n)
{
  size_t FrameHeader_advanced; // x0
  __int64 v3; // x8
  __int64 v5; // [xsp+0h] [xbp-30h] BYREF
  int v6; // [xsp+14h] [xbp-1Ch]

  FrameHeader_advanced = ZSTD_getFrameHeader_advanced((__int64)&v5, __src, __n, 0);
  if ( v6 == 1 )
    v3 = 0;
  else
    v3 = v5;
  if ( FrameHeader_advanced )
    return -2;
  else
    return v3;
}
