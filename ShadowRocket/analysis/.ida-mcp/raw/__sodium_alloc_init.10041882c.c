// __sodium_alloc_init @ 0x10041882c
__int64 _sodium_alloc_init()
{
  __int64 v0; // x0
  __int64 v1; // x1
  __int64 v2; // x2
  __int64 v3; // x3
  __int64 v4; // x4
  __int64 v5; // x5
  __int64 v6; // x6
  __int64 v7; // x7

  v0 = sysconf(29);
  if ( v0 < 1 )
    v0 = qword_1007FF298;
  else
    qword_1007FF298 = v0;
  if ( (unsigned __int64)v0 <= 0xF )
    sodium_misuse(v0, v1, v2, v3, v4, v5, v6, v7);
  randombytes_buf(&unk_1008044E1, 16);
  return 0;
}
