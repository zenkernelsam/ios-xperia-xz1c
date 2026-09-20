// _blake2s @ 0x100392e94
__int64 __fastcall blake2s(__int64 a1, __int64 a2, __int64 a3, unsigned __int64 a4, char *a5, __int64 a6)
{
  _BYTE v10[120]; // [xsp+0h] [xbp-A0h] BYREF

  if ( (unsigned int)blake2s_init((__int64)v10, a2, a3, a4) )
    return 0xFFFFFFFFLL;
  blake2s_update((__int64)v10, a5, a6);
  blake2s_final((__int64)v10, a1);
  return 0;
}
