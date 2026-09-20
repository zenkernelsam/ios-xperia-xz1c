// _auth_simple_pack_auth_data @ 0x10049b7bc
__int64 __fastcall auth_simple_pack_auth_data(_DWORD *a1, const void *a2, int a3, _BYTE *a4)
{
  char v8; // w0
  unsigned int v9; // w25
  unsigned int v10; // w8
  int v11; // w0
  _BYTE *v12; // x8

  v8 = xorshift128plus();
  v9 = (v8 & 0xF) + 1;
  *a4 = (unsigned __int16)(a3 + (v8 & 0xF) + 1 + 18) >> 8;
  a4[1] = a3 + (v8 & 0xF) + 1 + 18;
  a4[2] = (v8 & 0xF) + 1;
  v10 = a1[2] + 1;
  a1[2] = v10;
  if ( v10 >= 0xFF000001 )
  {
    arc4random_buf(a1, 8u);
    arc4random_buf(a1 + 2, 4u);
    a1[2] &= 0xFFFFFFu;
  }
  v11 = time(0);
  v12 = &a4[v9];
  *(_DWORD *)(v12 + 2) = v11;
  *(_DWORD *)(v12 + 6) = *a1;
  *(_DWORD *)(v12 + 10) = a1[2];
  memmove(v12 + 14, a2, a3);
  obfs_fillcrc32(a4, a3 + v9 + 18);
  return a3 + v9 + 18;
}
