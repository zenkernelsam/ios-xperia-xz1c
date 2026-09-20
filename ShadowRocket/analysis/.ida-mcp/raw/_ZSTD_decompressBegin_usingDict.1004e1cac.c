// _ZSTD_decompressBegin_usingDict @ 0x1004e1cac
__int64 __fastcall ZSTD_decompressBegin_usingDict(__int64 a1, char *a2, unsigned __int64 a3)
{
  __int64 result; // x0
  __int64 v5; // x8
  unsigned __int64 DEntropy; // x0
  char *v9; // x8
  __int64 v10; // x10
  __int64 v11; // x9

  result = 0;
  v5 = 5;
  if ( *(_DWORD *)(a1 + 30104) )
    v5 = 1;
  *(_QWORD *)(a1 + 29920) = v5;
  *(_QWORD *)(a1 + 26684) = 0x400000001LL;
  *(_DWORD *)(a1 + 26692) = 8;
  *(_OWORD *)(a1 + 29888) = 0u;
  *(_OWORD *)(a1 + 29904) = 0u;
  *(_OWORD *)(a1 + 29976) = 0u;
  *(_DWORD *)(a1 + 10296) = 201326604;
  *(_DWORD *)(a1 + 30200) = 0;
  *(_OWORD *)(a1 + 29992) = xmmword_1006751A0;
  *(_DWORD *)(a1 + 30176) = 1;
  *(_QWORD *)a1 = a1 + 32;
  *(_QWORD *)(a1 + 8) = a1 + 6192;
  *(_QWORD *)(a1 + 16) = a1 + 4136;
  *(_QWORD *)(a1 + 24) = a1 + 10296;
  if ( a2 && a3 )
  {
    if ( a3 >= 8 && *(_DWORD *)a2 == -332356553 )
    {
      *(_DWORD *)(a1 + 30200) = *((_DWORD *)a2 + 1);
      DEntropy = ZSTD_loadDEntropy(a1 + 32, (__int64)a2, a3);
      if ( DEntropy > 0xFFFFFFFFFFFFFF88LL )
        return -30;
      v9 = &a2[DEntropy];
      *(_QWORD *)(a1 + 30000) = 0x100000001LL;
      v10 = *(_QWORD *)(a1 + 29888);
      v11 = *(_QWORD *)(a1 + 29896);
    }
    else
    {
      v11 = 0;
      v10 = 0;
      v9 = a2;
    }
    result = 0;
    *(_QWORD *)(a1 + 29912) = v10;
    *(_QWORD *)(a1 + 29904) = &v9[v11 - v10];
    *(_QWORD *)(a1 + 29896) = v9;
    *(_QWORD *)(a1 + 29888) = &a2[a3];
  }
  return result;
}
