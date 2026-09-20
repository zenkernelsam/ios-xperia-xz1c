// _ngtcp2_cc_cubic_cc_on_ack_recv @ 0x1004720a8
_QWORD *__fastcall ngtcp2_cc_cubic_cc_on_ack_recv(_QWORD *result, _QWORD *a2, unsigned __int64 *a3, __int64 a4)
{
  _QWORD *v7; // x19
  __int64 v8; // x8
  _BOOL4 v9; // w10
  unsigned __int64 v10; // x9
  unsigned __int64 v11; // x12
  unsigned __int64 v13; // x24
  unsigned __int64 v14; // x25
  unsigned __int64 v15; // x8
  __int64 (__fastcall **v16)(_QWORD, _QWORD, _BYTE *); // x8
  __int64 v17; // x23
  __int64 v18; // x0
  int v19; // w0
  int v20; // w0
  int v21; // w0
  int v22; // w0
  int v23; // w0
  __int64 v24; // x0
  int v25; // w0
  __int64 v26; // x0
  _BYTE *v27; // x0
  __int64 (__fastcall **v28)(_QWORD, _QWORD, _BYTE *); // x8
  __int64 (__fastcall *v29)(_QWORD, _QWORD, _BYTE *); // x9
  __int64 v30; // x10
  __int64 v31; // x10
  unsigned __int64 v32; // x14
  __int64 v33; // x11
  __int64 v34; // x10
  __int64 v35; // x13
  unsigned __int64 v36; // x15
  unsigned __int64 v37; // x17
  unsigned __int64 v38; // x12
  unsigned __int64 v39; // kr00_8
  unsigned __int64 v40; // x2
  unsigned __int64 v41; // x11
  unsigned __int64 v42; // x16
  unsigned __int64 v43; // x12
  unsigned __int64 v44; // x11
  unsigned __int64 v45; // kr08_8
  unsigned __int64 v46; // x13
  unsigned __int64 v47; // x11
  unsigned __int64 v48; // x22
  unsigned __int64 v49; // x12
  unsigned __int64 v50; // x9
  unsigned __int64 v51; // x12
  unsigned __int64 v52; // x12
  unsigned __int64 v53; // x9
  unsigned __int64 v54; // x10
  unsigned __int64 v55; // x9
  unsigned __int64 v56; // x10
  __int64 v57; // x8
  __int64 v58; // x23
  __int64 v59; // x0
  int v60; // w0
  int v61; // w0
  int v62; // w0
  int v63; // w0
  int v64; // w0
  __int64 v65; // x0
  int v66; // w0
  __int64 v67; // x0
  int v68; // w0
  __int64 v69; // x0
  int v70; // w0
  __int64 v71; // x0
  int v72; // w0
  __int64 v73; // x0
  _BYTE *v74; // x0
  __int64 v75; // x8
  __int64 (__fastcall *v76)(_QWORD, _QWORD, _BYTE *); // x3
  unsigned __int64 v77; // x8
  unsigned __int64 v78; // x9
  unsigned __int64 v79; // x10
  __int64 v80; // x8
  unsigned __int64 v81; // x9
  unsigned __int64 v82; // x10
  __int64 (__fastcall **v83)(_QWORD, _QWORD, _BYTE *); // x8
  __int64 v84; // x21
  __int64 v85; // x0
  int v86; // w0
  int v87; // w0
  int v88; // w0
  int v89; // w0
  int v90; // w0
  int v91; // w0
  _BYTE *v92; // x0
  __int64 (__fastcall **v93)(_QWORD, _QWORD, _BYTE *); // x8
  __int64 (__fastcall *v94)(_QWORD, _QWORD, _BYTE *); // x9
  __int64 v95; // x8

  v7 = result;
  v8 = result[9];
  if ( *(_DWORD *)(v8 + 72) )
    v9 = *(_DWORD *)(v8 + 128) == 0;
  else
    v9 = 0;
  v10 = *a3;
  if ( *a3 )
  {
    v11 = a2[16];
    if ( v11 == -1 || v11 < a3[3] )
    {
      v13 = a3[2];
      v14 = result[36];
      if ( v13 >= v14 )
      {
        result[36] = *(_QWORD *)(v8 + 80);
        *(_DWORD *)(v8 + 128) = 0;
      }
      v15 = a2[14];
      if ( v15 >= a2[15] )
      {
        if ( v9 )
        {
          if ( result[15] == -1 )
            result[15] = a4;
        }
        else
        {
          v30 = result[15];
          if ( v30 == -1 )
          {
            v31 = result[16];
          }
          else
          {
            v31 = a4 - v30 + result[16];
            result[15] = -1;
            result[16] = v31;
          }
          v32 = result[12];
          v33 = a4 - (v31 + result[13]);
          v34 = a2[18];
          v35 = 4 * v34;
          v36 = result[11];
          v37 = (unsigned __int64)((2 * ((v33 + a2[2]) & 0x3FFFFFFFFFFFFFuLL) * (unsigned __int128)0x44B82FA09B5A53uLL) >> 64) >> 11;
          v38 = v32 - v37;
          if ( v37 >= v32 )
            v38 = v37 - v32;
          if ( v38 >= 0x384000 )
            v38 = 3686400;
          v39 = ((((v38 * v38) >> 10) * v38) >> 10) * v35;
          v40 = v36 - v39 / 0x2800;
          if ( v36 < v39 / 0x2800 )
            v40 = 0;
          v41 = (2 * (v33 & 0x3FFFFFFFFFFFFFuLL) * (unsigned __int128)0x44B82FA09B5A53uLL) >> 64;
          v42 = v41 >> 11;
          v43 = result[11] + v39 / 0x2800;
          if ( v37 < v32 )
            v43 = v40;
          v44 = v32 - (v41 >> 11);
          if ( v42 >= v32 )
            v44 = v42 - v32;
          if ( v44 >= 0x384000 )
            v44 = 3686400;
          v45 = ((((v44 * v44) >> 10) * v44) >> 10) * v35;
          v46 = result[11] - v45 / 0x2800;
          if ( result[11] < v45 / 0x2800 )
            v46 = 0;
          v47 = result[11] + v45 / 0x2800;
          if ( v42 < v32 )
            v47 = v46;
          v48 = v15;
          if ( v43 >= v15 )
          {
            if ( 3 * v15 >= 2 * v43 )
              v48 = v43;
            else
              v48 = (3 * v15) >> 1;
          }
          v49 = result[18] + v34 * v10;
          v50 = v49 / v15;
          v51 = v49 % v15;
          result[18] = v51;
          if ( v51 >= v15 )
            sub_100527A60();
          v52 = result[14];
          if ( v52 < result[10] )
            v50 = 9 * v50 / 0x11;
          v53 = v50 + v52;
          result[14] = v53;
          if ( v53 <= v47 )
          {
            v54 = result[17] + (v48 - v15) * v34;
            v55 = v54 / v15;
            v56 = v54 % v15;
            result[17] = v56;
            if ( v56 >= v15 )
              sub_100527A88();
            v53 = v55 + v15;
          }
          a2[14] = v53;
          result = (_QWORD *)sub_100471B88(a2);
          v57 = *v7;
          if ( (*(_QWORD *)*v7 || *(_QWORD *)(v57 + 8)) && (*(_BYTE *)(v57 + 16) & 0x40) != 0 )
          {
            v58 = ngtcp2_fmt_write_str(*(_QWORD *)(v57 + 96), "I");
            v59 = ngtcp2_log_timestamp(*v7);
            v60 = ngtcp2_fmt_write_uint64w(v58, v59, 8);
            v61 = ngtcp2_fmt_write_str(v60, " 0x");
            v62 = ngtcp2_fmt_write_str(v61, (char *)(*v7 + 48LL));
            v63 = ngtcp2_fmt_write_str(v62, " ");
            v64 = ngtcp2_fmt_write_str(v63, "cca");
            v65 = ngtcp2_fmt_write_str(v64, " ");
            v66 = ngtcp2_fmt_write_uint64(v65, *a3);
            v67 = ngtcp2_fmt_write_str(v66, " bytes acked, cubic-ca cwnd=");
            v68 = ngtcp2_fmt_write_uint64(v67, a2[14]);
            v69 = ngtcp2_fmt_write_str(v68, " k_m=");
            v70 = ngtcp2_fmt_write_uint64(v69, v7[12]);
            v71 = ngtcp2_fmt_write_str(v70, " target=");
            v72 = ngtcp2_fmt_write_uint64(v71, v48);
            v73 = ngtcp2_fmt_write_str(v72, " w_est=");
            v74 = (_BYTE *)ngtcp2_fmt_write_uint64(v73, v7[14]);
            *v74 = 0;
            v75 = *v7;
            v76 = *(__int64 (__fastcall **)(_QWORD, _QWORD, _BYTE *))*v7;
            if ( v76 )
              return (_QWORD *)v76(*(_QWORD *)(v75 + 40), *(_QWORD *)(*v7 + 96LL), &v74[-*(_QWORD *)(*v7 + 96LL)]);
            else
              return (_QWORD *)(*(__int64 (**)(_QWORD, const char *, ...))(v75 + 8))(
                                 *(_QWORD *)(v75 + 40),
                                 "%s",
                                 *(const char **)(*v7 + 96LL));
          }
        }
      }
      else
      {
        if ( !v9 )
        {
          if ( result[35] )
            v10 >>= 2;
          a2[14] = v10 + v15;
          result = (_QWORD *)sub_100471B88(a2);
          v16 = (__int64 (__fastcall **)(_QWORD, _QWORD, _BYTE *))*v7;
          if ( (*(_QWORD *)*v7 || v16[1]) && ((_BYTE)v16[2] & 0x40) != 0 )
          {
            v17 = ngtcp2_fmt_write_str((int)v16[12], "I");
            v18 = ngtcp2_log_timestamp(*v7);
            v19 = ngtcp2_fmt_write_uint64w(v17, v18, 8);
            v20 = ngtcp2_fmt_write_str(v19, " 0x");
            v21 = ngtcp2_fmt_write_str(v20, (char *)(*v7 + 48LL));
            v22 = ngtcp2_fmt_write_str(v21, " ");
            v23 = ngtcp2_fmt_write_str(v22, "cca");
            v24 = ngtcp2_fmt_write_str(v23, " ");
            v25 = ngtcp2_fmt_write_uint64(v24, *a3);
            v26 = ngtcp2_fmt_write_str(v25, " bytes acked, slow start cwnd=");
            v27 = (_BYTE *)ngtcp2_fmt_write_uint64(v26, a2[14]);
            *v27 = 0;
            v28 = (__int64 (__fastcall **)(_QWORD, _QWORD, _BYTE *))*v7;
            v29 = *(__int64 (__fastcall **)(_QWORD, _QWORD, _BYTE *))*v7;
            if ( v29 )
              result = (_QWORD *)v29(v28[5], *(_QWORD *)(*v7 + 96LL), &v27[-*(_QWORD *)(*v7 + 96LL)]);
            else
              result = (_QWORD *)((__int64 (*)(_QWORD, const char *, ...))v28[1])(
                                   v28[5],
                                   "%s",
                                   *(const char **)(*v7 + 96LL));
          }
        }
        v77 = v7[30];
        if ( v13 >= v14 )
        {
          v7[31] = v77;
          v80 = v7[35];
          if ( !v80 )
          {
            v7[30] = a3[4];
            v7[33] = 1;
            return result;
          }
          v78 = v80 + 1;
          v7[35] = v80 + 1;
          v77 = -1;
          v79 = 1;
        }
        else
        {
          v78 = v7[35];
          v79 = v7[33] + 1LL;
        }
        if ( v77 >= a3[4] )
          v77 = a3[4];
        v7[30] = v77;
        v7[33] = v79;
        if ( v78 )
        {
          if ( v77 >= v7[34] )
          {
            if ( v78 >= 5 )
            {
              v83 = (__int64 (__fastcall **)(_QWORD, _QWORD, _BYTE *))*v7;
              if ( (*(_QWORD *)*v7 || v83[1]) && ((_BYTE)v83[2] & 0x40) != 0 )
              {
                v84 = ngtcp2_fmt_write_str((int)v83[12], "I");
                v85 = ngtcp2_log_timestamp(*v7);
                v86 = ngtcp2_fmt_write_uint64w(v84, v85, 8);
                v87 = ngtcp2_fmt_write_str(v86, " 0x");
                v88 = ngtcp2_fmt_write_str(v87, (char *)(*v7 + 48LL));
                v89 = ngtcp2_fmt_write_str(v88, " ");
                v90 = ngtcp2_fmt_write_str(v89, "cca");
                v91 = ngtcp2_fmt_write_str(v90, " ");
                v92 = (_BYTE *)ngtcp2_fmt_write_str(v91, "HyStart++ exit slow start");
                *v92 = 0;
                v93 = (__int64 (__fastcall **)(_QWORD, _QWORD, _BYTE *))*v7;
                v94 = *(__int64 (__fastcall **)(_QWORD, _QWORD, _BYTE *))*v7;
                if ( v94 )
                  result = (_QWORD *)v94(v93[5], *(_QWORD *)(*v7 + 96LL), &v92[-*(_QWORD *)(*v7 + 96LL)]);
                else
                  result = (_QWORD *)((__int64 (*)(_QWORD, const char *, ...))v93[1])(
                                       v93[5],
                                       "%s",
                                       *(const char **)(*v7 + 96LL));
              }
              v95 = a2[14];
              a2[15] = v95;
              v7[10] = v95;
              v7[11] = v95;
              v7[13] = a4;
              v7[14] = v95;
            }
          }
          else
          {
            v7[34] = -1;
            v7[35] = 0;
          }
        }
        else if ( v77 != -1 && v79 >= 8 )
        {
          v81 = v7[31];
          if ( v81 != -1 )
          {
            v82 = v81 >> 3;
            if ( v81 >> 3 >= 0xF42400 )
              v82 = 16000000;
            if ( v82 <= 0x3D0900 )
              v82 = 4000000;
            if ( v77 >= v82 + v81 )
            {
              v7[34] = v77;
              v7[35] = 1;
            }
          }
        }
      }
    }
  }
  return result;
}
