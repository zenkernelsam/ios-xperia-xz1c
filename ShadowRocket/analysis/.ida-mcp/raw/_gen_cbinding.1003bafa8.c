// _gen_cbinding @ 0x1003bafa8
__int64 __fastcall gen_cbinding(__int64 a1, int a2, __int64 a3, __int64 a4)
{
  __int64 v7; // x26
  __int64 v8; // x22
  __int64 v10; // [xsp+0h] [xbp-50h] BYREF
  __int64 v11; // [xsp+8h] [xbp-48h]

  if ( a2 >= 1 )
  {
    v7 = (unsigned int)a2;
    do
    {
      v8 = jv_mem_alloc(160);
      *(_QWORD *)v8 = 0;
      *(_QWORD *)(v8 + 8) = 0;
      *(_DWORD *)(v8 + 16) = 34;
      *(_DWORD *)(v8 + 152) = -1;
      *(_QWORD *)(v8 + 88) = 0;
      *(_QWORD *)(v8 + 96) = 0;
      *(_QWORD *)(v8 + 104) = -1;
      *(_OWORD *)(v8 + 112) = 0u;
      *(_OWORD *)(v8 + 128) = 0u;
      *(_QWORD *)(v8 + 72) = -1;
      *(_QWORD *)(v8 + 80) = 0;
      *(_QWORD *)(v8 + 56) = a1;
      *(_QWORD *)(v8 + 64) = 0;
      *(_QWORD *)(v8 + 88) = strdup(*(const char **)(a1 + 8));
      *(_DWORD *)(v8 + 104) = *(_DWORD *)(a1 + 16) - 1;
      *(_DWORD *)(v8 + 96) = 0;
      v10 = v8;
      v11 = v8;
      block_append(&v10, a3, a4);
      a3 = v10;
      a4 = v11;
      a1 += 24;
      --v7;
    }
    while ( v7 );
  }
  return a3;
}
