// _lea_encrypt_block @ 0x1003fc3d0
__int64 __fastcall lea_encrypt_block(__int64 result, _DWORD *a2, int *a3)
{
  int v3; // w9
  int v4; // w11
  int v5; // w8
  int v6; // w14
  __int64 v7; // x12
  _DWORD *v8; // x13
  int v9; // w10
  unsigned __int64 v10; // t2

  v4 = *a3;
  v3 = a3[1];
  v5 = a3[2];
  v6 = a3[3];
  v7 = *(unsigned __int8 *)(result + 768);
  if ( *(_BYTE *)(result + 768) )
  {
    v8 = (_DWORD *)(result + 12);
    do
    {
      v9 = v4;
      HIDWORD(v10) = (*(v8 - 2) ^ v3) + (*(v8 - 3) ^ v4);
      LODWORD(v10) = HIDWORD(v10);
      v4 = v10 >> 23;
      HIDWORD(v10) = (*v8 ^ v5) + (*(v8 - 1) ^ v3);
      LODWORD(v10) = HIDWORD(v10);
      v3 = v10 >> 5;
      HIDWORD(v10) = (v8[2] ^ v6) + (v8[1] ^ v5);
      LODWORD(v10) = HIDWORD(v10);
      v5 = v10 >> 3;
      v8 += 6;
      v6 = v9;
      --v7;
    }
    while ( v7 );
  }
  else
  {
    v9 = a3[3];
  }
  *a2 = v4;
  a2[1] = v3;
  a2[2] = v5;
  a2[3] = v9;
  return result;
}
