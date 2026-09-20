// _nghttp3_qpack_decoder_read_request @ 0x10046b03c
__int64 __fastcall nghttp3_qpack_decoder_read_request(
        __int64 a1,
        __int64 a2,
        __int64 a3,
        _BYTE *a4,
        _BYTE *a5,
        __int64 a6,
        int a7)
{
  _BYTE *v7; // x26
  __int64 result; // x0
  __int64 v14; // x27
  _BYTE *v15; // x22
  __int64 v16; // x0
  unsigned int v17; // w8
  int v18; // w9
  __int64 v19; // x0
  int v20; // w8
  __int64 v21; // x0
  unsigned __int64 v22; // x8
  unsigned __int64 v23; // x9
  unsigned __int64 v24; // x9
  int v25; // w9
  __int64 v26; // x0
  __int64 v27; // x0
  unsigned __int64 v28; // x8
  unsigned int v29; // w28
  unsigned __int64 v30; // x1
  __int64 v31; // x0
  unsigned __int64 v32; // x8
  unsigned __int64 v33; // x28
  unsigned __int64 v34; // x1
  __int64 v35; // x28
  _BYTE *v36; // x0
  __int64 v37; // x8
  __int64 v38; // x0
  __int64 v39; // x0
  __int64 v40; // x24
  int v41; // w8
  __int64 v42; // x26
  _BYTE *v43; // x0
  __int64 v44; // x8
  int v45; // w8
  __int64 v46; // x0
  int v48; // [xsp+2Ch] [xbp-54h] BYREF

  if ( a5 )
    v7 = &a5[a6];
  else
    v7 = 0;
  if ( *(_BYTE *)(a1 + 104) )
    return -108;
  v14 = *(_QWORD *)(a1 + 48);
  *a4 = 0;
  v15 = a5;
  if ( v7 == a5 )
  {
LABEL_83:
    if ( !a7 )
      return v15 - a5;
    if ( *(_DWORD *)(a2 + 168) == 3 )
    {
      *a4 |= 2u;
      if ( !*(_QWORD *)(a2 + 152)
        || (LODWORD(result) = nghttp3_qpack_decoder_write_section_ack(a1, a2), !(_DWORD)result) )
      {
        *(_QWORD *)(a1 + 304) = 0;
        return v15 - a5;
      }
      goto LABEL_126;
    }
    goto LABEL_125;
  }
  v15 = a5;
  while ( 1 )
  {
    switch ( *(_DWORD *)(a2 + 168) )
    {
      case 0:
        v16 = sub_10046A360(&v48, a2, v15, v7);
        if ( v16 < 0 )
        {
          if ( v16 != -108 )
            sub_1005270D8();
          goto LABEL_125;
        }
        v15 += v16;
        if ( !v48 )
          goto LABEL_83;
        LODWORD(result) = nghttp3_qpack_decoder_reconstruct_ricnt(a1);
        if ( !(_DWORD)result )
        {
          LOBYTE(v17) = 0;
          v18 = 1;
          goto LABEL_71;
        }
        goto LABEL_126;
      case 1:
        if ( (char)*v15 < 0 )
          *(_DWORD *)(a2 + 176) = 1;
        *(_DWORD *)(a2 + 168) = 2;
        *(_OWORD *)(a2 + 88) = xmmword_10066AF80;
        *(_QWORD *)(a2 + 104) = 0;
        goto LABEL_21;
      case 2:
LABEL_21:
        v21 = sub_10046A360(&v48, a2, v15, v7);
        if ( v21 < 0 )
        {
          if ( v21 != -108 )
            sub_1005270B0();
LABEL_125:
          LODWORD(result) = -401;
          goto LABEL_126;
        }
        v15 += v21;
        if ( !v48 )
          goto LABEL_83;
        v22 = *(_QWORD *)(a2 + 152);
        v23 = *(_QWORD *)(a2 + 88);
        if ( *(_DWORD *)(a2 + 176) )
        {
          if ( v22 <= v23 )
            goto LABEL_125;
          v24 = v22 + ~v23;
        }
        else
        {
          v24 = v23 + v22;
        }
        *(_QWORD *)(a2 + 160) = v24;
        if ( v22 <= *(_QWORD *)(a1 + 96) )
        {
          LOBYTE(v17) = 0;
          *(_DWORD *)(a2 + 168) = 3;
          *(_QWORD *)(a2 + 88) = 0;
          *(_QWORD *)(a2 + 104) = 0;
          goto LABEL_75;
        }
        *(_DWORD *)(a2 + 168) = 13;
LABEL_96:
        *a4 |= 4u;
        return v15 - a5;
      case 3:
        if ( *(_QWORD *)(a2 + 88) )
          sub_100527060();
        if ( *(_QWORD *)(a2 + 104) )
          sub_100527088();
        v17 = (unsigned __int8)*v15 >> 4;
        if ( v17 > 0xF )
          goto LABEL_80;
        v25 = 1 << v17;
        if ( ((1 << v17) & 0xFF00) != 0 )
        {
          LOBYTE(v17) = 0;
          *(_DWORD *)(a2 + 172) = 0;
          *(_DWORD *)(a2 + 124) = (*v15 & 0x40) == 0;
          *(_QWORD *)(a2 + 96) = 6;
LABEL_74:
          *(_DWORD *)(a2 + 168) = 4;
          goto LABEL_75;
        }
        if ( (v25 & 0xF0) != 0 )
        {
          LOBYTE(v17) = 0;
          *(_DWORD *)(a2 + 172) = 2;
          *(_DWORD *)(a2 + 120) = *v15 & 0x20;
          *(_DWORD *)(a2 + 124) = (*v15 & 0x10) == 0;
          *(_QWORD *)(a2 + 96) = 4;
          goto LABEL_74;
        }
        if ( (v25 & 0xC) != 0 )
        {
          LOBYTE(v17) = 0;
          *(_DWORD *)(a2 + 172) = 4;
          *(_DWORD *)(a2 + 120) = *v15 & 0x10;
          *(_DWORD *)(a2 + 124) = 0;
          *(_QWORD *)(a2 + 96) = 3;
          v18 = 5;
          goto LABEL_71;
        }
LABEL_80:
        if ( !v17 )
        {
          *(_DWORD *)(a2 + 172) = 3;
          *(_DWORD *)(a2 + 120) = *v15 & 8;
          *(_DWORD *)(a2 + 124) = 1;
          *(_QWORD *)(a2 + 96) = 3;
          goto LABEL_74;
        }
        LOBYTE(v17) = 0;
        *(_DWORD *)(a2 + 124) = 1;
        *(_QWORD *)(a2 + 96) = 4;
        *(_QWORD *)(a2 + 168) = 0x100000004LL;
        goto LABEL_75;
      case 4:
        v19 = sub_10046A360(&v48, a2, v15, v7);
        if ( v19 < 0 )
        {
          if ( v19 != -108 )
            sub_100527038();
          goto LABEL_125;
        }
        v15 += v19;
        if ( !v48 )
          goto LABEL_83;
        v20 = *(_DWORD *)(a2 + 172);
        if ( v20 > 2 )
        {
          if ( v20 != 3 )
            goto LABEL_134;
          LODWORD(result) = nghttp3_qpack_decoder_pbrel2abs(a1, a2);
        }
        else
        {
          if ( v20 != 2 )
          {
            if ( v20 )
            {
              if ( v20 != 1 )
              {
LABEL_134:
                nghttp3_unreachable_fail("nghttp3_qpack.c", 3547, "nghttp3_qpack_decoder_read_request");
LABEL_135:
                v46 = nghttp3_unreachable_fail("nghttp3_qpack.c", 3754, "nghttp3_qpack_decoder_read_request");
                return nghttp3_qpack_decoder_reconstruct_ricnt(v46);
              }
              LODWORD(result) = nghttp3_qpack_decoder_pbrel2abs(a1, a2);
            }
            else
            {
              LODWORD(result) = nghttp3_qpack_decoder_brel2abs(a1, a2);
            }
            if ( !(_DWORD)result )
            {
              nghttp3_qpack_decoder_emit_indexed(a1, a2, a3);
LABEL_130:
              *a4 |= 1u;
              *(_DWORD *)(a2 + 168) = 3;
              nghttp3_qpack_read_state_reset(a2);
              return v15 - a5;
            }
LABEL_126:
            *(_BYTE *)(a1 + 104) = 1;
            return (int)result;
          }
          LODWORD(result) = nghttp3_qpack_decoder_brel2abs(a1, a2);
        }
        if ( (_DWORD)result )
          goto LABEL_126;
        LOBYTE(v17) = 0;
        *(_QWORD *)(a2 + 96) = 7;
        v18 = 9;
LABEL_71:
        *(_DWORD *)(a2 + 168) = v18;
LABEL_75:
        if ( v15 == v7 && (v17 & 1) == 0 )
        {
          v15 = v7;
          goto LABEL_83;
        }
        break;
      case 5:
        *(_DWORD *)(a2 + 128) = ((unsigned __int8)*v15 >> *(_DWORD *)(a2 + 96)) & 1;
        *(_DWORD *)(a2 + 168) = 6;
        *(_QWORD *)(a2 + 88) = 0;
        *(_QWORD *)(a2 + 104) = 0;
        goto LABEL_35;
      case 6:
LABEL_35:
        v27 = sub_10046A360(&v48, a2, v15, v7);
        if ( (v27 & 0x8000000000000000LL) == 0 )
        {
          v15 += v27;
          if ( !v48 )
            goto LABEL_83;
          v28 = *(_QWORD *)(a2 + 88);
          if ( v28 > 0x100 )
            goto LABEL_88;
          if ( *(_DWORD *)(a2 + 128) )
          {
            if ( v28 > 0xA0 )
              goto LABEL_88;
            v29 = (209720 * (v28 & 0x1FFF)) >> 17;
            *(_DWORD *)(a2 + 168) = 7;
            nghttp3_qpack_huffman_decode_context_init(a2);
            v30 = v29 + 1;
          }
          else
          {
            *(_DWORD *)(a2 + 168) = 8;
            v30 = v28 + 1;
          }
          LODWORD(result) = nghttp3_rcbuf_new(a2 + 72, v30, v14);
          if ( (_DWORD)result )
            goto LABEL_126;
          nghttp3_buf_wrap_init(
            (_QWORD *)(a2 + 8),
            *(_QWORD *)(*(_QWORD *)(a2 + 72) + 8LL),
            *(_QWORD *)(*(_QWORD *)(a2 + 72) + 16LL));
LABEL_66:
          LOBYTE(v17) = 0;
          goto LABEL_75;
        }
        if ( v27 != -108 )
          sub_100527010();
        goto LABEL_125;
      case 7:
        v26 = sub_10046ACCC(a2, a2 + 8, v15, v7);
        if ( (v26 & 0x8000000000000000LL) == 0 )
        {
          v15 += v26;
          if ( *(_QWORD *)(a2 + 88) )
            goto LABEL_83;
          **(_BYTE **)(a2 + 32) = 0;
LABEL_54:
          v38 = nghttp3_buf_len(a2 + 8);
          LOBYTE(v17) = 0;
          *(_QWORD *)(*(_QWORD *)(a2 + 72) + 16LL) = v38;
          *(_DWORD *)(a2 + 168) = 9;
          *(_QWORD *)(a2 + 96) = 7;
          goto LABEL_75;
        }
        if ( v26 != -108 )
          sub_100526FE8();
        goto LABEL_125;
      case 8:
        if ( (unsigned __int64)(v7 - v15) >= *(_QWORD *)(a2 + 88) )
          v35 = *(_QWORD *)(a2 + 88);
        else
          v35 = v7 - v15;
        v36 = (_BYTE *)nghttp3_cpymem(*(_QWORD *)(a2 + 32), v15, v35);
        *(_QWORD *)(a2 + 32) = v36;
        v37 = *(_QWORD *)(a2 + 88);
        *(_QWORD *)(a2 + 88) = v37 - v35;
        if ( v35 < 0 )
        {
          LODWORD(result) = v35;
          goto LABEL_126;
        }
        v15 += v35;
        if ( v37 != v35 )
          goto LABEL_83;
        *v36 = 0;
        goto LABEL_54;
      case 9:
        *(_DWORD *)(a2 + 128) = ((unsigned __int8)*v15 >> *(_DWORD *)(a2 + 96)) & 1;
        *(_DWORD *)(a2 + 168) = 10;
        *(_QWORD *)(a2 + 88) = 0;
        *(_QWORD *)(a2 + 104) = 0;
        goto LABEL_42;
      case 0xA:
LABEL_42:
        v31 = sub_10046A360(&v48, a2, v15, v7);
        if ( (v31 & 0x8000000000000000LL) == 0 )
        {
          v15 += v31;
          if ( !v48 )
            goto LABEL_83;
          v32 = *(_QWORD *)(a2 + 88);
          if ( v32 > 0x10000 )
          {
LABEL_88:
            LODWORD(result) = -109;
            goto LABEL_126;
          }
          if ( *(_DWORD *)(a2 + 128) )
          {
            if ( v32 > 0xA000 )
              goto LABEL_88;
            v33 = (1717986919 * (unsigned __int64)(unsigned int)(8 * v32)) >> 33;
            *(_DWORD *)(a2 + 168) = 11;
            nghttp3_qpack_huffman_decode_context_init(a2);
            v34 = (unsigned int)(v33 + 1);
          }
          else
          {
            *(_DWORD *)(a2 + 168) = 12;
            v34 = v32 + 1;
          }
          LODWORD(result) = nghttp3_rcbuf_new(a2 + 80, v34, v14);
          if ( (_DWORD)result )
            goto LABEL_126;
          nghttp3_buf_wrap_init(
            (_QWORD *)(a2 + 40),
            *(_QWORD *)(*(_QWORD *)(a2 + 80) + 8LL),
            *(_QWORD *)(*(_QWORD *)(a2 + 80) + 16LL));
          LOBYTE(v17) = 1;
          goto LABEL_75;
        }
        if ( v31 != -108 )
          sub_100526FC0();
        goto LABEL_125;
      case 0xB:
        v39 = sub_10046ACCC(a2, a2 + 40, v15, v7);
        if ( v39 < 0 )
        {
          if ( v39 != -108 )
            sub_100526F98();
          goto LABEL_125;
        }
        v15 += v39;
        v40 = a3;
        if ( *(_QWORD *)(a2 + 88) )
          goto LABEL_83;
        **(_BYTE **)(a2 + 64) = 0;
        *(_QWORD *)(*(_QWORD *)(a2 + 80) + 16LL) = nghttp3_buf_len(a2 + 40);
        v41 = *(_DWORD *)(a2 + 172);
        if ( (unsigned int)(v41 - 2) < 2 )
          goto LABEL_109;
        if ( v41 != 4 )
        {
          nghttp3_unreachable_fail("nghttp3_qpack.c", 3717, "nghttp3_qpack_decoder_read_request");
LABEL_103:
          if ( (unsigned __int64)(v7 - v15) >= *(_QWORD *)(a2 + 88) )
            v42 = *(_QWORD *)(a2 + 88);
          else
            v42 = v7 - v15;
          v43 = (_BYTE *)nghttp3_cpymem(*(_QWORD *)(a2 + 64), v15, v42);
          *(_QWORD *)(a2 + 64) = v43;
          v44 = *(_QWORD *)(a2 + 88);
          *(_QWORD *)(a2 + 88) = v44 - v42;
          if ( v42 < 0 )
          {
            LODWORD(result) = v42;
            goto LABEL_126;
          }
          v15 += v42;
          v40 = a3;
          if ( v44 != v42 )
            goto LABEL_83;
          *v43 = 0;
          *(_QWORD *)(*(_QWORD *)(a2 + 80) + 16LL) = nghttp3_buf_len(a2 + 40);
          v45 = *(_DWORD *)(a2 + 172);
          if ( (unsigned int)(v45 - 2) < 2 )
          {
LABEL_109:
            LODWORD(result) = nghttp3_qpack_decoder_emit_indexed_name(a1, a2, v40);
            if ( (_DWORD)result )
              goto LABEL_126;
            goto LABEL_130;
          }
          if ( v45 != 4 )
            goto LABEL_135;
        }
        nghttp3_qpack_decoder_emit_literal();
        goto LABEL_130;
      case 0xC:
        goto LABEL_103;
      case 0xD:
        if ( *(_QWORD *)(a2 + 152) > *(_QWORD *)(a1 + 96) )
          goto LABEL_96;
        *(_DWORD *)(a2 + 168) = 3;
        *(_QWORD *)(a2 + 72) = 0;
        *(_QWORD *)(a2 + 80) = 0;
        nghttp3_buf_init((_OWORD *)(a2 + 8));
        nghttp3_buf_init((_OWORD *)(a2 + 40));
        LOBYTE(v17) = 0;
        *(_OWORD *)(a2 + 116) = 0u;
        *(_OWORD *)(a2 + 104) = 0u;
        *(_OWORD *)(a2 + 88) = 0u;
        goto LABEL_75;
      default:
        goto LABEL_66;
    }
  }
}
