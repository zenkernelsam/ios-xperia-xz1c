// _auth_sha1_v4_pack_data @ 0x10049c6cc
__int64 __fastcall auth_sha1_v4_pack_data(const void *a1, int a2, __int64 a3)
{
  unsigned __int64 v6; // x24
  __int16 v7; // w0
  unsigned int v8; // w23
  char v9; // w8

  if ( a2 <= 1300 )
  {
    v7 = xorshift128plus();
    if ( a2 >= 401 )
      v6 = v7 & 0x7F;
    else
      v6 = v7 & 0x3FF;
  }
  else
  {
    v6 = 0;
  }
  v8 = v6 + 1;
  *(_WORD *)a3 = bswap32(a2 + v6 + 1 + 8) >> 16;
  *(_WORD *)(a3 + 2) = obfs_crc32(a3, 2);
  if ( v6 > 0x7E )
  {
    *(_WORD *)(a3 + 5) = __rev16(v8);
    v9 = -1;
  }
  else
  {
    v9 = v6 + 1;
  }
  *(_BYTE *)(a3 + 4) = v9;
  memmove((void *)(a3 + 4 + v8), a1, a2);
  obfs_filladler32(a3, a2 + v8 + 8);
  return a2 + v8 + 8;
}
