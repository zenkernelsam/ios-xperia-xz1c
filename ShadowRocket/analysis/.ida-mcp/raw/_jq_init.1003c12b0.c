// _jq_init @ 0x1003c12b0
_QWORD *jq_init()
{
  _QWORD *v0; // x0
  _QWORD *v1; // x19
  __int64 v2; // x0
  __int64 v3; // x1
  __int64 v4; // x0
  __int64 v5; // x1
  __int64 v6; // x0
  __int64 v7; // x1
  FILE *v8; // x9
  __int64 v9; // x0
  __int64 v10; // x1
  __int64 v11; // x0
  __int64 v12; // x1
  __int64 v13; // x1

  v0 = jv_mem_alloc_unguarded(0xF0u);
  v1 = v0;
  if ( v0 )
  {
    v0[2] = 0;
    *((_DWORD *)v0 + 33) = 0;
    v0[7] = 0;
    *((_DWORD *)v0 + 16) = 8;
    *(_QWORD *)((char *)v0 + 76) = 0;
    *(_QWORD *)((char *)v0 + 68) = 0;
    v2 = jv_null(v0);
    v1[5] = v2;
    v1[6] = v3;
    *((_DWORD *)v1 + 34) = 0;
    v4 = jv_invalid(v2);
    v1[18] = v4;
    v1[19] = v5;
    v6 = jv_invalid(v4);
    v1[20] = v6;
    v1[21] = v7;
    *((_OWORD *)v1 + 12) = 0u;
    *((_OWORD *)v1 + 13) = 0u;
    *((_OWORD *)v1 + 14) = 0u;
    v8 = __stderrp;
    v1[3] = sub_1003C1354;
    v1[4] = v8;
    v9 = jv_object(v6);
    v1[22] = v9;
    v1[23] = v10;
    v11 = jv_null(v9);
    v1[11] = v11;
    v1[12] = v12;
    v1[13] = jv_null(v11);
    v1[14] = v13;
    *v1 = 0;
    v1[1] = 0;
  }
  return v1;
}
