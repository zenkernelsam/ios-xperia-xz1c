// _magicsock_unwrap_peer_relay @ 0x10039f10c
__int64 __fastcall magicsock_unwrap_peer_relay(
        __int64 a1,
        __int64 a2,
        __int64 a3,
        unsigned __int64 a4,
        __int64 a5,
        unsigned __int8 **a6,
        unsigned __int64 *a7,
        _OWORD *a8)
{
  __int64 result; // x0
  __int64 (__fastcall *v17)(_QWORD); // x9
  uint64_t v18; // x0
  __int64 v19; // x8
  __int64 v20; // x9
  __int64 v21; // x10
  __int64 v22; // x11
  __int64 v23; // x26
  __int64 v24; // x14
  __int64 v25; // x27
  int v26; // w15
  _WORD *v27; // x28
  unsigned __int8 *v29; // x24
  unsigned __int64 v30; // x23
  int v31; // w9
  __int128 v32; // q0
  unsigned __int16 v33; // [xsp+4h] [xbp-5Ch] BYREF
  int v34; // [xsp+8h] [xbp-58h]
  char v35; // [xsp+Ch] [xbp-54h]

  result = 0;
  if ( !a1 || !a2 || !a3 || a4 < 9 || !a5 || !a6 || !a7 || !a8 )
    return result;
  if ( (unsigned int)(*(_DWORD *)(a2 + 4) - 1) > 1 )
    return 0;
  result = geneve_decode(a3, a4, (__int64)&v33);
  if ( !(_DWORD)result )
    return result;
  if ( (unsigned int)v33 - 31251 < 0xFFFFFFFE )
    return 0;
  v17 = *(__int64 (__fastcall **)(_QWORD))(a1 + 586152);
  v18 = v17 ? v17(*(_QWORD *)(a1 + 586096)) : wireguard_sys_now_ns();
  v19 = *(unsigned int *)(a1 + 520464);
  if ( (int)v19 < 1 )
    return 0;
  v20 = 0;
  v21 = a1 + 265488;
  v22 = a1 + 519440;
  while ( 1 )
  {
    v23 = v21 + 496LL * *(unsigned __int16 *)(v22 + 2 * v20);
    if ( *(_BYTE *)v23 == 1 && *(_DWORD *)(v23 + 256) == v34 && *(_QWORD *)(v23 + 488) - 1LL >= v18 )
    {
      v24 = *(unsigned int *)(v23 + 424);
      if ( (int)v24 >= 1 )
        break;
    }
LABEL_35:
    if ( ++v20 == v19 )
      return 0;
  }
  v25 = v23 + 280;
  v26 = *(_DWORD *)(a2 + 4);
  v27 = (_WORD *)(v23 + 408);
  while ( v26 == 1 && !(*(_QWORD *)v25 | *(unsigned int *)(v25 + 8) ^ 0xFFFF0000LL) )
  {
    if ( *v27 == *(_WORD *)(a2 + 12) && *(_DWORD *)(v25 + 12) == *(_DWORD *)(a2 + 8) )
      goto LABEL_38;
LABEL_34:
    ++v27;
    v25 += 16;
    if ( !--v24 )
      goto LABEL_35;
  }
  if ( v26 != 2 || !(*(_QWORD *)v25 | *(unsigned int *)(v25 + 8) ^ 0xFFFF0000LL) || *v27 != *(_WORD *)(a2 + 24) )
    goto LABEL_34;
  if ( *(_QWORD *)v25 != *(_QWORD *)(a2 + 8) || *(_QWORD *)(v25 + 8) != *(_QWORD *)(a2 + 16) )
    goto LABEL_34;
LABEL_38:
  v29 = (unsigned __int8 *)(a3 + 8);
  v30 = a4 - 8;
  if ( v33 != 31249 )
  {
    if ( (v35 & 1) == 0 && (unsigned int)magicsock_classify_packet(v29, v30) == 1 )
      goto LABEL_43;
    return 0;
  }
  if ( !disco_is_packet((__int64)v29, v30) )
    return 0;
LABEL_43:
  *(_OWORD *)(a5 + 28) = 0u;
  *(_OWORD *)a5 = 0u;
  *(_OWORD *)(a5 + 16) = 0u;
  if ( v33 == 31249 )
    v31 = 3;
  else
    v31 = 1;
  *(_DWORD *)a5 = v31;
  *(_DWORD *)(a5 + 4) = 4;
  *(_DWORD *)(a5 + 28) = v34;
  *(_BYTE *)(a5 + 33) = v35;
  *(_WORD *)(a5 + 24) = *v27;
  *(_BYTE *)(a5 + 32) = (*(_QWORD *)v25 | *(unsigned int *)(v25 + 8) ^ 0xFFFF0000LL) != 0;
  *(_OWORD *)(a5 + 8) = *(_OWORD *)v25;
  v32 = *(_OWORD *)(v23 + 24);
  *a8 = *(_OWORD *)(v23 + 8);
  a8[1] = v32;
  *a6 = v29;
  *a7 = v30;
  return 1;
}
