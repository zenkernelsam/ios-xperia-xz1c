// _wa_sudoku_client_feed @ 0x1004b8564
__int64 __fastcall wa_sudoku_client_feed(
        __int64 a1,
        __int64 a2,
        __int64 a3,
        unsigned __int64 *a4,
        _DWORD *a5,
        __int64 a6,
        __int64 a7,
        __int64 a8,
        __int64 a9,
        __int64 a10,
        __int64 a11,
        __int64 a12,
        __int64 a13,
        int a14,
        __int16 a15,
        char a16,
        char a17,
        __int128 a18,
        __int128 a19,
        __int128 a20,
        __int128 a21,
        __int128 a22,
        __int128 a23,
        __int128 a24,
        __int128 a25,
        __int128 a26,
        int a27)
{
  __int64 result; // x0
  __int64 *v31; // x0
  __int64 *v32; // x3
  int v33; // w0
  unsigned __int64 v34; // x22
  unsigned __int64 *v35; // x23
  unsigned __int64 v36; // x8
  unsigned __int64 v37; // x24
  int v38; // w27
  unsigned __int64 *v39; // x25
  unsigned __int64 v40; // x28
  __int64 v41; // x26
  unsigned __int64 v42; // x8
  bool v43; // cf
  int v44; // w0
  int v45; // w10
  int v46; // w24
  bool v47; // zf
  __int64 v48; // x3
  __int64 v49; // x4
  __int64 v50; // x5
  __int64 v51; // x6
  __int64 v52; // x7
  unsigned __int64 v53; // x1
  int v54; // w0
  _BOOL4 v55; // w9
  void *v56; // [xsp+0h] [xbp-130h]
  unsigned __int8 *v57; // [xsp+8h] [xbp-128h] BYREF
  void *v58; // [xsp+10h] [xbp-120h] BYREF
  unsigned __int8 *v59; // [xsp+18h] [xbp-118h] BYREF
  __int64 v60; // [xsp+20h] [xbp-110h] BYREF
  __int64 v61; // [xsp+28h] [xbp-108h] BYREF
  __int64 v62[4]; // [xsp+30h] [xbp-100h] BYREF
  _OWORD v63[2]; // [xsp+50h] [xbp-E0h] BYREF
  _OWORD v64[2]; // [xsp+70h] [xbp-C0h] BYREF
  __int128 v65; // [xsp+90h] [xbp-A0h] BYREF
  _BYTE v66[32]; // [xsp+A0h] [xbp-90h] BYREF
  int v67; // [xsp+C0h] [xbp-70h]

  if ( a5 )
    *a5 = 0;
  result = 0xFFFFFFFFLL;
  if ( a1 && a4 && !*(_BYTE *)(a1 + 314) && *(_BYTE *)(a1 + 311) && (a2 || !a3) )
  {
    if ( a3
      && ((v31 = *(__int64 **)(a1 + 144), v32 = (__int64 *)(a1 + 152), !*(_BYTE *)(a1 + 310))
        ? (v33 = wa_sudoku_obfs_decode(
                   (__int64)v31,
                   a2,
                   a3,
                   v32,
                   (__int64)a5,
                   a6,
                   a7,
                   a8,
                   (__int64)v56,
                   (int)v57,
                   SWORD2(v57),
                   SBYTE6(v57),
                   SHIBYTE(v57),
                   v58,
                   v59))
        : (v33 = wa_sudoku_obfs_decode_packed(v31, a2, a3, v32, (__int64)a5, a6, a7, a8, v56, v57)),
          !v33) )
    {
LABEL_66:
      *(_BYTE *)(a1 + 314) = 1;
      return 0xFFFFFFFFLL;
    }
    else
    {
      v34 = 0;
      HIDWORD(v56) = 0;
      v35 = (unsigned __int64 *)(a1 + 184);
LABEL_16:
      while ( 1 )
      {
        v36 = *(_QWORD *)(a1 + 152);
        v37 = v36 - v34;
        if ( v36 <= v34 )
          break;
        v38 = *(unsigned __int8 *)(a1 + 312);
        if ( *(_BYTE *)(a1 + 312) )
          v39 = a4;
        else
          v39 = (unsigned __int64 *)(a1 + 184);
        v40 = *v39;
        v57 = 0;
        v41 = *(_QWORD *)(a1 + 168);
        if ( !v38 && !*(_QWORD *)(a1 + 192) && !(unsigned int)sudoku_buf_alloc(a1 + 184, 64) )
          goto LABEL_66;
        if ( *(_BYTE *)(a1 + 125) != 1 )
        {
          if ( v37 < 2 )
            break;
          v42 = __rev16(*(unsigned __int16 *)(v41 + v34)) + 2LL;
          v43 = v37 >= v42;
          v37 = v42;
          if ( !v43 )
            break;
        }
        v44 = wa_sudoku_record_decrypt(
                a1 + 16,
                v41 + v34,
                v37,
                (unsigned __int64 *)&v57,
                v39,
                a6,
                a7,
                a8,
                (__int64)v56,
                (__int64)v57,
                (__int64)v58,
                (__int64)v59,
                v60,
                v61,
                v62[0]);
        if ( !v44 )
          break;
        if ( v44 < 0 || !v57 )
          goto LABEL_66;
        v34 += (unsigned __int64)v57;
        if ( !v38 )
        {
          while ( 1 )
          {
            while ( 1 )
            {
              if ( *(_BYTE *)(a1 + 312) )
              {
                if ( *v35 )
                {
                  if ( !sudoku_buf_cat(a4, *(_QWORD *)(a1 + 200), *v35) )
                    goto LABEL_66;
                  if ( a5 )
                    *a5 |= 2u;
                }
                sub_1004B8158(a1 + 184);
                v55 = *(_BYTE *)(a1 + 312) != 0;
                goto LABEL_63;
              }
              v53 = *v35;
              if ( !*v35
                || (HIBYTE(v61) = 0,
                    v59 = 0,
                    v60 = 0,
                    v58 = 0,
                    (v54 = wa_sudoku_read_kip_message(*(_QWORD *)(a1 + 200), v53, (_BYTE *)&v61 + 7, &v60, &v59, &v58)) == 0) )
              {
                v55 = 0;
LABEL_63:
                HIDWORD(v56) |= v55;
                goto LABEL_16;
              }
              if ( v54 < 0 )
                goto LABEL_66;
              if ( HIBYTE(v61) == 2 )
                break;
              if ( HIBYTE(v61) != 20 )
                goto LABEL_66;
              sub_1004B8944(a1 + 184, v58);
              if ( a5 )
              {
                v46 = 4;
                goto LABEL_53;
              }
            }
            v67 = 0;
            memset(v66, 0, sizeof(v66));
            v65 = 0u;
            memset(v64, 0, sizeof(v64));
            memset(v63, 0, sizeof(v63));
            memset(v62, 0, sizeof(v62));
            if ( !(unsigned int)wa_sudoku_parse_server_hello_payload(v60, (__int64)v59, (__int64)&v65)
              || ((_QWORD)v65 == *(_QWORD *)(a1 + 280)
                ? (v47 = *((_QWORD *)&v65 + 1) == *(_QWORD *)(a1 + 288))
                : (v47 = 0),
                  !v47
               || !(unsigned int)wa_sudoku_x25519_shared(a1 + 248, (__int64)v66, (__int64)v64)
               || !(unsigned int)wa_sudoku_derive_session_directional_bases(
                                   *(const char **)(a1 + 8),
                                   v64,
                                   0x20u,
                                   (_OWORD *)(a1 + 280),
                                   (__int64)v63,
                                   (__int64)v62)
               || !(unsigned int)wa_sudoku_record_rekey(
                                   a1 + 16,
                                   v63,
                                   v62,
                                   v48,
                                   v49,
                                   v50,
                                   v51,
                                   v52,
                                   (int)v56,
                                   SHIDWORD(v56),
                                   (__int64)v57)
               || !(unsigned int)wa_sudoku_record_set_method(a1 + 16, *(unsigned __int8 *)(a1 + 308))) )
            {
              sodium_memzero((__int64)v62, 0x20u);
              sodium_memzero((__int64)v63, 0x20u);
              sodium_memzero((__int64)v64, 0x20u);
              sodium_memzero(a1 + 248, 0x20u);
              goto LABEL_66;
            }
            *(_DWORD *)(a1 + 300) = v67;
            v46 = 1;
            *(_BYTE *)(a1 + 312) = 1;
            sodium_memzero((__int64)v62, 0x20u);
            sodium_memzero((__int64)v63, 0x20u);
            sodium_memzero((__int64)v64, 0x20u);
            sodium_memzero(a1 + 248, 0x20u);
            sub_1004B8944(a1 + 184, v58);
            if ( a5 )
LABEL_53:
              *a5 |= v46;
          }
        }
        v45 = HIDWORD(v56);
        if ( *a4 > v40 )
          v45 = 1;
        HIDWORD(v56) = v45;
        if ( a5 )
        {
          if ( *a4 > v40 )
          {
            *a5 |= 2u;
            HIDWORD(v56) = 1;
          }
        }
      }
      sub_1004B8944(a1 + 152, v34);
      return HIDWORD(v56) != 0;
    }
  }
  return result;
}
