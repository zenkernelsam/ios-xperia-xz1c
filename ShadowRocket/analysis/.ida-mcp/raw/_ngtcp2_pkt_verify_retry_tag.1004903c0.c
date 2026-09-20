// _ngtcp2_pkt_verify_retry_tag @ 0x1004903c0
__int64 __fastcall ngtcp2_pkt_verify_retry_tag(
        int a1,
        __int64 *a2,
        __int64 a3,
        unsigned __int64 a4,
        __int64 (__fastcall *a5)(__int128 *, __int64, __int64, const char *, _QWORD, const char *, __int64, char *, __int64),
        __int64 a6,
        __int64 a7)
{
  __int64 v10; // x2
  __int64 result; // x0
  __int64 v16; // x0
  __int64 v17; // x0
  const char *v18; // x5
  __int128 v19; // [xsp+Ch] [xbp-644h] BYREF
  char v20; // [xsp+1Ch] [xbp-634h] BYREF
  _BYTE v21[3]; // [xsp+1Dh] [xbp-633h] BYREF

  if ( a4 <= 0xF )
    sub_10052B318();
  v10 = *a2;
  if ( a4 + *a2 - 1516 < 0xFFFFFFFFFFFFFA23LL )
    return 4294967093LL;
  v20 = *a2;
  v16 = ngtcp2_cpymem(v21, a2 + 1, v10);
  v17 = ngtcp2_cpymem(v16, a3, a4 - 16);
  if ( a1 == 1798521807 )
    v18 = "\xD8\x69i\xBC-|m\x99\x90\xEF\xB0\x4A";
  else
    v18 = "F\x15\x99\xD3\x5Dc+\xF2\x23\x98\x25\xBB";
  result = a5(&v19, a6, a7, "", 0, v18, 12, &v20, v17 - (_QWORD)&v20);
  if ( !(_DWORD)result )
  {
    if ( *((_OWORD *)a2 + 3) - v19 == 0 )
      return 0;
    else
      return 4294967093LL;
  }
  return result;
}
