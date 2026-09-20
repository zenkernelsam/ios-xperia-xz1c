// _nghttp3_ksl_update_key @ 0x10046638c
void *__fastcall nghttp3_ksl_update_key(__int64 a1, unsigned __int64 a2, const void *a3)
{
  __int64 v3; // x21
  unsigned __int64 v7; // x0
  unsigned __int64 v8; // x23
  unsigned __int64 v9; // x24
  int v10; // w26
  __int64 (__fastcall *v11)(unsigned __int64, unsigned __int64); // x25
  int v12; // w0

  v3 = *(_QWORD *)(a1 + 64);
  if ( !v3 )
    sub_100526980();
  v7 = (*(__int64 (__fastcall **)(__int64, _QWORD, unsigned __int64))(a1 + 96))(a1, *(_QWORD *)(a1 + 64), a2);
  if ( v7 >= *(unsigned int *)(v3 + 280) )
LABEL_10:
    sub_100526958();
  v8 = v7;
  while ( 1 )
  {
    v9 = *(_QWORD *)(v3 + 272) + v8 * *(unsigned __int16 *)(v3 + 284);
    v10 = *(unsigned __int8 *)(v3 + 286);
    v11 = *(__int64 (__fastcall **)(unsigned __int64, unsigned __int64))(a1 + 88);
    v12 = v11(v9, a2);
    if ( v10 )
      break;
    if ( !v12 && !(unsigned int)v11(a2, v9)
      || (*(unsigned int (__fastcall **)(unsigned __int64, const void *))(a1 + 88))(v9, a3) )
    {
      memcpy((void *)(*(_QWORD *)(v3 + 272) + *(_QWORD *)(a1 + 120) * v8), a3, *(_QWORD *)(a1 + 112));
    }
    v3 = *(_QWORD *)(v3 + 16 + 8 * v8);
    v8 = (*(__int64 (__fastcall **)(__int64, __int64, unsigned __int64))(a1 + 96))(a1, v3, a2);
    if ( v8 >= *(unsigned int *)(v3 + 280) )
      goto LABEL_10;
  }
  if ( v12 || (unsigned int)v11(a2, v9) )
    sub_100526930();
  return memcpy((void *)(*(_QWORD *)(v3 + 272) + *(_QWORD *)(a1 + 120) * v8), a3, *(_QWORD *)(a1 + 112));
}
