// _ngtcp2_qlog_parameters_set_transport_params @ 0x100492bb0
_QWORD *__fastcall ngtcp2_qlog_parameters_set_transport_params(_QWORD *result, __int64 *a2, int a3, int a4)
{
  _QWORD *v7; // x19
  __int64 v8; // x0
  _BYTE *v9; // x0
  _BYTE *v10; // x0
  const char *v11; // x1
  __int64 v12; // x2
  __int64 v13; // x0
  __int64 v14; // x0
  __int64 v15; // x2
  __int64 v16; // x8
  _BYTE *v17; // x0
  __int64 v18; // x0
  __int64 v19; // x2
  _WORD *v20; // x0
  __int64 v21; // x0
  __int64 v22; // x2
  _WORD *v23; // x0
  _BYTE *v24; // x0
  __int64 v25; // x0
  __int64 v26; // x8
  _BYTE *v27; // x0
  unsigned __int64 v28; // x21
  _WORD *v29; // x0
  _BYTE *v30; // x0
  __int64 v31; // x21
  _WORD *v32; // x0
  _BYTE *v33; // x0
  __int64 v34; // x21
  _WORD *v35; // x0
  _BYTE *v36; // x0
  unsigned __int64 v37; // x21
  _WORD *v38; // x0
  _BYTE *v39; // x0
  __int64 v40; // x21
  _WORD *v41; // x0
  _BYTE *v42; // x0
  __int64 v43; // x21
  _WORD *v44; // x0
  _BYTE *v45; // x0
  __int64 v46; // x21
  _WORD *v47; // x0
  _BYTE *v48; // x0
  __int64 v49; // x21
  _WORD *v50; // x0
  _BYTE *v51; // x0
  __int64 v52; // x21
  _WORD *v53; // x0
  _BYTE *v54; // x0
  __int64 v55; // x21
  _WORD *v56; // x0
  _BYTE *v57; // x0
  __int64 v58; // x21
  _WORD *v59; // x0
  __int64 v60; // x0
  __int64 v61; // x0
  __int64 v62; // x0
  __int64 v63; // x0
  __int64 v64; // x21
  _WORD *v65; // x0
  _BYTE *v66; // x0
  _BYTE *v67; // x0
  __int64 v68; // x0
  __int64 v69; // x0
  __int64 v70; // x21
  _WORD *v71; // x0
  _BYTE *v72; // x0
  __int64 v73; // x0
  __int64 v74; // x2
  _BYTE *v75; // x0
  _BYTE *v76; // x0
  __int64 v77; // x0
  __int64 v78; // x8
  __int64 v79; // x21
  _WORD *v80; // x0
  _BYTE *v81; // x0
  __int64 v82; // x0
  __int64 v83; // x0
  _WORD v84[1024]; // [xsp+8h] [xbp-858h] BYREF

  if ( *result )
  {
    v7 = result;
    v84[0] = 31518;
    v8 = sub_100493200();
    v9 = (_BYTE *)ngtcp2_cpymem(v8, ",\"name\":\"transport:parameters_set\",\"data\":{\"owner\":", 51);
    *v9 = 34;
    v10 = v9 + 1;
    if ( a4 )
    {
      v11 = "remote";
      v12 = 6;
    }
    else
    {
      v11 = "local";
      v12 = 5;
    }
    v13 = ngtcp2_cpymem(v10, v11, v12);
    *(_WORD *)v13 = 11298;
    *(_BYTE *)(v13 + 2) = 34;
    v14 = ngtcp2_cpymem(v13 + 3, "initial_source_connection_id", 28);
    *(_WORD *)v14 = 14882;
    v15 = a2[16];
    *(_BYTE *)(v14 + 2) = 34;
    v16 = ngtcp2_encode_hex(v14 + 3, a2 + 17, v15);
    *(_WORD *)v16 = 11298;
    v17 = (_BYTE *)(v16 + 2);
    if ( (a3 == 0) == a4 )
    {
      *(_BYTE *)(v16 + 2) = 34;
      v18 = ngtcp2_cpymem(v16 + 3, "original_destination_connection_id", 34);
      *(_WORD *)v18 = 14882;
      v19 = a2[12];
      *(_BYTE *)(v18 + 2) = 34;
      v20 = (_WORD *)ngtcp2_encode_hex(v18 + 3, a2 + 13, v19);
      *v20 = 11298;
      v17 = v20 + 1;
    }
    if ( *((_BYTE *)a2 + 292) )
    {
      *v17 = 34;
      v21 = ngtcp2_cpymem(v17 + 1, "retry_source_connection_id", 26);
      *(_WORD *)v21 = 14882;
      v22 = a2[20];
      *(_BYTE *)(v21 + 2) = 34;
      v23 = (_WORD *)ngtcp2_encode_hex(v21 + 3, a2 + 21, v22);
      *v23 = 11298;
      v17 = v23 + 1;
    }
    if ( *((_BYTE *)a2 + 288) )
    {
      v24 = (_BYTE *)ngtcp2_cpymem(v17, "\"stateless_reset_token\":{", 25);
      *v24 = 34;
      v25 = ngtcp2_cpymem(v24 + 1, "data", 4);
      *(_WORD *)v25 = 14882;
      *(_BYTE *)(v25 + 2) = 34;
      v26 = ngtcp2_encode_hex(v25 + 3, (char *)a2 + 294, 16);
      *(_WORD *)v26 = 32034;
      v17 = (_BYTE *)(v26 + 3);
      *(_BYTE *)(v26 + 2) = 44;
    }
    v27 = (_BYTE *)sub_100493260(v17, "disable_active_migration", 24, *((unsigned __int8 *)a2 + 289));
    *v27 = 44;
    v28 = a2[30];
    v27[1] = 34;
    v29 = (_WORD *)ngtcp2_cpymem(v27 + 2, "max_idle_timeout", 16);
    *v29 = 14882;
    v30 = (_BYTE *)ngtcp2_encode_uint(v29 + 1, v28 / 0xF4240);
    *v30 = 44;
    v31 = a2[31];
    v30[1] = 34;
    v32 = (_WORD *)ngtcp2_cpymem(v30 + 2, "max_udp_payload_size", 20);
    *v32 = 14882;
    v33 = (_BYTE *)ngtcp2_encode_uint(v32 + 1, v31);
    *v33 = 44;
    v34 = a2[33];
    v33[1] = 34;
    v35 = (_WORD *)ngtcp2_cpymem(v33 + 2, "ack_delay_exponent", 18);
    *v35 = 14882;
    v36 = (_BYTE *)ngtcp2_encode_uint(v35 + 1, v34);
    *v36 = 44;
    v37 = a2[34];
    v36[1] = 34;
    v38 = (_WORD *)ngtcp2_cpymem(v36 + 2, "max_ack_delay", 13);
    *v38 = 14882;
    v39 = (_BYTE *)ngtcp2_encode_uint(v38 + 1, v37 / 0xF4240);
    *v39 = 44;
    v40 = a2[32];
    v39[1] = 34;
    v41 = (_WORD *)ngtcp2_cpymem(v39 + 2, "active_connection_id_limit", 26);
    *v41 = 14882;
    v42 = (_BYTE *)ngtcp2_encode_uint(v41 + 1, v40);
    *v42 = 44;
    v43 = a2[27];
    v42[1] = 34;
    v44 = (_WORD *)ngtcp2_cpymem(v42 + 2, "initial_max_data", 16);
    *v44 = 14882;
    v45 = (_BYTE *)ngtcp2_encode_uint(v44 + 1, v43);
    *v45 = 44;
    v46 = a2[24];
    v45[1] = 34;
    v47 = (_WORD *)ngtcp2_cpymem(v45 + 2, "initial_max_stream_data_bidi_local", 34);
    *v47 = 14882;
    v48 = (_BYTE *)ngtcp2_encode_uint(v47 + 1, v46);
    *v48 = 44;
    v49 = a2[25];
    v48[1] = 34;
    v50 = (_WORD *)ngtcp2_cpymem(v48 + 2, "initial_max_stream_data_bidi_remote", 35);
    *v50 = 14882;
    v51 = (_BYTE *)ngtcp2_encode_uint(v50 + 1, v49);
    *v51 = 44;
    v52 = a2[26];
    v51[1] = 34;
    v53 = (_WORD *)ngtcp2_cpymem(v51 + 2, "initial_max_stream_data_uni", 27);
    *v53 = 14882;
    v54 = (_BYTE *)ngtcp2_encode_uint(v53 + 1, v52);
    *v54 = 44;
    v55 = a2[28];
    v54[1] = 34;
    v56 = (_WORD *)ngtcp2_cpymem(v54 + 2, "initial_max_streams_bidi", 24);
    *v56 = 14882;
    v57 = (_BYTE *)ngtcp2_encode_uint(v56 + 1, v55);
    *v57 = 44;
    v58 = a2[29];
    v57[1] = 34;
    v59 = (_WORD *)ngtcp2_cpymem(v57 + 2, "initial_max_streams_uni", 23);
    *v59 = 14882;
    v60 = ngtcp2_encode_uint(v59 + 1, v58);
    if ( *((_BYTE *)a2 + 293) )
    {
      *(_WORD *)v60 = 8748;
      v61 = ngtcp2_cpymem(v60 + 2, "preferred_address", 17);
      *(_WORD *)v61 = 14882;
      *(_BYTE *)(v61 + 2) = 123;
      if ( *((_BYTE *)a2 + 76) )
      {
        *(_BYTE *)(v61 + 3) = 34;
        v62 = ngtcp2_cpymem(v61 + 4, "ip_v4", 5);
        *(_WORD *)v62 = 14882;
        *(_BYTE *)(v62 + 2) = 34;
        v63 = ngtcp2_encode_hex(v62 + 3, (char *)a2 + 36, 4);
        *(_WORD *)v63 = 11298;
        v64 = bswap32(*((unsigned __int16 *)a2 + 17)) >> 16;
        *(_BYTE *)(v63 + 2) = 34;
        v65 = (_WORD *)ngtcp2_cpymem(v63 + 3, "port_v4", 7);
        *v65 = 14882;
        v66 = (_BYTE *)ngtcp2_encode_uint(v65 + 1, v64);
        *v66 = 44;
        v67 = v66 + 1;
      }
      else
      {
        v67 = (_BYTE *)(v61 + 3);
      }
      if ( *((_BYTE *)a2 + 77) )
      {
        *v67 = 34;
        v68 = ngtcp2_cpymem(v67 + 1, "ip_v6", 5);
        *(_WORD *)v68 = 14882;
        *(_BYTE *)(v68 + 2) = 34;
        v69 = ngtcp2_encode_hex(v68 + 3, a2 + 7, 16);
        *(_WORD *)v69 = 11298;
        v70 = bswap32(*((unsigned __int16 *)a2 + 25)) >> 16;
        *(_BYTE *)(v69 + 2) = 34;
        v71 = (_WORD *)ngtcp2_cpymem(v69 + 3, "port_v6", 7);
        *v71 = 14882;
        v72 = (_BYTE *)ngtcp2_encode_uint(v71 + 1, v70);
        *v72 = 44;
        v67 = v72 + 1;
      }
      *v67 = 34;
      v73 = ngtcp2_cpymem(v67 + 1, "connection_id", 13);
      *(_WORD *)v73 = 14882;
      v74 = *a2;
      *(_BYTE *)(v73 + 2) = 34;
      v75 = (_BYTE *)ngtcp2_encode_hex(v73 + 3, a2 + 1, v74);
      *v75 = 34;
      v76 = (_BYTE *)ngtcp2_cpymem(v75 + 1, ",\"stateless_reset_token\":{", 26);
      *v76 = 34;
      v77 = ngtcp2_cpymem(v76 + 1, "data", 4);
      *(_WORD *)v77 = 14882;
      *(_BYTE *)(v77 + 2) = 34;
      v78 = ngtcp2_encode_hex(v77 + 3, (char *)a2 + 78, 16);
      *(_WORD *)v78 = 32034;
      v60 = v78 + 3;
      *(_BYTE *)(v78 + 2) = 125;
    }
    *(_BYTE *)v60 = 44;
    v79 = a2[35];
    *(_BYTE *)(v60 + 1) = 34;
    v80 = (_WORD *)ngtcp2_cpymem(v60 + 2, "max_datagram_frame_size", 23);
    *v80 = 14882;
    v81 = (_BYTE *)ngtcp2_encode_uint(v80 + 1, v79);
    *v81 = 44;
    v82 = sub_100493260(v81 + 1, "grease_quic_bit", 15, *((unsigned __int8 *)a2 + 310));
    v83 = ngtcp2_cpymem(v82, "}}\n", 3);
    return (_QWORD *)((__int64 (__fastcall *)(_QWORD, _QWORD, _WORD *, __int64))*v7)(v7[7], 0, v84, v83 - (_QWORD)v84);
  }
  return result;
}
