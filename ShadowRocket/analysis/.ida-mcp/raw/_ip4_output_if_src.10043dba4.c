// _ip4_output_if_src @ 0x10043dba4
__int64 __fastcall ip4_output_if_src(__int64 a1, _DWORD *a2, int *a3, char a4, char a5, char a6, __int64 a7)
{
  int *v12; // x21
  __n128 v14; // q0
  __n128 v15; // q1
  __n128 v16; // q2
  uint64x2_t v17; // q3
  __n128 v18; // q4
  __n128 v19; // q5
  __n128 v20; // q6
  __n128 v21; // q7
  __int64 v22; // x26
  __int16 v23; // w9
  _DWORD *v24; // x8
  int v27; // [xsp+Ch] [xbp-44h] BYREF

  if ( a3 )
  {
    v12 = a3;
    if ( !(unsigned int)pbuf_add_header(a1, 20) )
    {
      v22 = *(_QWORD *)(a1 + 8);
      *(_BYTE *)(v22 + 8) = a4;
      *(_BYTE *)(v22 + 9) = a6;
      *(_DWORD *)(v22 + 16) = *v12;
      *(_BYTE *)v22 = 69;
      *(_BYTE *)(v22 + 1) = a5;
      *(_WORD *)(v22 + 2) = bswap32(*(unsigned __int16 *)(a1 + 16)) >> 16;
      *(_WORD *)(v22 + 6) = 0;
      v23 = word_1008044F2;
      *(_WORD *)(v22 + 4) = bswap32((unsigned __int16)word_1008044F2) >> 16;
      word_1008044F2 = v23 + 1;
      if ( a2 )
        v24 = a2;
      else
        v24 = &ip_addr_any;
      *(_DWORD *)(v22 + 12) = *v24;
      *(_WORD *)(v22 + 10) = 0;
      *(_WORD *)(v22 + 10) = inet_chksum((__int64 *)v22, 20, v14, v15, v16, v17, v18, v19, v20, v21);
      return (unsigned int)(char)(*(__int64 (__fastcall **)(__int64, __int64, int *))(a7 + 168))(a7, a1, v12);
    }
  }
  else if ( *(unsigned __int16 *)(a1 + 18) >= 0x14u )
  {
    v27 = *(_DWORD *)(*(_QWORD *)(a1 + 8) + 16LL);
    v12 = &v27;
    return (unsigned int)(char)(*(__int64 (__fastcall **)(__int64, __int64, int *))(a7 + 168))(a7, a1, v12);
  }
  return (unsigned int)-2;
}
