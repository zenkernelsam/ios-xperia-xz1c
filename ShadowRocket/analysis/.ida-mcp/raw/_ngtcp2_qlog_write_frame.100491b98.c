// _ngtcp2_qlog_write_frame @ 0x100491b98
_QWORD *__fastcall ngtcp2_qlog_write_frame(_QWORD *result, __int64 *a2)
{
  _QWORD *v3; // x19
  __int64 v4; // x8
  _BYTE *v5; // x0
  unsigned __int64 v6; // x21
  _WORD *v7; // x0
  __int64 v8; // x0
  _BYTE *v9; // x0
  __int64 v10; // x22
  __int64 v11; // x23
  __int64 v12; // x21
  __int64 v13; // x0
  __int64 v14; // x24
  unsigned __int64 v15; // x25
  _QWORD *v16; // x8
  __int64 v17; // x28
  __int64 v18; // x22
  __int64 v19; // x21
  _WORD *v20; // x0
  _BYTE *v21; // x0
  __int64 v22; // x21
  _WORD *v23; // x0
  _BYTE *v24; // x0
  __int64 v25; // x20
  _WORD *v26; // x0
  _WORD *v27; // x0
  _BYTE *v28; // x0
  __int64 v29; // x8
  _BYTE *v30; // x0
  const char *v31; // x1
  __int64 v32; // x2
  _BYTE *v33; // x0
  __int64 v34; // x8
  _BYTE *v35; // x0
  const char *v36; // x1
  __int64 v37; // x2
  _BYTE *v38; // x0
  __int64 v39; // x8
  _BYTE *v40; // x0
  const char *v41; // x1
  __int64 v42; // x2
  _BYTE *v43; // x21
  const char *v44; // x1
  _BYTE *v45; // x0
  __int64 v46; // x2
  _BYTE *v47; // x0
  const char *v48; // x1
  __int64 v49; // x2
  _BYTE *v50; // x0
  __int64 v51; // x0
  __int64 v52; // x0
  _WORD *v53; // x0
  __int64 v54; // x0
  __int64 v55; // x21
  _WORD *v56; // x0
  _BYTE *v57; // x0
  _WORD *v58; // x0
  __int64 v59; // x0

  if ( *result )
  {
    v3 = result;
    result = (_QWORD *)result[6];
    switch ( *a2 )
    {
      case 0LL:
        if ( v3[4] - (_QWORD)result >= 0x19u )
        {
          v48 = "{\"frame_type\":\"padding\"}";
          v49 = 24;
          goto LABEL_58;
        }
        break;
      case 1LL:
        if ( v3[4] - (_QWORD)result >= 0x16u )
        {
          v48 = "{\"frame_type\":\"ping\"}";
          v49 = 21;
          goto LABEL_58;
        }
        break;
      case 2LL:
      case 3LL:
        v4 = 113;
        if ( *a2 == 3 )
          v4 = 192;
        if ( v3[4] - (_QWORD)result >= (unsigned __int64)(v4 + 42 * a2[8]) )
        {
          v5 = (_BYTE *)ngtcp2_cpymem(result, "{\"frame_type\":\"ack\",", 20);
          v6 = a2[3];
          *v5 = 34;
          v7 = (_WORD *)ngtcp2_cpymem(v5 + 1, "ack_delay", 9);
          *v7 = 14882;
          v8 = ngtcp2_encode_uint(v7 + 1, v6 / 0xF4240);
          v9 = (_BYTE *)ngtcp2_cpymem(v8, ",\"acked_ranges\":[", 17);
          v10 = a2[1];
          v11 = a2[7];
          v12 = v10 - v11;
          *v9 = 91;
          v13 = ngtcp2_encode_uint(v9 + 1, v10 - v11);
          if ( v11 )
          {
            *(_BYTE *)v13 = 44;
            v13 = ngtcp2_encode_uint(v13 + 1, v10);
          }
          *(_BYTE *)v13 = 93;
          if ( a2[8] )
          {
            v14 = 0;
            v15 = 0;
            do
            {
              v16 = (_QWORD *)(a2[9] + v14);
              v17 = v16[1];
              v18 = v12 - *v16 - 2;
              v12 = v18 - v17;
              *(_WORD *)(v13 + 1) = 23340;
              v13 = ngtcp2_encode_uint(v13 + 3, v18 - v17);
              if ( v17 )
              {
                *(_BYTE *)v13 = 44;
                v13 = ngtcp2_encode_uint(v13 + 1, v18);
              }
              *(_BYTE *)v13 = 93;
              ++v15;
              v14 += 16;
            }
            while ( v15 < a2[8] );
          }
          *(_BYTE *)(v13 + 1) = 93;
          if ( *a2 == 3 )
          {
            *(_BYTE *)(v13 + 2) = 44;
            v19 = a2[5];
            *(_BYTE *)(v13 + 3) = 34;
            v20 = (_WORD *)ngtcp2_cpymem(v13 + 4, "ect1", 4);
            *v20 = 14882;
            v21 = (_BYTE *)ngtcp2_encode_uint(v20 + 1, v19);
            *v21 = 44;
            v22 = a2[4];
            v21[1] = 34;
            v23 = (_WORD *)ngtcp2_cpymem(v21 + 2, "ect0", 4);
            *v23 = 14882;
            v24 = (_BYTE *)ngtcp2_encode_uint(v23 + 1, v22);
            *v24 = 44;
            v25 = a2[6];
            v24[1] = 34;
            v26 = (_WORD *)ngtcp2_cpymem(v24 + 2, "ce", 2);
            *v26 = 14882;
            v27 = v26 + 1;
            goto LABEL_67;
          }
          v50 = (_BYTE *)(v13 + 2);
          goto LABEL_68;
        }
        break;
      case 4LL:
        if ( v3[4] - (_QWORD)result >= 0x80u )
        {
          v47 = (_BYTE *)sub_1004921EC(result);
          goto LABEL_69;
        }
        break;
      case 5LL:
        if ( v3[4] - (_QWORD)result >= 0x5Fu )
        {
          v47 = (_BYTE *)sub_1004922B8();
          goto LABEL_69;
        }
        break;
      case 6LL:
        if ( v3[4] - (_QWORD)result >= 0x52u )
        {
          v47 = (_BYTE *)sub_100492350();
          goto LABEL_69;
        }
        break;
      case 7LL:
        if ( v3[4] - (_QWORD)result >= (unsigned __int64)(2 * a2[2] + 76) )
        {
          v47 = (_BYTE *)sub_1004923F4();
          goto LABEL_69;
        }
        break;
      case 8LL:
        if ( v3[4] - (_QWORD)result >= 0x7Du )
        {
          v47 = (_BYTE *)sub_1004924A8();
          goto LABEL_69;
        }
        break;
      case 16LL:
        if ( v3[4] - (_QWORD)result >= 0x38u )
        {
          v47 = (_BYTE *)sub_1004925B4();
          goto LABEL_69;
        }
        break;
      case 17LL:
        if ( v3[4] - (_QWORD)result >= 0x5Fu )
        {
          v47 = (_BYTE *)sub_100492614();
          goto LABEL_69;
        }
        break;
      case 18LL:
      case 19LL:
        if ( v3[4] - (_QWORD)result >= 0x5Au )
        {
          v33 = (_BYTE *)ngtcp2_cpymem(result, "{\"frame_type\":\"max_streams\",\"stream_type\":", 42);
          v34 = *a2;
          *v33 = 34;
          v35 = v33 + 1;
          if ( v34 == 18 )
          {
            v36 = "bidirectional";
            v37 = 13;
          }
          else
          {
            v36 = "unidirectional";
            v37 = 14;
          }
          v52 = ngtcp2_cpymem(v35, v36, v37);
          *(_WORD *)v52 = 11298;
          v25 = a2[1];
          *(_BYTE *)(v52 + 2) = 34;
          v44 = "maximum";
          v45 = (_BYTE *)(v52 + 3);
          v46 = 7;
          goto LABEL_64;
        }
        break;
      case 20LL:
        if ( v3[4] - (_QWORD)result >= 0x3Au )
        {
          v47 = (_BYTE *)sub_1004926AC();
          goto LABEL_69;
        }
        break;
      case 21LL:
        if ( v3[4] - (_QWORD)result >= 0x61u )
        {
          v47 = (_BYTE *)sub_10049270C();
          goto LABEL_69;
        }
        break;
      case 22LL:
      case 23LL:
        if ( v3[4] - (_QWORD)result >= 0x5Cu )
        {
          v28 = (_BYTE *)ngtcp2_cpymem(result, "{\"frame_type\":\"streams_blocked\",\"stream_type\":", 46);
          v29 = *a2;
          *v28 = 34;
          v30 = v28 + 1;
          if ( v29 == 22 )
          {
            v31 = "bidirectional";
            v32 = 13;
          }
          else
          {
            v31 = "unidirectional";
            v32 = 14;
          }
          v51 = ngtcp2_cpymem(v30, v31, v32);
          *(_WORD *)v51 = 11298;
          v25 = a2[1];
          *(_BYTE *)(v51 + 2) = 34;
          v44 = "limit";
          v45 = (_BYTE *)(v51 + 3);
          v46 = 5;
          goto LABEL_64;
        }
        break;
      case 24LL:
        if ( v3[4] - (_QWORD)result >= 0x119u )
        {
          v47 = (_BYTE *)sub_1004927A4();
          goto LABEL_69;
        }
        break;
      case 25LL:
        if ( v3[4] - (_QWORD)result >= 0x4Cu )
        {
          v47 = (_BYTE *)sub_1004928EC();
          goto LABEL_69;
        }
        break;
      case 26LL:
        if ( v3[4] - (_QWORD)result >= 0x3Au )
        {
          v47 = (_BYTE *)sub_10049294C();
          goto LABEL_69;
        }
        break;
      case 27LL:
        if ( v3[4] - (_QWORD)result >= 0x39u )
        {
          v47 = (_BYTE *)sub_1004929B4();
          goto LABEL_69;
        }
        break;
      case 28LL:
      case 29LL:
        if ( v3[4] - (_QWORD)result >= 0x84u )
        {
          v38 = (_BYTE *)ngtcp2_cpymem(result, "{\"frame_type\":\"connection_close\",\"error_space\":", 47);
          v39 = *a2;
          *v38 = 34;
          v40 = v38 + 1;
          if ( v39 == 28 )
          {
            v41 = "transport";
            v42 = 9;
          }
          else
          {
            v41 = "application";
            v42 = 11;
          }
          v54 = ngtcp2_cpymem(v40, v41, v42);
          *(_WORD *)v54 = 11298;
          v55 = a2[1];
          *(_BYTE *)(v54 + 2) = 34;
          v56 = (_WORD *)ngtcp2_cpymem(v54 + 3, "error_code", 10);
          *v56 = 14882;
          v57 = (_BYTE *)ngtcp2_encode_uint(v56 + 1, v55);
          *v57 = 44;
          v25 = a2[1];
          v57[1] = 34;
          v58 = (_WORD *)ngtcp2_cpymem(v57 + 2, "raw_error_code", 14);
          *v58 = 14882;
          v27 = v58 + 1;
          goto LABEL_67;
        }
        break;
      case 30LL:
        if ( v3[4] - (_QWORD)result >= 0x20u )
        {
          v48 = "{\"frame_type\":\"handshake_done\"}";
          v49 = 31;
LABEL_58:
          v47 = (_BYTE *)ngtcp2_cpymem(result, v48, v49);
          goto LABEL_69;
        }
        break;
      case 48LL:
      case 49LL:
        if ( v3[4] - (_QWORD)result >= 0x37u )
        {
          v43 = (_BYTE *)ngtcp2_cpymem(result, "{\"frame_type\":\"datagram\",", 25);
          v25 = ngtcp2_vec_len(a2[3], a2[2]);
          *v43 = 34;
          v44 = "length";
          v45 = v43 + 1;
          v46 = 6;
LABEL_64:
          v53 = (_WORD *)ngtcp2_cpymem(v45, v44, v46);
          *v53 = 14882;
          v27 = v53 + 1;
LABEL_67:
          v50 = (_BYTE *)ngtcp2_encode_uint(v27, v25);
LABEL_68:
          *v50 = 125;
          v47 = v50 + 1;
LABEL_69:
          *v47 = 44;
          result = v47 + 1;
          v3[6] = result;
        }
        break;
      default:
        v59 = ngtcp2_unreachable_fail("ngtcp2_qlog.c", 876, "ngtcp2_qlog_write_frame");
        result = (_QWORD *)sub_1004921EC(v59);
        break;
    }
  }
  return result;
}
