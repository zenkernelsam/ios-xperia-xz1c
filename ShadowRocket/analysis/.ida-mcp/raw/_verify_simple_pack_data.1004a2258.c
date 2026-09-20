// _verify_simple_pack_data @ 0x1004a2258
__int64 __fastcall verify_simple_pack_data(const void *a1, int a2, char *a3)
{
  char v6; // w0
  __int64 v7; // x8
  __int64 v8; // x22

  v6 = xorshift128plus();
  v7 = (v6 & 0xFu) + 1;
  v8 = (unsigned int)(a2 + v7 + 6);
  *a3 = BYTE1(v8);
  a3[1] = a2 + (v6 & 0xF) + 1 + 6;
  a3[2] = (v6 & 0xF) + 1;
  memmove(&a3[v7 + 2], a1, a2);
  obfs_fillcrc32(a3, v8);
  return v8;
}
