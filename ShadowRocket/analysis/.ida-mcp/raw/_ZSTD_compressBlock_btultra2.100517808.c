// _ZSTD_compressBlock_btultra2 @ 0x100517808
__int64 __fastcall ZSTD_compressBlock_btultra2(__int64 a1, _QWORD *a2, __int64 *a3, __int64 a4, unsigned __int64 a5)
{
  int v10; // w9
  int v13; // w8
  __int64 v15; // [xsp+8h] [xbp-48h] BYREF
  int v16; // [xsp+10h] [xbp-40h]

  if ( !*(_DWORD *)(a1 + 196) && a2[1] == *a2 )
  {
    v10 = *(_DWORD *)(a1 + 24);
    if ( v10 == *(_DWORD *)(a1 + 28) && a5 >= 9 && v10 == (_DWORD)a4 - *(_DWORD *)(a1 + 8) )
    {
      v15 = *a3;
      v16 = *((_DWORD *)a3 + 2);
      sub_100516A8C(a1, a2, &v15, a4, a5, 0);
      ZSTD_resetSeqStore((__int64)a2);
      *(_QWORD *)(a1 + 8) -= a5;
      v13 = *(_DWORD *)(a1 + 24) + a5;
      *(_DWORD *)(a1 + 24) = v13;
      *(_DWORD *)(a1 + 28) = v13;
      *(_DWORD *)(a1 + 44) = v13;
    }
  }
  return sub_100516A8C(a1, a2, a3, a4, a5, 0);
}
