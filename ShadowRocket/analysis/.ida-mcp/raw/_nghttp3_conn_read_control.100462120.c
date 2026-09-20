// _nghttp3_conn_read_control @ 0x100462120
__int64 __fastcall nghttp3_conn_read_control(char *state_reset, __int64 a2, char *__src, __int64 a4, __int64 a5)
{
  char *v5; // x23
  char *v7; // x21
  __int64 v8; // x19
  char *v9; // x24
  _QWORD *v10; // x25
  unsigned __int64 *v11; // x27
  int v12; // w8
  unsigned __int64 v13; // x8
  signed __int64 v14; // x28
  __int64 v15; // x0
  __int64 v16; // x26
  __int64 v17; // x0
  signed __int64 v18; // x8
  __int64 v19; // x0
  unsigned __int64 v20; // x9
  signed __int64 v21; // x8
  __int64 v22; // x8
  size_t v23; // x22
  unsigned __int64 v24; // x9
  size_t v25; // x8
  __int64 (__fastcall *v26)(char *, _QWORD); // x9
  char v27; // w8
  int v28; // w9
  unsigned __int64 v29; // x8
  size_t v30; // x28
  __int64 v31; // x9
  unsigned __int64 *v32; // x22
  size_t v33; // x26
  __int64 v34; // x0
  __int64 v35; // x0
  __int64 v36; // x22
  __int16 v37; // w9
  __int64 v38; // x8
  signed __int64 v39; // x8
  __int64 v40; // x0
  __int64 v41; // x22
  unsigned __int64 v42; // x8
  signed __int64 v43; // x8
  __int64 v44; // x0
  __int64 v45; // x28
  __int64 v46; // x9
  __int64 v47; // x8
  unsigned int (__fastcall *v48)(char *, _QWORD, _QWORD); // x8
  unsigned __int64 v49; // x9
  __int64 v50; // x0
  __int64 v51; // x22
  signed __int64 v52; // x8
  __int64 varint; // x0
  __int64 v54; // x22
  unsigned __int64 v55; // x9
  unsigned __int64 v56; // x8
  size_t v57; // x22
  unsigned __int64 v58; // x9
  size_t v59; // x8
  int v60; // w10
  unsigned __int8 v61; // t1
  int v62; // w11
  __int64 v63; // x26
  __int64 v64; // x10
  size_t v65; // x9
  size_t v66; // x2
  size_t v67; // x28
  unsigned int (__fastcall *v68)(char *, char *); // x8
  __int64 v69; // x2
  size_t v70; // x9
  unsigned __int64 v71; // x8
  unsigned int (__fastcall *v72)(char *, _QWORD); // x8
  void *v73; // x0
  int v74; // w8
  __int64 v76; // x0
  __int64 v77; // x1
  __int64 v78; // x2
  __int64 v79; // x3
  __int64 v80; // [xsp+0h] [xbp-80h]
  unsigned __int64 *v81; // [xsp+8h] [xbp-78h]
  size_t v82; // [xsp+10h] [xbp-70h]
  __int64 v84; // [xsp+20h] [xbp-60h]
  __int64 *v85; // [xsp+28h] [xbp-58h]

  if ( !a4 )
    sub_100526138(state_reset, a2, __src);
  v5 = __src;
  v7 = state_reset;
  v82 = 0;
  v8 = 0;
  v9 = &__src[a4];
  v10 = (_QWORD *)(a2 + 512);
  v11 = (unsigned __int64 *)(state_reset + 2408);
  v84 = a2 + 560;
  v85 = (__int64 *)(a2 + 544);
  v80 = a2 + 528;
  v81 = 0;
  while ( 1 )
  {
    v12 = *(_DWORD *)(a2 + 584);
    if ( v12 > 5 )
      break;
    if ( v12 > 2 )
    {
      if ( v12 != 3 )
      {
        if ( v12 == 4 )
        {
          if ( *(_QWORD *)(a2 + 576) >= (unsigned __int64)(v9 - v5) )
            v52 = v9 - v5;
          else
            v52 = *(_QWORD *)(a2 + 576);
          if ( !v52 )
            sub_100526048();
          varint = nghttp3_read_varint((int)v10, v5);
          if ( varint < 0 )
            return -602;
          v54 = varint;
          v8 += varint;
          *(_QWORD *)(a2 + 576) -= varint;
          if ( *(_QWORD *)(a2 + 520) )
            return v8;
          v55 = *((_QWORD *)v7 + 275);
          v56 = *v10 + 1LL;
          if ( v55 > v56 )
            return -602;
          if ( a5 != -1 && v55 == v56 )
          {
            if ( (unsigned int)nghttp3_ratelim_drain(v7 + 1728, 1, a5) )
              return -610;
            v56 = *v10 + 1LL;
          }
          v5 += v54;
          *((_QWORD *)v7 + 275) = v56;
          nghttp3_varint_read_state_reset(v10);
        }
        else
        {
          v20 = *(_QWORD *)(a2 + 576);
          if ( v20 >= v9 - v5 )
            v21 = v9 - v5;
          else
            v21 = *(_QWORD *)(a2 + 576);
          v8 += v21;
          *(_QWORD *)(a2 + 576) = v20 - v21;
          if ( v20 > v9 - v5 )
            return v8;
          v5 += v21;
        }
        goto LABEL_184;
      }
      if ( *(_QWORD *)(a2 + 576) >= (unsigned __int64)(v9 - v5) )
        v43 = v9 - v5;
      else
        v43 = *(_QWORD *)(a2 + 576);
      if ( !v43 )
        sub_100526070();
      v44 = nghttp3_read_varint((int)v10, v5);
      if ( v44 < 0 )
        return -602;
      v45 = v44;
      v8 += v44;
      *(_QWORD *)(a2 + 576) -= v44;
      if ( *(_QWORD *)(a2 + 520) )
        return v8;
      if ( !*((_DWORD *)v7 + 526) && !(unsigned int)nghttp3_client_stream_bidi(*v10) )
        return -607;
      v46 = *((_QWORD *)v7 + 299);
      v47 = *v10;
      if ( v46 < *v10 )
        return -607;
      if ( a5 != -1 && v46 == v47 )
      {
        if ( (unsigned int)nghttp3_ratelim_drain(v7 + 1728, 1, a5) )
          return -610;
        v47 = *v10;
      }
      *((_WORD *)v7 + 1054) |= 0x20u;
      *((_QWORD *)v7 + 299) = v47;
      nghttp3_varint_read_state_reset(v10);
      v48 = (unsigned int (__fastcall *)(char *, _QWORD, _QWORD))*((_QWORD *)v7 + 29);
      if ( !v48 || !v48(v7, *((_QWORD *)v7 + 299), *((_QWORD *)v7 + 262)) )
      {
        v5 += v45;
        goto LABEL_184;
      }
      return -902;
    }
    if ( v12 )
    {
      if ( v12 != 1 )
      {
        if ( v12 != 2 )
          goto LABEL_228;
        while ( 1 )
        {
          v13 = *(_QWORD *)(a2 + 576);
          if ( !v13 )
            goto LABEL_163;
          if ( v5 == v9 )
            return v8;
          if ( v13 >= v9 - v5 )
            v14 = v9 - v5;
          else
            v14 = *(_QWORD *)(a2 + 576);
          v15 = nghttp3_read_varint((int)v10, v5);
          if ( v15 < 0 )
            return -602;
          v16 = v15;
          v8 += v15;
          *(_QWORD *)(a2 + 576) -= v15;
          if ( *(_QWORD *)(a2 + 520) )
          {
            v74 = 6;
            goto LABEL_210;
          }
          **(_QWORD **)(a2 + 560) = *(_QWORD *)(a2 + 512);
          state_reset = (char *)nghttp3_varint_read_state_reset(v10);
          if ( !*(_QWORD *)(a2 + 576) )
            return -602;
          if ( v14 == v16 )
          {
            v27 = 0;
            *(_DWORD *)(a2 + 584) = 7;
            v5 += v16;
            goto LABEL_195;
          }
          v17 = nghttp3_read_varint((int)v10, &v5[v16]);
          if ( v17 < 0 )
            return -602;
          v8 += v17;
          *(_QWORD *)(a2 + 576) -= v17;
          if ( *(_QWORD *)(a2 + 520) )
          {
            v74 = 7;
            goto LABEL_210;
          }
          v5 += v16 + v17;
          *(_QWORD *)(*(_QWORD *)v84 + 8LL) = *v10;
          nghttp3_varint_read_state_reset(v10);
          LODWORD(state_reset) = nghttp3_conn_on_settings_entry_received(v7, v85);
          if ( (_DWORD)state_reset )
            return (int)state_reset;
        }
      }
    }
    else
    {
      if ( v9 - v5 <= 0 )
        sub_100526110();
      v34 = nghttp3_read_varint((int)v10, v5);
      if ( v34 < 0 )
        return -606;
      v8 += v34;
      if ( *(_QWORD *)(a2 + 520) )
        return v8;
      v5 += v34;
      *(_QWORD *)(a2 + 544) = *(_QWORD *)(a2 + 512);
      nghttp3_varint_read_state_reset(v10);
      *(_DWORD *)(a2 + 584) = 1;
      if ( v5 == v9 )
        return v8;
    }
    if ( v9 - v5 <= 0 )
      sub_1005260E8();
    v35 = nghttp3_read_varint((int)v10, v5);
    if ( v35 < 0 )
      return -602;
    v36 = v35;
    v8 += v35;
    if ( *(_QWORD *)(a2 + 520) )
      return v8;
    *(_QWORD *)(a2 + 576) = *(_QWORD *)(a2 + 512);
    state_reset = (char *)nghttp3_varint_read_state_reset(v10);
    v37 = *((_WORD *)v7 + 1054);
    v38 = *(_QWORD *)(a2 + 544);
    if ( (v37 & 1) != 0 )
    {
      if ( v38 == 4 )
        return -601;
    }
    else
    {
      if ( v38 != 4 )
        return -603;
      *((_WORD *)v7 + 1054) = v37 | 1;
      v38 = *v85;
    }
    v5 += v36;
    if ( v38 <= 11 )
    {
      v69 = a5;
      if ( v38 > 4 )
      {
        if ( v38 == 7 )
        {
          if ( !*(_QWORD *)(a2 + 576) )
            return -602;
          v27 = 0;
          v28 = 3;
          goto LABEL_107;
        }
        if ( (unsigned __int64)(v38 - 5) < 2 || (unsigned __int64)(v38 - 8) < 2 )
          return -601;
      }
      else
      {
        if ( v38 == 4 )
        {
          if ( *(_QWORD *)(a2 + 576) )
          {
            v27 = 0;
            *(_QWORD *)(a2 + 560) = v80;
            goto LABEL_106;
          }
          goto LABEL_163;
        }
        if ( (unsigned __int64)v38 < 4 )
          return -601;
      }
      goto LABEL_192;
    }
    v69 = a5;
    if ( v38 > 984831 )
    {
      if ( v38 == 984832 )
      {
        if ( !*((_DWORD *)v7 + 526) )
          return -601;
        if ( *(_QWORD *)(a2 + 576) )
        {
          if ( a5 != -1 )
          {
            state_reset = (char *)nghttp3_ratelim_drain(v7 + 1728, 1, a5);
            if ( (_DWORD)state_reset )
              return -610;
          }
          v27 = 0;
          v28 = 8;
LABEL_107:
          *(_DWORD *)(a2 + 584) = v28;
          goto LABEL_195;
        }
        return -602;
      }
      if ( v38 == 984833 )
        return -607;
      goto LABEL_192;
    }
    if ( v38 != 12 )
    {
      if ( v38 == 13 )
      {
        if ( !*((_DWORD *)v7 + 526) )
          return -601;
        if ( !*(_QWORD *)(a2 + 576) )
          return -602;
        v27 = 0;
        v28 = 4;
        goto LABEL_107;
      }
LABEL_192:
      if ( v69 != -1 )
      {
        state_reset = (char *)nghttp3_ratelim_drain(v7 + 1728, 1, v69);
        if ( (_DWORD)state_reset )
          return -610;
      }
      goto LABEL_194;
    }
    if ( a5 != -1 )
    {
      state_reset = (char *)nghttp3_ratelim_drain(v7 + 1728, 1, a5);
      if ( (_DWORD)state_reset )
        return -610;
    }
    if ( !*((_DWORD *)v7 + 526) && (*((_QWORD *)v7 + 31) || *((_QWORD *)v7 + 32)) )
    {
      if ( *(_QWORD *)(a2 + 576) )
        goto LABEL_52;
LABEL_182:
      v72 = (unsigned int (__fastcall *)(char *, _QWORD))*((_QWORD *)v7 + 32);
      if ( v72 && v72(v7, *((_QWORD *)v7 + 262)) )
        return -902;
LABEL_184:
      state_reset = (char *)nghttp3_stream_read_state_reset(v10);
      v27 = 0;
      goto LABEL_195;
    }
LABEL_194:
    *(_DWORD *)(a2 + 584) = 5;
    v27 = 1;
LABEL_195:
    if ( (v27 & 1) == 0 && v5 == v9 )
      return v8;
  }
  if ( v12 <= 8 )
  {
    if ( v12 == 6 )
    {
      if ( *(_QWORD *)(a2 + 576) >= (unsigned __int64)(v9 - v5) )
        v39 = v9 - v5;
      else
        v39 = *(_QWORD *)(a2 + 576);
      if ( !v39 )
        sub_1005260C0();
      v40 = nghttp3_read_varint((int)v10, v5);
      if ( v40 < 0 )
        return -602;
      v41 = v40;
      v8 += v40;
      *(_QWORD *)(a2 + 576) -= v40;
      if ( *(_QWORD *)(a2 + 520) )
        return v8;
      **(_QWORD **)(a2 + 560) = *(_QWORD *)(a2 + 512);
      nghttp3_varint_read_state_reset(v10);
      v42 = *(_QWORD *)(a2 + 576);
      if ( !v42 )
        return -602;
      v5 += v41;
      *(_DWORD *)(a2 + 584) = 7;
      if ( v5 == v9 )
        return v8;
    }
    else
    {
      if ( v12 != 7 )
      {
        if ( *(_QWORD *)(a2 + 576) >= (unsigned __int64)(v9 - v5) )
          v18 = v9 - v5;
        else
          v18 = *(_QWORD *)(a2 + 576);
        if ( !v18 )
          sub_100526020();
        v19 = nghttp3_read_varint((int)v10, v5);
        if ( v19 < 0 )
          return -602;
        v8 += v19;
        *(_QWORD *)(a2 + 576) -= v19;
        if ( *(_QWORD *)(a2 + 520) )
          return v8;
        v5 += v19;
        *(_QWORD *)(a2 + 552) = *(_QWORD *)(a2 + 512);
        state_reset = (char *)nghttp3_varint_read_state_reset(v10);
        if ( !*(_QWORD *)(a2 + 576) )
        {
          *(_DWORD *)(a2 + 560) = 3;
          *(_BYTE *)(a2 + 564) = 0;
          LODWORD(state_reset) = nghttp3_conn_on_priority_update(v7, v85);
          goto LABEL_174;
        }
        *((_QWORD *)v7 + 302) = 0;
        *(_DWORD *)(a2 + 584) = 9;
        if ( v5 == v9 )
          return v8;
LABEL_53:
        v29 = *(_QWORD *)(a2 + 576);
        if ( v29 >= v9 - v5 )
          v30 = v9 - v5;
        else
          v30 = *(_QWORD *)(a2 + 576);
        if ( !v30 )
          sub_100525FF8(state_reset);
        v31 = *((_QWORD *)v7 + 302);
        if ( v29 > v9 - v5 || v31 )
        {
          if ( v31 + v30 < 9 )
          {
            memcpy((char *)v11 + v31, v5, v30);
            v70 = *((_QWORD *)v7 + 302) + v30;
            *((_QWORD *)v7 + 302) = v70;
            v29 = *(_QWORD *)(a2 + 576);
            if ( v29 == v30 )
              v32 = v11;
            else
              v32 = v81;
            if ( v29 == v30 )
              v33 = v70;
            else
              v33 = v82;
LABEL_155:
            v8 += v30;
            v71 = v29 - v30;
            *(_QWORD *)(a2 + 576) = v71;
            if ( v71 )
              return v8;
            *(_DWORD *)(a2 + 560) = 3;
            *(_BYTE *)(a2 + 564) = 0;
            if ( !(unsigned int)nghttp3_http_parse_priority(v84, v32, v33) )
            {
              LODWORD(state_reset) = nghttp3_conn_on_priority_update(v7, v85);
              if ( (_DWORD)state_reset )
                return (int)state_reset;
              v5 += v30;
              state_reset = (char *)nghttp3_stream_read_state_reset(v10);
              v27 = 0;
              v81 = v32;
              v82 = v33;
              goto LABEL_195;
            }
            return -606;
          }
        }
        else
        {
          v32 = (unsigned __int64 *)v5;
          v33 = v30;
          if ( v30 < 9 )
            goto LABEL_155;
        }
        goto LABEL_194;
      }
      v42 = *(_QWORD *)(a2 + 576);
    }
    if ( v42 >= v9 - v5 )
      v49 = v9 - v5;
    else
      v49 = v42;
    if ( !v49 )
      sub_100526098();
    v50 = nghttp3_read_varint((int)v10, v5);
    if ( v50 < 0 )
      return -602;
    v51 = v50;
    v8 += v50;
    *(_QWORD *)(a2 + 576) -= v50;
    if ( *(_QWORD *)(a2 + 520) )
      return v8;
    *(_QWORD *)(*(_QWORD *)v84 + 8LL) = *v10;
    nghttp3_varint_read_state_reset(v10);
    state_reset = (char *)nghttp3_conn_on_settings_entry_received(v7, v85);
    if ( (_DWORD)state_reset )
      return (int)state_reset;
    v5 += v51;
    if ( *(_QWORD *)(a2 + 576) )
    {
      v27 = 0;
LABEL_106:
      v28 = 2;
      goto LABEL_107;
    }
LABEL_163:
    LODWORD(state_reset) = sub_100462DA0(v7);
LABEL_174:
    if ( (_DWORD)state_reset )
      return (int)state_reset;
    goto LABEL_184;
  }
  switch ( v12 )
  {
    case 9:
      goto LABEL_53;
    case 10:
      if ( *(_QWORD *)(a2 + 576) >= (unsigned __int64)(v9 - v5) )
        v57 = v9 - v5;
      else
        v57 = *(_QWORD *)(a2 + 576);
      if ( !v57 )
        sub_100525FD0();
      v58 = *v11;
      while ( 1 )
      {
        v59 = 0;
        if ( v58 <= 1 && v57 )
        {
          v59 = 0;
          v60 = *((unsigned __int16 *)v7 + 1208);
          do
          {
            *((_WORD *)v7 + 1208) = (_WORD)v60 << 8;
            v61 = *v5++;
            v62 = v61 | (v60 << 8);
            *((_WORD *)v7 + 1208) = v61 | (unsigned __int16)((_WORD)v60 << 8);
            *((_QWORD *)v7 + 301) = v58 + 1;
            ++v59;
            if ( v58 )
              break;
            v60 = v62;
            v58 = 1;
          }
          while ( v59 < v57 );
        }
        v63 = v59 + v8;
        v64 = *(_QWORD *)(a2 + 576);
        v65 = v64 - v59;
        *(_QWORD *)(a2 + 576) = v64 - v59;
        if ( *v11 <= 1 )
        {
          if ( v64 == v59 )
            return -602;
          v8 += v59;
          return v8;
        }
        v66 = *((unsigned __int16 *)v7 + 1208);
        if ( !*((_WORD *)v7 + 1208) || v65 < v66 )
          return -602;
        v67 = v57 - v59;
        if ( v57 - v59 < v66 )
          break;
        v68 = (unsigned int (__fastcall *)(char *, char *))*((_QWORD *)v7 + 31);
        if ( v68 )
        {
          if ( v68(v7, v5) )
            return -902;
          v66 = *((unsigned __int16 *)v7 + 1208);
          v65 = *(_QWORD *)(a2 + 576);
        }
        v5 += v66;
        v8 = v63 + v66;
        *(_QWORD *)(a2 + 576) = v65 - v66;
        if ( v65 == v66 )
          goto LABEL_182;
        v58 = 0;
        v57 = v67 - *((unsigned __int16 *)v7 + 1208);
        *((_QWORD *)v7 + 301) = 0;
        *((_WORD *)v7 + 1208) = 0;
        if ( v5 == v9 )
          return v8;
      }
      v73 = (void *)*((_QWORD *)v7 + 303);
      if ( !v73 )
      {
        v73 = (void *)nghttp3_mem_malloc(*((_QWORD *)v7 + 261), 0xFFFF);
        *((_QWORD *)v7 + 303) = v73;
        if ( !v73 )
          return -901;
      }
      memcpy(v73, v5, v67);
      v8 += v57;
      *(_QWORD *)(a2 + 576) -= v67;
      *((_QWORD *)v7 + 304) = v67;
      v74 = 11;
LABEL_210:
      *(_DWORD *)(a2 + 584) = v74;
      return v8;
    case 11:
      v22 = *((_QWORD *)v7 + 304);
      if ( (unsigned __int64)*((unsigned __int16 *)v7 + 1208) - v22 >= v9 - v5 )
        v23 = v9 - v5;
      else
        v23 = *((unsigned __int16 *)v7 + 1208) - v22;
      if ( !v23 )
        sub_100525FA8();
      state_reset = (char *)memcpy((void *)(*((_QWORD *)v7 + 303) + v22), v5, v23);
      v24 = *((_QWORD *)v7 + 304) + v23;
      *((_QWORD *)v7 + 304) = v24;
      v8 += v23;
      v25 = *(_QWORD *)(a2 + 576) - v23;
      *(_QWORD *)(a2 + 576) = v25;
      if ( v24 < *((unsigned __int16 *)v7 + 1208) )
        return v8;
      v26 = (__int64 (__fastcall *)(char *, _QWORD))*((_QWORD *)v7 + 31);
      if ( v26 )
      {
        state_reset = (char *)v26(v7, *((_QWORD *)v7 + 303));
        if ( (_DWORD)state_reset )
          return -902;
        v25 = *(_QWORD *)(a2 + 576);
      }
      v5 += v23;
      if ( !v25 )
        goto LABEL_182;
LABEL_52:
      v27 = 0;
      *((_QWORD *)v7 + 301) = 0;
      *((_WORD *)v7 + 1208) = 0;
      v28 = 10;
      goto LABEL_107;
  }
LABEL_228:
  v76 = nghttp3_unreachable_fail("nghttp3_conn.c", 1334, "nghttp3_conn_read_control");
  return nghttp3_conn_read_qpack_encoder(v76, v77, v78, v79);
}
