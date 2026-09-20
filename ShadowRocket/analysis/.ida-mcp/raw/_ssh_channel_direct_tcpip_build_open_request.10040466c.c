// _ssh_channel_direct_tcpip_build_open_request @ 0x10040466c
__int64 __fastcall ssh_channel_direct_tcpip_build_open_request(
        __int64 a1,
        _DWORD *a2,
        const char *a3,
        __int16 a4,
        _QWORD *a5,
        _QWORD *a6,
        __int64 a7)
{
  __int64 result; // x0
  _DWORD *v15; // x0
  _QWORD *v16; // x25
  unsigned int v17; // w9
  int v18; // w27
  char *v19; // x0
  void *v20; // x28
  char *v21; // x26
  int v22; // [xsp+8h] [xbp-68h]
  char *v23; // [xsp+8h] [xbp-68h]
  size_t __n; // [xsp+10h] [xbp-60h]
  unsigned int v25; // [xsp+1Ch] [xbp-54h]

  if ( !a1 )
    return 0xFFFFFFFFLL;
  result = 0xFFFFFFFFLL;
  if ( a6 && a5 && a2 && a3 && *(_DWORD *)(a1 + 184) )
  {
    *a2 = -1;
    if ( *(_QWORD *)(a1 + 198800) >= *(_QWORD *)(a1 + 198832) )
    {
      *(_DWORD *)(a1 + 192) = 43;
      return 4294967288LL;
    }
    else
    {
      v15 = calloc(1u, 0x40u);
      if ( !v15 )
        return 4294967293LL;
      v16 = v15;
      v17 = *(_DWORD *)(a1 + 198824);
      *(_DWORD *)(a1 + 198824) = v17 + 1;
      v25 = v17;
      *v15 = v17;
      v18 = *(_DWORD *)(a1 + 198840);
      v15[2] = v18;
      v15[3] = v18;
      v22 = *(_DWORD *)(a1 + 198844);
      v15[6] = v22;
      v15[8] = 48;
      __n = strlen(a3);
      v19 = (char *)malloc(__n + 54);
      if ( !v19 )
      {
LABEL_12:
        free(v16);
        return 4294967293LL;
      }
      v20 = v19;
      *(_DWORD *)v19 = 90;
      v19[4] = 12;
      *(_DWORD *)(v19 + 13) = 1885958243;
      *(_QWORD *)(v19 + 5) = *(_QWORD *)"direct-tcpip";
      v19[17] = HIBYTE(v25);
      v19[18] = BYTE2(v25);
      v19[19] = BYTE1(v25);
      v19[20] = v25;
      v19[21] = HIBYTE(v18);
      v19[22] = BYTE2(v18);
      v19[23] = BYTE1(v18);
      v19[24] = v18;
      v19[25] = HIBYTE(v22);
      v19[26] = BYTE2(v22);
      v19[27] = BYTE1(v22);
      v19[28] = v22;
      v19[29] = BYTE3(__n);
      v19[30] = BYTE2(__n);
      v19[31] = BYTE1(__n);
      v23 = v19 + 33;
      v19[32] = __n;
      memcpy(v19 + 33, a3, __n);
      v21 = &v23[__n];
      *(_WORD *)v21 = 0;
      v21[2] = HIBYTE(a4);
      v21[3] = a4;
      *((_DWORD *)v21 + 1) = 150994944;
      v21[16] = 49;
      *((_QWORD *)v21 + 1) = *(_QWORD *)"127.0.0.1";
      *(_DWORD *)(v21 + 17) = 0;
      v16[5] = a7;
      result = sub_10040444C(a1 + 198776, v25, v16);
      if ( (_DWORD)result )
      {
        free(v20);
        goto LABEL_12;
      }
      *a5 = v20;
      *a6 = v21 - (_BYTE *)v20 + 21;
      *a2 = *(_DWORD *)v16;
    }
  }
  return result;
}
