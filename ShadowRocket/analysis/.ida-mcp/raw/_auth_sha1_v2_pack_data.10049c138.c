// _auth_sha1_v2_pack_data @ 0x10049c138
__int64 __fastcall auth_sha1_v2_pack_data(void *__src, int a2, __int64 a3)
{
  unsigned __int64 v6; // x9
  __int16 v7; // w0
  unsigned int v8; // w8
  __int64 v9; // x22
  char v10; // w9

  if ( a2 <= 1300 )
  {
    v7 = xorshift128plus();
    v6 = v7 & 0x7F;
    if ( a2 < 401 )
      v6 = v7 & 0x3FF;
  }
  else
  {
    v6 = 0;
  }
  v8 = v6 + 1;
  v9 = (unsigned int)(a2 + v6 + 1 + 6);
  *(_WORD *)a3 = bswap32(v9) >> 16;
  if ( v6 > 0x7E )
  {
    *(_WORD *)(a3 + 3) = __rev16(v8);
    v10 = -1;
  }
  else
  {
    v10 = v6 + 1;
  }
  *(_BYTE *)(a3 + 2) = v10;
  memmove((void *)(a3 + 2 + v8), __src, a2);
  obfs_filladler32(a3, v9);
  return v9;
}
