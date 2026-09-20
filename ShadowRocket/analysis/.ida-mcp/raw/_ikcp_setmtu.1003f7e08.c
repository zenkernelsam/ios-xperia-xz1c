// _ikcp_setmtu @ 0x1003f7e08
__int64 __fastcall ikcp_setmtu(__int64 a1, int a2)
{
  size_t v5; // x0
  void *v6; // x0
  void *v7; // x21
  void *v8; // x0

  if ( a2 < 50 )
    return 0xFFFFFFFFLL;
  v5 = (unsigned int)(3 * a2 + 72);
  if ( off_1008032A8 )
    v6 = (void *)off_1008032A8(v5);
  else
    v6 = malloc(v5);
  v7 = v6;
  if ( !v6 )
    return 4294967294LL;
  *(_DWORD *)(a1 + 4) = a2;
  *(_DWORD *)(a1 + 8) = a2 - 24;
  v8 = *(void **)(a1 + 224);
  if ( off_1008032B0 )
    off_1008032B0(v8);
  else
    free(v8);
  *(_QWORD *)(a1 + 224) = v7;
  return 0;
}
