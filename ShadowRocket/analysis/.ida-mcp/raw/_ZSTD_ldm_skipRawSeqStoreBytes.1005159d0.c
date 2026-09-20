// _ZSTD_ldm_skipRawSeqStoreBytes @ 0x1005159d0
__int64 __fastcall ZSTD_ldm_skipRawSeqStoreBytes(__int64 result, int a2)
{
  unsigned int v2; // w12
  unsigned __int64 v3; // x8
  unsigned __int64 v4; // x11
  bool v5; // cf
  unsigned __int64 v6; // x8
  __int64 v7; // x9
  unsigned __int64 v8; // x10
  __int64 v9; // x11
  unsigned int v10; // w13
  unsigned int v11; // w13

  v2 = *(_DWORD *)(result + 16) + a2;
  if ( !v2 )
    goto LABEL_12;
  v3 = *(_QWORD *)(result + 24);
  v4 = *(_QWORD *)(result + 8);
  v5 = v3 >= v4;
  v6 = v3 - v4;
  v7 = v5 ? v6 : 0LL;
  v8 = v4 + 1;
  v9 = 12 * v4;
  while ( v7 )
  {
    v10 = *(_DWORD *)(*(_QWORD *)result + v9 + 8) + *(_DWORD *)(*(_QWORD *)result + v9 + 4);
    v5 = v2 >= v10;
    v11 = v2 - v10;
    if ( !v5 )
    {
      *(_QWORD *)(result + 16) = v2;
      break;
    }
    --v6;
    *(_QWORD *)(result + 8) = v8;
    --v7;
    ++v8;
    v9 += 12;
    v2 = v11;
    if ( !v11 )
      goto LABEL_12;
  }
  if ( !v6 )
LABEL_12:
    *(_QWORD *)(result + 16) = 0;
  return result;
}
