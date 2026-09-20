// _auth_chain_d_check_and_patch_data_size @ 0x10049e110
__int64 __fastcall auth_chain_d_check_and_patch_data_size(__int64 result, __int64 *a2)
{
  int *v2; // x8
  __int64 v3; // x10
  __int64 v4; // x9
  _DWORD *v5; // x10
  unsigned __int64 v6; // x11
  unsigned __int64 v7; // x12
  unsigned __int64 v8; // x15
  unsigned __int64 v9; // x15
  int v10; // w15
  int v11; // w10

  v2 = *(int **)(*(_QWORD *)(result + 72) + 224LL);
  v3 = *v2;
  if ( (int)v3 <= 63 )
  {
    v4 = *((_QWORD *)v2 + 1);
    v5 = (_DWORD *)(v4 + 4 * v3);
    if ( (int)*(v5 - 1) <= 1299 )
    {
      v6 = *a2;
      v7 = a2[1];
      do
      {
        v8 = v6 ^ (v6 << 23);
        v6 = v7;
        v7 ^= (v7 >> 26) ^ (v8 >> 17) ^ v8;
        v9 = (v7 + v6) % 0x924;
        if ( v9 >= 0x7F8 )
          v9 -= 2040LL;
        if ( v9 >= 0x5A0 )
          LODWORD(v9) = v9 - 1440;
        *v5 = v9;
        v10 = *v2;
        v11 = *v2 + 1;
        *v2 = v11;
        if ( v10 > 62 )
          break;
        v5 = (_DWORD *)(v4 + 4LL * v11);
      }
      while ( (int)*(v5 - 1) < 1300 );
      *a2 = v6;
      a2[1] = v7;
    }
  }
  return result;
}
