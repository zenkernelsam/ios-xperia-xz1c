// _ss_sha1_hash_func @ 0x10049b4f0
__int64 __fastcall ss_sha1_hash_func(__int64 a1, __int64 a2, int a3)
{
  __int128 v5; // [xsp+4h] [xbp-2Ch] BYREF
  int v6; // [xsp+14h] [xbp-1Ch]

  sub_1002E9FF0(a2, a3, &v5);
  *(_OWORD *)a1 = v5;
  *(_DWORD *)(a1 + 16) = v6;
  return 0;
}
