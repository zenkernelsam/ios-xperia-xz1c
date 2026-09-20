// _ngtcp2_cid_less @ 0x10047284c
__int64 __fastcall ngtcp2_cid_less(size_t *a1, size_t *a2)
{
  const void *v2; // x0
  size_t v3; // x8
  size_t v4; // t1
  const void *v5; // x1
  size_t v6; // x9
  size_t v7; // t1
  _BOOL4 v8; // w19
  size_t v9; // x2
  int v10; // w0
  _BOOL4 v11; // w8

  v4 = *a1;
  v2 = a1 + 1;
  v3 = v4;
  v7 = *a2;
  v5 = a2 + 1;
  v6 = v7;
  v8 = v3 < v7;
  if ( v3 >= v7 )
    v9 = v6;
  else
    v9 = v3;
  v10 = memcmp(v2, v5, v9);
  if ( v10 )
    v11 = 0;
  else
    v11 = v8;
  return v10 < 0 || v11;
}
