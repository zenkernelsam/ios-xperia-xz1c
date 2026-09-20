// _ssh_chachapoly_get_length_raw @ 0x1003fdf7c
__int64 __fastcall ssh_chachapoly_get_length_raw(
        __int64 a1,
        _DWORD *a2,
        unsigned __int64 a3,
        __int64 *a4,
        unsigned __int64 a5)
{
  __int64 v9; // x4
  __int64 v10; // x5
  __int64 v11; // x6
  __int64 v12; // x7
  __int64 v13; // [xsp+0h] [xbp-40h]
  __int64 v14; // [xsp+8h] [xbp-38h] BYREF
  __int64 var30[8]; // [xsp+10h] [xbp-30h] BYREF

  if ( a5 < 4 )
    return 0xFFFFFFFFLL;
  var30[0] = bswap64(a3);
  ssh_chacha_ivsetup((_DWORD *)(a1 + 64), var30, 0);
  ssh_chacha_encrypt_bytes(
    (_DWORD *)(a1 + 64),
    a4,
    (__int64 *)((char *)&v14 + 4),
    4u,
    v9,
    v10,
    v11,
    v12,
    v13,
    v14,
    var30[0],
    var30[1],
    var30[2],
    var30[3],
    var30[4],
    var30[5],
    var30[6],
    var30[7]);
  *a2 = bswap32(HIDWORD(v14));
  return 0;
}
