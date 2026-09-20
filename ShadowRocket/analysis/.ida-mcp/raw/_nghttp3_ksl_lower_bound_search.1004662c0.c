// _nghttp3_ksl_lower_bound_search @ 0x1004662c0
void *__fastcall nghttp3_ksl_lower_bound_search(
        __int64 a1,
        __int64 a2,
        __int64 (__fastcall *a3)(__int64, __int64, __int64))
{
  __int64 v3; // x19
  __int64 v7; // x0

  v3 = *(_QWORD *)(a1 + 64);
  if ( !v3 )
    return &unk_100804660;
  while ( 1 )
  {
    v7 = a3(a1, v3, a2);
    if ( *(_BYTE *)(v3 + 286) )
      break;
    if ( v7 == *(_DWORD *)(v3 + 280) )
    {
      do
        v3 = *(_QWORD *)(v3 + 8LL * (unsigned int)(*(_DWORD *)(v3 + 280) - 1) + 16);
      while ( !*(_BYTE *)(v3 + 286) );
      if ( *(_QWORD *)v3 )
        return *(void **)v3;
      return (void *)v3;
    }
    v3 = *(_QWORD *)(v3 + 8 * v7 + 16);
  }
  if ( v7 == *(_DWORD *)(v3 + 280) && *(_QWORD *)v3 )
    return *(void **)v3;
  return (void *)v3;
}
