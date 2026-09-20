// _masque_h2_init @ 0x100447f50
__int64 __fastcall masque_h2_init(__int64 a1)
{
  size_t v2; // x20
  void *v3; // x0
  void *v4; // x0
  __int64 result; // x0

  if ( !a1 || !*(_QWORD *)(a1 + 104) )
    return 4294967294LL;
  masque_h2_free(a1);
  masque_tls_free(a1);
  *(_QWORD *)(a1 + 536) = 0xFFFFFFFFLL;
  v2 = *(unsigned __int16 *)(a1 + 76) + 16LL;
  if ( *(_QWORD *)(a1 + 976) < v2 )
  {
    v3 = realloc(*(void **)(a1 + 968), *(unsigned __int16 *)(a1 + 76) + 16LL);
    if ( !v3 )
      return 4294967293LL;
    *(_QWORD *)(a1 + 968) = v3;
    *(_QWORD *)(a1 + 976) = v2;
  }
  *(_QWORD *)(a1 + 560) = v2;
  v4 = malloc(v2);
  *(_QWORD *)(a1 + 544) = v4;
  if ( !v4 )
    return 4294967293LL;
  result = masque_tls_init(a1);
  if ( !(_DWORD)result )
  {
    masque_set_state(a1, 3);
    return sub_100448048(a1);
  }
  return result;
}
