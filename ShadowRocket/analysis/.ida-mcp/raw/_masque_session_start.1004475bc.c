// _masque_session_start @ 0x1004475bc size=0x194
__int64 __fastcall masque_session_start(__int64 a1, const void *a2, size_t __n, const void *a4, size_t a5, __int64 a6)
{
  __int64 v6; // x21
  int v12; // w21
  void (__fastcall *v13)(_QWORD, __int64); // x8
  __int64 v14; // x0
  void (__fastcall *v16)(_QWORD, __int64); // x8

  v6 = 4294967294LL;
  if ( a5 > 0x80 || __n > 0x80 || !a5 || !__n || !a1 || !a2 || !a4 )
    return v6;
  v12 = *(_DWORD *)(a1 + 144);
  if ( v12 != 7 && v12 )
    return 4294967294LL;
  memcpy((void *)(a1 + 208), a2, __n);
  *(_QWORD *)(a1 + 336) = __n;
  memcpy((void *)(a1 + 344), a4, a5);
  *(_QWORD *)(a1 + 472) = a5;
  *(_QWORD *)(a1 + 480) = a6;
  *(_DWORD *)(a1 + 144) = 2;
  v13 = *(void (__fastcall **)(_QWORD, __int64))(a1 + 120);
  if ( v13 )
    v13(*(_QWORD *)(a1 + 96), 2);
  if ( *(_DWORD *)a1 == 1 )
  {
    v6 = masque_h2_init(a1);
    if ( !(_DWORD)v6 )
      return v6;
    goto LABEL_18;
  }
  masque_h3_free(a1);
  masque_quic_free(a1);
  masque_tls_free(a1);
  *(_QWORD *)(a1 + 520) = -1;
  *(_QWORD *)(a1 + 664) = -1;
  *(_QWORD *)(a1 + 672) = -1;
  *(_QWORD *)(a1 + 680) = -1;
  *(_WORD *)(a1 + 688) = 0;
  *(_BYTE *)(a1 + 690) = 0;
  *(_OWORD *)(a1 + 952) = 0u;
  v14 = masque_tls_init(a1);
  if ( (_DWORD)v14 || (v14 = masque_quic_init(a1, a6), (_DWORD)v14) )
  {
    v6 = v14;
LABEL_18:
    masque_set_error(a1, v6);
    return v6;
  }
  if ( *(_DWORD *)(a1 + 144) != 3 )
  {
    *(_DWORD *)(a1 + 144) = 3;
    v16 = *(void (__fastcall **)(_QWORD, __int64))(a1 + 120);
    if ( v16 )
      v16(*(_QWORD *)(a1 + 96), 3);
  }
  return masque_quic_flush(a1, a6);
}