// _ssh_chachapoly_init_raw @ 0x1003fdda8
__int64 __fastcall ssh_chachapoly_init_raw(
        __int64 a1,
        _DWORD *a2,
        __int64 a3,
        __int64 a4,
        __int64 a5,
        __int64 a6,
        __int64 a7,
        __int64 a8,
        __int64 a9,
        __int64 a10,
        __int64 a11,
        __int64 a12)
{
  if ( a3 != 64 )
    return 0xFFFFFFFFLL;
  ssh_chacha_keysetup(a1, a2, 256);
  ssh_chacha_keysetup(a1 + 64, a2 + 8, 256);
  return 0;
}
