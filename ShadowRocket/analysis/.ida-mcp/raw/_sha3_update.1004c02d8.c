// _sha3_update @ 0x1004c02d8
__int64 __fastcall sha3_update(__int64 a1, char *a2, __int64 a3)
{
  int v4; // w9
  __int64 v5; // x20
  char v7; // t1
  int v8; // w8

  v4 = *(_DWORD *)(a1 + 200);
  if ( a3 )
  {
    v5 = a3;
    do
    {
      v7 = *a2++;
      v8 = v4 + 1;
      *(_BYTE *)(a1 + v4) ^= v7;
      if ( v4 + 1 >= *(_DWORD *)(a1 + 204) )
      {
        sha3_keccakf((_QWORD *)a1);
        v8 = 0;
      }
      v4 = v8;
      --v5;
    }
    while ( v5 );
  }
  else
  {
    v8 = *(_DWORD *)(a1 + 200);
  }
  *(_DWORD *)(a1 + 200) = v8;
  return 1;
}
