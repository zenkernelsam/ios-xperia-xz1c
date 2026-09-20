// _ip6_output_if_src @ 0x10043ed2c
__int64 __fastcall ip6_output_if_src(__int64 a1, _DWORD *a2, int *a3, char a4, int a5, char a6, __int64 a7)
{
  __int128 *v12; // x21
  _QWORD *v14; // x27
  _DWORD *v15; // x26
  int v16; // w10
  int v17; // w11
  int v18; // w10
  char v19; // w10
  int v21; // w8
  char v22; // w8
  __int64 v23; // x8
  _DWORD *v24; // x9
  unsigned int v25; // w22
  __int128 v27; // [xsp+0h] [xbp-70h] BYREF
  char v28; // [xsp+10h] [xbp-60h]

  if ( a3 )
  {
    v12 = (__int128 *)a3;
    v14 = a3 + 1;
    v15 = a3 + 3;
    if ( !*((_BYTE *)a3 + 16) )
    {
      v16 = *a3;
      v17 = *a3 & 0xC0FF;
      if ( v17 == 33022 || (*a3 & 0x8FFF) == 0x2FF || (*a3 & 0x8FFF) == 0x1FF )
      {
        LODWORD(v27) = *a3;
        *(_QWORD *)((char *)&v27 + 4) = *v14;
        HIDWORD(v27) = *v15;
        if ( v17 == 33022 || (v18 = v16 & 0x8FFF, v18 == 767) || v18 == 511 )
          v19 = *(_BYTE *)(a7 + 214) + 1;
        else
          v19 = 0;
        v28 = v19;
        v12 = &v27;
        v14 = (_QWORD *)((char *)&v27 + 4);
        v15 = (_DWORD *)((unsigned __int64)&v27 | 0xC);
      }
    }
    if ( (unsigned int)pbuf_add_header(a1, 40) )
      return (unsigned int)-2;
    v23 = *(_QWORD *)(a1 + 8);
    *(_BYTE *)(v23 + 7) = a4;
    *(_BYTE *)(v23 + 6) = a6;
    *(_DWORD *)(v23 + 24) = *(_DWORD *)v12;
    *(_DWORD *)(v23 + 28) = *(_DWORD *)v14;
    *(_DWORD *)(v23 + 32) = *((_DWORD *)v12 + 2);
    *(_DWORD *)(v23 + 36) = *v15;
    *(_DWORD *)v23 = bswap32((a5 << 20) | 0x60000000);
    *(_WORD *)(v23 + 4) = bswap32(*(unsigned __int16 *)(a1 + 16) - 40) >> 16;
    v24 = &ip6_addr_any;
    if ( a2 )
      v24 = a2;
    *(_DWORD *)(v23 + 8) = *v24;
    *(_DWORD *)(v23 + 12) = v24[1];
    *(_DWORD *)(v23 + 16) = v24[2];
    *(_DWORD *)(v23 + 20) = v24[3];
  }
  else
  {
    v27 = *(_OWORD *)(*(_QWORD *)(a1 + 8) + 24LL);
    if ( (v27 & 0xC0FF) == 0x80FE || (v21 = v27 & 0x8FFF, v21 == 767) || v21 == 511 )
      v22 = *(_BYTE *)(a7 + 214) + 1;
    else
      v22 = 0;
    v28 = v22;
    v12 = &v27;
  }
  if ( *(_WORD *)(a7 + 202)
    && (v25 = *(unsigned __int16 *)(a1 + 16), v25 > (unsigned int)nd6_get_destination_mtu(v12, a7)) )
  {
    return (unsigned int)(char)ip6_frag(a1, a7, v12);
  }
  else
  {
    return (unsigned int)(char)(*(__int64 (__fastcall **)(__int64, __int64, __int128 *))(a7 + 184))(a7, a1, v12);
  }
}
