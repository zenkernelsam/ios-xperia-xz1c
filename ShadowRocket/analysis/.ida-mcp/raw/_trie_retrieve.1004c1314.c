// _trie_retrieve @ 0x1004c1314
__int64 __fastcall trie_retrieve(__int64 a1, __int64 a2)
{
  _QWORD *v2; // x8
  int v3; // w9
  int v4; // w0
  __int64 v5; // x8
  __int64 v7; // [xsp+0h] [xbp-10h] BYREF
  int v8; // [xsp+Ch] [xbp-4h] BYREF

  v2 = *(_QWORD **)a1;
  v3 = *(_DWORD *)(*(_QWORD *)a1 + 32LL);
  if ( v3 == 1 )
  {
    v4 = sub_1004C3D08(*v2, a2, &v8);
    v5 = v8;
  }
  else
  {
    if ( v3 != 2 )
      return 0;
    v4 = sub_1004C3AD0(*v2, a2, &v7);
    v5 = v7;
  }
  if ( v4 )
    return v5;
  else
    return 0;
}
