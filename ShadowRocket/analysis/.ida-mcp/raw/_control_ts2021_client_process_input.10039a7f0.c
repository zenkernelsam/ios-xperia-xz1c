// _control_ts2021_client_process_input @ 0x10039a7f0
__int64 __fastcall control_ts2021_client_process_input(
        int *a1,
        const void *a2,
        size_t __n,
        __int64 a4,
        unsigned __int64 a5,
        unsigned __int64 *a6)
{
  int v11; // w8
  __int64 v13; // x8
  _OWORD *v14; // x8
  const char *v15; // x9
  __int128 v16; // q1
  __int128 v17; // q1
  __int128 v18; // q1
  unsigned __int64 v19; // x8
  unsigned __int64 v20; // x9
  __int64 v21; // x20
  unsigned __int64 v22; // x8
  unsigned __int64 v23; // x2
  unsigned __int64 v24; // x23
  unsigned __int64 v25; // x25
  __int64 v26; // x8
  char __src[4]; // [xsp+8h] [xbp-C8h] BYREF
  char v28; // [xsp+Ch] [xbp-C4h]
  char v29; // [xsp+Dh] [xbp-C3h]
  char v30; // [xsp+Eh] [xbp-C2h]
  char v31; // [xsp+Fh] [xbp-C1h]
  char v32; // [xsp+10h] [xbp-C0h]
  char v33; // [xsp+11h] [xbp-BFh]
  char v34; // [xsp+12h] [xbp-BEh]
  char v35; // [xsp+13h] [xbp-BDh]

  if ( !a1 )
    return 0xFFFFFFFFLL;
  if ( a6 )
    *a6 = 0;
  v11 = *a1;
  if ( *a1 == 3 )
    return 0xFFFFFFFFLL;
  if ( __n )
  {
    if ( !a2 || (v13 = *((_QWORD *)a1 + 32791), v13 + __n >= 0x3FFFD) )
    {
      *a1 = 3;
      v14 = a1 + 65584;
      v15 = "receive buffer overflow";
LABEL_10:
      v16 = *((_OWORD *)v15 + 5);
      v14[4] = *((_OWORD *)v15 + 4);
      v14[5] = v16;
      v14[6] = *((_OWORD *)v15 + 6);
      *(_OWORD *)((char *)v14 + 111) = *(_OWORD *)(v15 + 111);
      v17 = *((_OWORD *)v15 + 1);
      *v14 = *(_OWORD *)v15;
      v14[1] = v17;
      v18 = *((_OWORD *)v15 + 3);
      v14[2] = *((_OWORD *)v15 + 2);
      v14[3] = v18;
      *((_BYTE *)a1 + 262463) = 0;
      return 0xFFFFFFFFLL;
    }
    memcpy((char *)a1 + v13 + 184, a2, __n);
    *((_QWORD *)a1 + 32791) += __n;
    v11 = *a1;
  }
  if ( v11 == 2 )
  {
    v22 = *((_QWORD *)a1 + 32791);
    if ( v22 >= 3 )
    {
      if ( *((_BYTE *)a1 + 184) != 4 )
      {
        *a1 = 3;
        v14 = a1 + 65584;
        v15 = "unexpected transport record type";
        goto LABEL_10;
      }
      v23 = __rev16(*(unsigned __int16 *)((char *)a1 + 185));
      if ( (unsigned int)v23 >= 0xFFFD )
      {
        *a1 = 3;
        v14 = a1 + 65584;
        v15 = "transport frame too large";
        goto LABEL_10;
      }
      v24 = v23 + 3;
      if ( v22 >= v23 + 3 )
      {
        if ( v23 <= 0xF )
        {
          *a1 = 3;
          v14 = a1 + 65584;
          v15 = "transport frame too short";
          goto LABEL_10;
        }
        if ( !a4 || (v25 = v23 - 16, v23 - 16 > a5) )
        {
          *a1 = 3;
          v14 = a1 + 65584;
          v15 = "plaintext output buffer too small";
          goto LABEL_10;
        }
        v26 = *((_QWORD *)a1 + 22);
        *(_DWORD *)__src = 0;
        v34 = BYTE1(v26);
        v35 = v26;
        v33 = BYTE2(v26);
        v32 = BYTE3(v26);
        v31 = BYTE4(v26);
        v30 = BYTE5(v26);
        v29 = BYTE6(v26);
        v28 = HIBYTE(v26);
        if ( (sub_10039AE48(a4, (char *)a1 + 187) & 1) == 0 )
        {
          *a1 = 3;
          v14 = a1 + 65584;
          v15 = "transport frame decryption failed";
          goto LABEL_10;
        }
        ++*((_QWORD *)a1 + 22);
        sub_10039ADEC(a1, v24);
        if ( a6 )
          *a6 = v25;
        return 2;
      }
    }
    return 0;
  }
  if ( v11 != 1 )
    return 0;
  v19 = *((_QWORD *)a1 + 32791);
  if ( v19 < 3 )
    return 0;
  if ( *((_BYTE *)a1 + 184) == 3 )
  {
    v20 = __rev16(*(unsigned __int16 *)((char *)a1 + 185));
    if ( v19 >= v20 + 3 )
    {
      if ( v20 >= 0x7F )
        v21 = 127;
      else
        v21 = v20;
      __memcpy_chk(__src, (char *)a1 + 187, v21, 128);
      __src[v21] = 0;
      *a1 = 3;
      strncpy((char *)a1 + 262336, __src, 0x7Fu);
      *((_BYTE *)a1 + 262463) = 0;
      return 0xFFFFFFFFLL;
    }
    return 0;
  }
  if ( v19 < 0x33 )
    return 0;
  if ( !(unsigned int)sub_10039AB38(a1, a1 + 46) )
    return 0xFFFFFFFFLL;
  sub_10039ADEC(a1, 51);
  return 1;
}
