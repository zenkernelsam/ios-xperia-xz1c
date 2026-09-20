// _trie_ctx_new @ 0x1004c040c
_DWORD *trie_ctx_new()
{
  _DWORD *v0; // x19
  _QWORD *v1; // x20
  __int64 v2; // x1
  char *v3; // x8
  __int64 v4; // x9
  __int64 *v6; // [xsp+8h] [xbp-38h] BYREF
  __int64 v7; // [xsp+10h] [xbp-30h] BYREF
  __int64 v8; // [xsp+18h] [xbp-28h]

  v0 = calloc(1u, 0x30u);
  v1 = calloc(1u, 0xB8u);
  v7 = 0;
  v8 = 0;
  v6 = &v7;
  sub_1004C3488(v1 + 1, 0);
  v2 = v7;
  v1[2] = v7;
  v3 = (char *)(v1 + 2);
  v1[1] = &v7;
  v4 = v8;
  v1[3] = v8;
  if ( v4 )
  {
    *(_QWORD *)(v2 + 16) = v3;
    v6 = &v7;
    v7 = 0;
    v8 = 0;
    v2 = 0;
  }
  else
  {
    v1[1] = v3;
  }
  sub_1004C3488(&v6, v2);
  *((_DWORD *)v1 + 8) = 0;
  v0[4] = 1;
  *(_QWORD *)v0 = v1;
  return v0;
}
