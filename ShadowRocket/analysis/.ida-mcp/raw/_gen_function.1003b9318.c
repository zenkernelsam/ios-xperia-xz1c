// _gen_function @ 0x1003b9318
__int64 __fastcall gen_function(const char *a1, __int64 a2, __int64 a3, __int64 a4, __int64 a5)
{
  __int64 v9; // x19
  int v10; // w28
  __int64 v11; // x25
  __int64 v12; // x26
  __int64 v13; // x1
  __int64 v14; // x27
  __int64 v15; // x0
  __int64 v16; // x1
  __int64 v17; // x1
  _BYTE v20[4]; // [xsp+8h] [xbp-58h] BYREF
  _BYTE v21[4]; // [xsp+Ch] [xbp-54h] BYREF

  v9 = jv_mem_alloc(160);
  *(_QWORD *)v9 = 0;
  *(_QWORD *)(v9 + 8) = 0;
  *(_DWORD *)(v9 + 16) = 33;
  *(_DWORD *)(v9 + 152) = -1;
  *(_QWORD *)(v9 + 88) = 0;
  *(_QWORD *)(v9 + 96) = 0;
  *(_QWORD *)(v9 + 104) = -1;
  *(_OWORD *)(v9 + 112) = 0u;
  *(_OWORD *)(v9 + 128) = 0u;
  *(_QWORD *)(v9 + 72) = -1;
  *(_QWORD *)(v9 + 80) = 0;
  *(_QWORD *)(v9 + 64) = 0;
  v10 = 0;
  if ( a3 )
  {
    v11 = a3;
    do
    {
      *(_DWORD *)(v11 + 104) = 0;
      if ( *(_DWORD *)(v11 + 16) == 36 )
      {
        *(_DWORD *)(v11 + 16) = 31;
        v12 = gen_op_unbound(0x1Cu, *(const char **)(v11 + 88));
        v14 = v13;
        *(_DWORD *)(v12 + 108) = 0;
        *(_QWORD *)(v12 + 128) = 0;
        *(_QWORD *)(v12 + 136) = 0;
        v15 = gen_op_unbound(8u, *(const char **)(v11 + 88));
        a4 = gen_destructure(v12, v14, v15, v16, a4, a5);
        a5 = v17;
      }
      sub_1003BB900(v21, v11, v11, a4, a5, 1152, 0);
      v11 = *(_QWORD *)(v11 + 8);
      ++v10;
    }
    while ( v11 );
  }
  *(_QWORD *)(v9 + 112) = a4;
  *(_QWORD *)(v9 + 120) = a5;
  *(_QWORD *)(v9 + 88) = strdup(a1);
  *(_DWORD *)(v9 + 96) = -1;
  *(_DWORD *)(v9 + 104) = v10;
  *(_QWORD *)(v9 + 128) = a2;
  *(_QWORD *)(v9 + 136) = a3;
  sub_1003BB900(v20, v9, v9, v9, v9, 1152, 0);
  return v9;
}
