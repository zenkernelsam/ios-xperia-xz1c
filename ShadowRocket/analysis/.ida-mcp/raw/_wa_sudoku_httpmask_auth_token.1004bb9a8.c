// _wa_sudoku_httpmask_auth_token @ 0x1004bb9a8
__int64 __fastcall wa_sudoku_httpmask_auth_token(
        const char *a1,
        int a2,
        __int64 a3,
        __int64 a4,
        unsigned __int64 a5,
        __int64 a6,
        __int64 a7,
        __int64 a8,
        __int64 a9,
        int a10,
        __int16 a11,
        char a12,
        char a13,
        __int128 a14,
        __int128 a15,
        __int128 a16,
        __int128 a17,
        __int64 a18,
        __int64 a19,
        __int64 a20,
        const char *a21,
        unsigned __int64 a22,
        __int128 a23,
        unsigned __int64 a24,
        __int128 a25,
        __int128 a26,
        __int128 a27,
        __int128 a28)
{
  char v32; // w9
  const char *v33; // x21
  __int64 v34; // x24
  __int64 v35; // x23
  size_t v36; // x0
  size_t v37; // x0
  size_t v38; // x0
  __int64 v39; // x22
  size_t v40; // x0
  const char *v41; // x21
  char v42; // w8
  int v43; // t1
  char v44; // w10
  char v46; // [xsp+Fh] [xbp-111h] BYREF
  size_t dataLength[2]; // [xsp+10h] [xbp-110h] BYREF
  __int128 v48; // [xsp+20h] [xbp-100h]
  CC_LONG len[4]; // [xsp+30h] [xbp-F0h] BYREF
  __int128 data; // [xsp+40h] [xbp-E0h]
  __int64 v51; // [xsp+50h] [xbp-D0h] BYREF
  __int64 v52; // [xsp+58h] [xbp-C8h] BYREF
  __int64 v53; // [xsp+60h] [xbp-C0h] BYREF
  const char *v54; // [xsp+68h] [xbp-B8h] BYREF
  unsigned __int64 v55; // [xsp+70h] [xbp-B0h] BYREF
  __int128 v56; // [xsp+78h] [xbp-A8h]
  unsigned __int64 v57; // [xsp+88h] [xbp-98h] BYREF
  _OWORD macOut[2]; // [xsp+90h] [xbp-90h] BYREF
  _OWORD md[2]; // [xsp+B0h] [xbp-70h] BYREF

  if ( a2 <= 1 )
  {
    if ( !a2 )
    {
      v32 = 0;
      v33 = "legacy";
      goto LABEL_13;
    }
    if ( a2 == 1 )
    {
      v32 = 0;
      v33 = "ws";
      goto LABEL_13;
    }
LABEL_12:
    v33 = 0;
    v32 = 1;
    goto LABEL_13;
  }
  if ( a2 == 2 )
  {
    v32 = 0;
    v33 = "stream";
    goto LABEL_13;
  }
  if ( a2 == 3 )
  {
    v32 = 0;
    v33 = "poll";
    goto LABEL_13;
  }
  if ( a2 != 4 )
    goto LABEL_12;
  v32 = 0;
  v33 = "auto";
LABEL_13:
  *(_OWORD *)len = 0u;
  data = 0u;
  *(_OWORD *)dataLength = 0u;
  v48 = 0u;
  memset(md, 0, sizeof(md));
  memset(macOut, 0, sizeof(macOut));
  v46 = 0;
  v34 = 0;
  if ( a1 )
  {
    if ( !*a1 )
      v32 = 1;
    if ( (unsigned int)(a2 - 4) >= 0xFFFFFFFD && a6 && (v32 & 1) == 0 )
    {
      sub_1004BAD74(a3, &v54, &v52);
      sub_1004BAD74(a4, &v53, &v51);
      v35 = v52;
      if ( !v52 )
      {
        v54 = "GET";
        v35 = 3;
      }
      v36 = strlen(a1);
      if ( (unsigned int)sudoku_buf_alloc(len, v36 + 24) )
      {
        if ( sudoku_buf_cat(len, "sudoku-httpmask-auth-v1:", 24) )
        {
          v37 = strlen(a1);
          if ( sudoku_buf_cat(len, a1, v37) )
          {
            CC_SHA256((const void *)data, len[0], (unsigned __int8 *)md);
            v38 = strlen(v33);
            v39 = v51;
            if ( (unsigned int)sudoku_buf_alloc(dataLength, v38 + v35 + v51 + 11) )
            {
              v40 = strlen(v33);
              if ( sudoku_buf_cat(dataLength, v33, v40) )
              {
                if ( sudoku_buf_cat(dataLength, &v46, 1) )
                {
                  v41 = v54;
                  while ( 1 )
                  {
                    v43 = *(unsigned __int8 *)v41++;
                    v42 = v43;
                    v44 = v43 - 32;
                    if ( (unsigned int)(v43 - 97) < 0x1A )
                      v42 = v44;
                    LOBYTE(v55) = v42;
                    if ( !sudoku_buf_cat(dataLength, &v55, 1) )
                      break;
                    if ( !--v35 )
                    {
                      v57 = bswap64(a5);
                      if ( sudoku_buf_cat(dataLength, &v46, 1)
                        && (!v39 || sudoku_buf_cat(dataLength, v53, v39))
                        && sudoku_buf_cat(dataLength, &v46, 1)
                        && sudoku_buf_cat(dataLength, &v57, 8) )
                      {
                        CCHmac(2u, md, 0x20u, (const void *)v48, dataLength[0], macOut);
                        v55 = v57;
                        v56 = macOut[0];
                        v34 = sub_1004BB5AC(
                                &v55,
                                24,
                                "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_",
                                0,
                                a6);
                        goto LABEL_39;
                      }
                      break;
                    }
                  }
                }
              }
            }
          }
        }
      }
      v34 = 0;
LABEL_39:
      sub_1004B8158(dataLength);
      sub_1004B8158(len);
      sodium_memzero((__int64)&v55, 0x18u);
      sodium_memzero((__int64)macOut, 0x20u);
      sodium_memzero((__int64)md, 0x20u);
    }
  }
  return v34;
}
