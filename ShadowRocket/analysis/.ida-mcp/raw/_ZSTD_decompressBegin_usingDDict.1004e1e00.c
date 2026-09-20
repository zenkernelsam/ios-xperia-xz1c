// _ZSTD_decompressBegin_usingDDict @ 0x1004e1e00
__int64 __fastcall ZSTD_decompressBegin_usingDDict(__int64 a1, __int64 a2)
{
  __int64 v4; // x22
  __int64 v5; // x21
  __int64 v6; // x8

  v4 = a1 + 28672;
  if ( a2 )
  {
    v5 = ZSTD_DDict_dictContent(a2);
    *(_DWORD *)(v4 + 1532) = *(_QWORD *)(a1 + 29912) != v5 + ZSTD_DDict_dictSize(a2);
  }
  v6 = 5;
  if ( *(_DWORD *)(v4 + 1432) )
    v6 = 1;
  *(_QWORD *)(a1 + 29920) = v6;
  *(_OWORD *)(a1 + 29888) = 0u;
  *(_OWORD *)(a1 + 29976) = 0u;
  *(_OWORD *)(a1 + 29904) = 0u;
  *(_DWORD *)(a1 + 10296) = 201326604;
  *(_DWORD *)(v4 + 1528) = 0;
  *(_OWORD *)(v4 + 1320) = xmmword_1006751A0;
  *(_DWORD *)(v4 + 1504) = 1;
  *(_QWORD *)(a1 + 26684) = 0x400000001LL;
  *(_DWORD *)(a1 + 26692) = 8;
  *(_QWORD *)a1 = a1 + 32;
  *(_QWORD *)(a1 + 8) = a1 + 6192;
  *(_QWORD *)(a1 + 16) = a1 + 4136;
  *(_QWORD *)(a1 + 24) = a1 + 10296;
  if ( a2 )
    ZSTD_copyDDictParameters(a1, a2);
  return 0;
}
