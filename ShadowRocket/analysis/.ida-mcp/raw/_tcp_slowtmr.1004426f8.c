// _tcp_slowtmr @ 0x1004426f8
void tcp_slowtmr()
{
  __int64 v0; // x19
  __int64 v1; // x28
  __int64 v2; // x23
  unsigned int v3; // w8
  char v4; // w20
  unsigned int v5; // w8
  unsigned int v6; // w8
  int v7; // w8
  unsigned int v8; // w8
  unsigned int v9; // w8
  __int16 v10; // w9
  unsigned int v11; // w8
  unsigned int v12; // w9
  unsigned int v13; // w8
  int v14; // w8
  unsigned __int64 v15; // x8
  __int64 v16; // x9
  char v17; // w26
  _QWORD *v18; // x0
  _QWORD *v19; // x23
  int v20; // w8
  unsigned int v21; // w8
  void (__fastcall *v22)(__int64, __int64); // x27
  __int64 *v23; // x8
  __int64 v24; // x20
  unsigned __int8 v25; // w8
  __int64 (__fastcall *v26)(_QWORD, __int64); // x8
  int v27; // w0
  __int64 v28; // x19
  __int64 v29; // x20
  int v30; // w8
  __int64 v31; // x23
  __int64 *v32; // x8

  ++tcp_ticks;
  ++byte_1008045D8;
  v0 = tcp_active_pcbs;
  if ( tcp_active_pcbs )
  {
    v1 = 0;
    while ( 1 )
    {
      if ( *(unsigned __int8 *)(v0 + 86) == (unsigned __int8)byte_1008045D8 )
      {
        v2 = *(_QWORD *)(v0 + 56);
        goto LABEL_5;
      }
      *(_BYTE *)(v0 + 86) = byte_1008045D8;
      v3 = *(unsigned __int8 *)(v0 + 122);
      if ( *(_DWORD *)(v0 + 72) == 2 )
      {
        if ( v3 > 2 )
          goto LABEL_14;
      }
      else if ( v3 > 0xB )
      {
        goto LABEL_14;
      }
      if ( !*(_BYTE *)(v0 + 253) )
      {
        v5 = *(unsigned __int16 *)(v0 + 104);
        if ( v5 <= 0x7FFE )
        {
          LOWORD(v5) = v5 + 1;
          *(_WORD *)(v0 + 104) = v5;
        }
        if ( *(__int16 *)(v0 + 120) <= (__int16)v5
          && (!(unsigned int)tcp_rexmit_rto_prepare(v0) || !*(_QWORD *)(v0 + 176) && *(_QWORD *)(v0 + 168)) )
        {
          if ( *(_DWORD *)(v0 + 72) != 2 )
          {
            v6 = *(unsigned __int8 *)(v0 + 122);
            if ( v6 >= 0xC )
              v6 = 12;
            v7 = (*(__int16 *)(v0 + 118) + (*(__int16 *)(v0 + 116) >> 3)) << byte_100664A17[v6];
            if ( v7 >= 0x7FFF )
              LOWORD(v7) = 0x7FFF;
            *(_WORD *)(v0 + 120) = v7;
          }
          *(_WORD *)(v0 + 104) = 0;
          v8 = *(unsigned __int16 *)(v0 + 128);
          if ( v8 >= *(unsigned __int16 *)(v0 + 152) )
            v8 = *(unsigned __int16 *)(v0 + 152);
          v9 = v8 >> 1;
          v10 = *(_WORD *)(v0 + 106);
          if ( v9 <= 2 * (v10 & 0x7FFFu) )
            LOWORD(v9) = 2 * (v10 & 0x7FFF);
          *(_WORD *)(v0 + 130) = v9;
          *(_WORD *)(v0 + 128) = v10;
          *(_WORD *)(v0 + 160) = 0;
          tcp_rexmit_rto_commit(v0);
        }
LABEL_42:
        v4 = 0;
        goto LABEL_43;
      }
      if ( *(unsigned __int8 *)(v0 + 254) > 0xBu )
      {
LABEL_14:
        v4 = 1;
        goto LABEL_43;
      }
      v11 = byte_100664A10[*(unsigned __int8 *)(v0 + 253) - 1];
      v12 = *(unsigned __int8 *)(v0 + 252);
      if ( v12 < v11 )
        *(_BYTE *)(v0 + 252) = ++v12;
      if ( v12 < v11 )
        goto LABEL_42;
      if ( *(_WORD *)(v0 + 152) )
      {
        if ( !(unsigned int)tcp_split_unsent_seg(v0) && !(unsigned int)tcp_output(v0) )
          goto LABEL_42;
      }
      else if ( (unsigned int)tcp_zero_window_probe(v0) )
      {
        goto LABEL_42;
      }
      *(_BYTE *)(v0 + 252) = 0;
      v13 = *(unsigned __int8 *)(v0 + 253);
      if ( v13 > 6 )
        goto LABEL_42;
      v4 = 0;
      *(_BYTE *)(v0 + 253) = v13 + 1;
LABEL_43:
      v14 = *(_DWORD *)(v0 + 72);
      if ( v14 == 6 && (*(_WORD *)(v0 + 82) & 0x10) != 0 && (unsigned int)(tcp_ticks - *(_DWORD *)(v0 + 88)) > 0x28 )
        ++v4;
      if ( (*(_BYTE *)(v0 + 49) & 8) == 0 || v14 != 7 && v14 != 4 )
        goto LABEL_55;
      v15 = (unsigned int)(tcp_ticks - *(_DWORD *)(v0 + 88));
      v16 = *(unsigned int *)(v0 + 248);
      if ( ((unsigned __int64)(v16 + 675000) * (unsigned __int128)0x83126E978D4FE0uLL) >> 64 >= v15 )
      {
        if ( ((v16 + 75000 * (unsigned __int64)*(unsigned __int8 *)(v0 + 255)) * (unsigned __int128)0x83126E978D4FE0uLL) >> 64 < v15
          && !(unsigned int)tcp_keepalive(v0) )
        {
          ++*(_BYTE *)(v0 + 255);
        }
LABEL_55:
        v17 = 1;
        goto LABEL_56;
      }
      v17 = 0;
      ++v4;
LABEL_56:
      v18 = *(_QWORD **)(v0 + 184);
      if ( v18 && tcp_ticks - *(_DWORD *)(v0 + 88) >= (unsigned int)(6 * *(__int16 *)(v0 + 120)) )
      {
        do
        {
          v19 = (_QWORD *)*v18;
          tcp_seg_free();
          v18 = v19;
        }
        while ( v19 );
        *(_QWORD *)(v0 + 184) = 0;
      }
      v20 = *(_DWORD *)(v0 + 72);
      if ( v20 == 3 )
      {
        v21 = 40;
      }
      else
      {
        if ( v20 != 9 )
          goto LABEL_66;
        v21 = 20;
      }
      if ( tcp_ticks - *(_DWORD *)(v0 + 88) > v21 )
        ++v4;
LABEL_66:
      if ( v4 )
      {
        v22 = *(void (__fastcall **)(__int64, __int64))(v0 + 240);
        tcp_pcb_purge(v0);
        v2 = *(_QWORD *)(v0 + 56);
        v23 = (__int64 *)(v1 + 56);
        if ( !v1 )
          v23 = &tcp_active_pcbs;
        *v23 = v2;
        if ( (v17 & 1) == 0 )
        {
          tcp_rst(
            v0,
            *(unsigned int *)(v0 + 136),
            *(unsigned int *)(v0 + 92),
            v0,
            v0 + 24,
            *(unsigned __int16 *)(v0 + 78),
            *(unsigned __int16 *)(v0 + 80));
          v2 = *(_QWORD *)(v0 + 56);
        }
        v24 = *(_QWORD *)(v0 + 64);
        memp_free(0, (_QWORD *)v0);
        tcp_active_pcbs_changed = 0;
        if ( !v22 )
          goto LABEL_6;
        v22(v24, 4294967283LL);
        if ( !tcp_active_pcbs_changed )
          goto LABEL_6;
        goto LABEL_77;
      }
      v2 = *(_QWORD *)(v0 + 56);
      v25 = *(_BYTE *)(v0 + 84) + 1;
      *(_BYTE *)(v0 + 84) = v25;
      if ( *(unsigned __int8 *)(v0 + 85) > (unsigned int)v25 )
        goto LABEL_5;
      *(_BYTE *)(v0 + 84) = 0;
      tcp_active_pcbs_changed = 0;
      v26 = *(__int64 (__fastcall **)(_QWORD, __int64))(v0 + 232);
      if ( !v26 )
        goto LABEL_80;
      v27 = v26(*(_QWORD *)(v0 + 64), v0);
      if ( tcp_active_pcbs_changed )
      {
LABEL_77:
        v1 = 0;
        v0 = tcp_active_pcbs;
        if ( !tcp_active_pcbs )
          break;
      }
      else
      {
        if ( !v27 )
LABEL_80:
          tcp_output(v0);
LABEL_5:
        v1 = v0;
LABEL_6:
        v0 = v2;
        if ( !v2 )
          break;
      }
    }
  }
  v28 = tcp_tw_pcbs;
  if ( tcp_tw_pcbs )
  {
    v29 = 0;
    v30 = tcp_ticks;
    do
    {
      while ( (unsigned int)(v30 - *(_DWORD *)(v28 + 88)) < 0x15 )
      {
        v29 = v28;
        v28 = *(_QWORD *)(v28 + 56);
        if ( !v28 )
          return;
      }
      tcp_pcb_purge(v28);
      v31 = *(_QWORD *)(v28 + 56);
      v32 = (__int64 *)(v29 + 56);
      if ( !v29 )
        v32 = &tcp_tw_pcbs;
      *v32 = v31;
      memp_free(0, (_QWORD *)v28);
      v30 = tcp_ticks;
      v28 = v31;
    }
    while ( v31 );
  }
}
