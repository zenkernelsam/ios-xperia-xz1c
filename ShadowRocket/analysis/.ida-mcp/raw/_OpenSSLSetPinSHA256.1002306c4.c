// _OpenSSLSetPinSHA256 @ 0x1002306c4
__int64 __fastcall OpenSSLSetPinSHA256(__int64 a1, _OWORD *a2, __int64 a3)
{
  void *v6; // x0
  _OWORD *v7; // x0
  __int128 v8; // q1

  v6 = *(void **)(a1 + 56);
  if ( v6 )
  {
    free(v6);
    *(_QWORD *)(a1 + 56) = 0;
  }
  if ( a3 != 32 )
    return 0;
  v7 = malloc(0x20u);
  v8 = a2[1];
  *v7 = *a2;
  v7[1] = v8;
  *(_QWORD *)(a1 + 56) = v7;
  return 1;
}
