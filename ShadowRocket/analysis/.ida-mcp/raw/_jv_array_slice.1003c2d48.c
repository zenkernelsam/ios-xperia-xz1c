// _jv_array_slice @ 0x1003c2d48
__int64 __fastcall jv_array_slice(__int64 a1, _QWORD *a2, int a3, int a4)
{
  unsigned __int8 v4; // w20
  int v5; // w9
  int v6; // w10
  bool v7; // cc
  int v8; // w11
  int v10; // w21
  bool v11; // cc
  int v12; // w9
  int v13; // w24
  bool v14; // cc
  __int64 v16; // x22
  __int64 v17; // x19
  unsigned __int64 v18; // x22
  unsigned int v19; // w8
  __int64 v20; // x23
  __int64 v21; // x0
  _QWORD *v22; // x1
  __int64 v23; // x1

  if ( (a1 & 0xF) != 6 )
    sub_100523908();
  v4 = a1;
  v5 = (HIDWORD(a1) & (a3 >> 31)) + a3;
  v6 = v5 & ~(v5 >> 31);
  v7 = v6 <= SHIDWORD(a1);
  if ( v6 >= SHIDWORD(a1) )
    v6 = HIDWORD(a1);
  v8 = (HIDWORD(a1) & (a4 >> 31)) + a4;
  if ( !v7 || v5 < 0 )
    v10 = v6;
  else
    v10 = (HIDWORD(a1) & (a3 >> 31)) + a3;
  v11 = v8 <= SHIDWORD(a1);
  if ( v8 >= SHIDWORD(a1) )
    v8 = HIDWORD(a1);
  if ( v11 )
    v12 = v6;
  else
    v12 = v10;
  if ( v8 <= v12 )
    v13 = v12;
  else
    v13 = v8;
  if ( v10 < 0 || (v12 <= SHIDWORD(a1) ? (v14 = v13 < v10) : (v14 = 1), v14) )
    sub_100523930();
  v16 = (unsigned int)(v13 - v10);
  if ( v13 == v10 )
  {
    jv_free(a1, a2);
    v17 = jv_mem_alloc(272);
    *(_QWORD *)v17 = 1;
    *(_DWORD *)(v17 + 8) = 16;
    return 134;
  }
  else
  {
    v19 = v10 + WORD1(a1);
    if ( v19 < 0x10000 )
    {
      return (v19 << 16) | (unsigned __int64)(v16 << 32) | (unsigned __int16)a1 & 0xFFF6;
    }
    else
    {
      v20 = jv_mem_alloc(16 * v16 + 16);
      *(_QWORD *)v20 = 1;
      *(_DWORD *)(v20 + 8) = v16;
      v18 = 134;
      if ( v13 > (unsigned int)v10 )
      {
        do
        {
          if ( (v4 & 0x80) != 0 )
            ++*(_DWORD *)a2;
          v21 = jv_array_get(v4, a2);
          v18 = jv_array_append(v18, (_QWORD *)v20, v21, v22);
          v20 = v23;
          ++v10;
        }
        while ( v13 != v10 );
      }
      jv_free(v4, a2);
    }
  }
  return v18;
}
