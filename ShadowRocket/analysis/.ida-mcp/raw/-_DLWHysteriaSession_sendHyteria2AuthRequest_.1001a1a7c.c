// -[DLWHysteriaSession sendHyteria2AuthRequest] @ 0x1001a1a7c size=0x6e8
bool __cdecl -[DLWHysteriaSession sendHyteria2AuthRequest](DLWHysteriaSession *self, SEL a2)
{
  bool v3; // w20
  NSString *v4; // x21
  const char *v5; // x22
  DLWServer *v6; // x21
  NSString *v7; // x23
  const char *v8; // x24
  size_t v9; // x23
  size_t v10; // x10
  _BYTE *v11; // x11
  id v12; // x21
  __int64 v13; // x0
  NSString *v14; // x0
  __int64 v15; // x0
  unsigned int flags; // w8
  __int64 v17; // x9
  __int64 v18; // x8
  __int64 v19; // x0
  __int64 v20; // x23
  __int64 v21; // x24
  __int64 v22; // x22
  __int64 v23; // x0
  __int64 v24; // x23
  __int64 v25; // x0
  NSString *v26; // x22
  __int64 v28; // x26
  int v29; // w8
  int lastError; // w0
  DLWLogger *v31; // x22
  NSString *v32; // x23
  NSString *v33; // x22
  __int64 v34; // [xsp+20h] [xbp-2A0h] BYREF
  __int64 v35; // [xsp+28h] [xbp-298h]
  NSMutableData **p_address; // [xsp+30h] [xbp-290h]
  __int64 v37; // [xsp+38h] [xbp-288h]
  __int64 *v38; // [xsp+40h] [xbp-280h]
  _QWORD v39[2]; // [xsp+48h] [xbp-278h] BYREF
  int v40; // [xsp+5Ch] [xbp-264h] BYREF
  __int64 v41; // [xsp+60h] [xbp-260h] BYREF
  __int64 v42; // [xsp+68h] [xbp-258h] BYREF
  _QWORD v43[3]; // [xsp+70h] [xbp-250h] BYREF
  __int128 v44; // [xsp+88h] [xbp-238h]
  char v45; // [xsp+98h] [xbp-228h]
  const char *v46; // [xsp+A0h] [xbp-220h]
  const char *v47; // [xsp+A8h] [xbp-218h]
  __int128 v48; // [xsp+B0h] [xbp-210h]
  char v49; // [xsp+C0h] [xbp-200h]
  const char *v50; // [xsp+C8h] [xbp-1F8h]
  const char *v51; // [xsp+D0h] [xbp-1F0h]
  __int128 v52; // [xsp+D8h] [xbp-1E8h]
  char v53; // [xsp+E8h] [xbp-1D8h]
  const char *v54; // [xsp+F0h] [xbp-1D0h]
  const char *v55; // [xsp+F8h] [xbp-1C8h]
  int64x2_t v56; // [xsp+100h] [xbp-1C0h]
  char v57; // [xsp+110h] [xbp-1B0h]
  const char *v58; // [xsp+118h] [xbp-1A8h]
  const char *v59; // [xsp+120h] [xbp-1A0h]
  __int128 v60; // [xsp+128h] [xbp-198h]
  char v61; // [xsp+138h] [xbp-188h]
  const char *v62; // [xsp+140h] [xbp-180h]
  void *v63; // [xsp+148h] [xbp-178h]
  __int64 v64; // [xsp+150h] [xbp-170h]
  void *v65; // [xsp+158h] [xbp-168h]
  char v66; // [xsp+160h] [xbp-160h]
  const char *v67; // [xsp+168h] [xbp-158h]
  const char *v68; // [xsp+170h] [xbp-150h]
  __int64 v69; // [xsp+178h] [xbp-148h]
  size_t v70; // [xsp+180h] [xbp-140h]
  char v71; // [xsp+188h] [xbp-138h]
  const char *v72; // [xsp+190h] [xbp-130h]
  const char *v73; // [xsp+198h] [xbp-128h]
  __int64 v74; // [xsp+1A0h] [xbp-120h]
  size_t v75; // [xsp+1A8h] [xbp-118h]
  char v76; // [xsp+1B0h] [xbp-110h]
  const char *v77; // [xsp+1B8h] [xbp-108h]
  char *v78; // [xsp+1C0h] [xbp-100h]
  __int64 v79; // [xsp+1C8h] [xbp-F8h]
  size_t v80; // [xsp+1D0h] [xbp-F0h]
  char v81; // [xsp+1D8h] [xbp-E8h]
  _BYTE v82[128]; // [xsp+1E0h] [xbp-E0h] BYREF

  if ( !self->pendingDatagram )
  {
    v42 = -1;
    v43[0] = 0;
    v4 = objc_retainAutoreleasedReturnValue(-[DLWHysteriaSession downmbps](self, "downmbps"));
    v5 = -[NSString UTF8String](objc_retainAutorelease(v4), "UTF8String");
    objc_release(v4);
    v6 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
    v7 = objc_retainAutoreleasedReturnValue(-[DLWServer password](v6, "password"));
    v8 = -[NSString UTF8String](objc_retainAutorelease(v7), "UTF8String");
    objc_release(v7);
    objc_release(v6);
    v38 = &v34;
    v9 = arc4random_uniform(0x700u) + 256;
    arc4random_buf((char *)&v34 - ((v9 + 15) & 0x1FFFFFFF0LL), v9);
    if ( (_DWORD)v9 )
    {
      v10 = v9;
      v11 = (char *)&v34 - ((v9 + 15) & 0x1FFFFFFF0LL);
      do
      {
        *v11 = aAbcdefghijklmn_5[(unsigned __int8)(*v11 - 62
                                                        * ((unsigned int)(133 * ((unsigned __int8)*v11 >> 1)) >> 12))];
        ++v11;
        --v10;
      }
      while ( v10 );
    }
    v12 = objc_retainAutoreleasedReturnValue(+[NSURLSession defaultUserAgent](&OBJC_CLASS___NSURLSession, "defaultUserAgent"));
    v43[1] = ":method";
    v43[2] = "POST";
    v44 = xmmword_10055F4B0;
    v45 = 6;
    v46 = ":scheme";
    v47 = "https";
    v48 = xmmword_10055F4A0;
    v49 = 6;
    v50 = ":authority";
    v51 = "hysteria";
    v52 = xmmword_10055FEC0;
    v53 = 6;
    v54 = ":path";
    v55 = "/auth";
    v56 = vdupq_n_s64(5u);
    v57 = 6;
    v58 = "content-length";
    v59 = "0";
    v60 = xmmword_10055FED0;
    v61 = 6;
    v62 = "user-agent";
    v63 = objc_msgSend(objc_retainAutorelease(v12), "UTF8String");
    v64 = 10;
    v65 = objc_msgSend(v12, "length");
    v66 = 2;
    v67 = "hysteria-auth";
    v68 = v8;
    v69 = 13;
    v70 = strlen(v8);
    v71 = 2;
    v72 = "hysteria-cc-rx";
    v73 = v5;
    v74 = 14;
    v75 = strlen(v5);
    v76 = 2;
    v77 = "hysteria-padding";
    v78 = (char *)&v34 - ((v9 + 15) & 0x1FFFFFFF0LL);
    v79 = 16;
    v80 = v9;
    v81 = 2;
    v13 = ngtcp2_conn_open_bidi_stream(self->conn, &v42, 0);
    if ( (_DWORD)v13 )
    {
      v14 = +[NSString stringWithFormat:](
              &OBJC_CLASS___NSString,
              "stringWithFormat:",
              CFSTR("ngtcp2_conn_open_bidi_stream returned error: %s"),
              ngtcp2_strerror(v13));
    }
    else
    {
      v15 = nghttp3_conn_submit_request(self->h3conn);
      if ( !(_DWORD)v15 )
      {
        v35 = 208;
        flags = self->flags;
        v17 = 8;
        if ( (flags & 0x400) == 0 )
          v17 = 16;
        if ( (flags & 0x10) == 0 )
          v17 = 0;
        if ( (flags & 0x40) != 0 )
          v18 = v17 + 13;
        else
          v18 = v17;
        v37 = v18;
        v40 = 0;
        v19 = nghttp3_conn_writev_stream(self->h3conn, &v42, &v40, v82, 8);
        v20 = v19;
        if ( (v19 & 0x8000000000000000LL) == 0 )
        {
          p_address = &self->super.super._address;
          while ( 1 )
          {
            v21 = 2 * (unsigned int)(v40 != 0);
            v22 = ngtcp2_system_timestamp(v19);
            v23 = ngtcp2_conn_writev_stream_versioned(
                    self->conn,
                    0,
                    1,
                    v43,
                    &self->buf[v37],
                    self->mtu,
                    &v41,
                    v21,
                    v42,
                    v82,
                    v20,
                    v22);
            if ( !v23 )
              goto LABEL_37;
            v24 = v23;
            if ( (v41 & 0x8000000000000000LL) == 0 )
            {
              p_address[28] = (NSMutableData *)((char *)p_address[28] + v41);
              v25 = nghttp3_conn_add_write_offset(self->h3conn);
              if ( (_DWORD)v25 )
              {
                v14 = +[NSString stringWithFormat:](
                        &OBJC_CLASS___NSString,
                        "stringWithFormat:",
                        CFSTR("nghttp3_conn_add_write_offset returned error: %s"),
                        nghttp3_strerror(v25));
                goto LABEL_31;
              }
            }
            if ( v24 >= 1 )
              break;
            switch ( v24 )
            {
              case -230LL:
                v42 = -1;
                break;
              case -219LL:
                nghttp3_conn_shutdown_stream_write(self->h3conn, v42);
                break;
              case -208LL:
                nghttp3_conn_block_stream(self->h3conn, v42);
                break;
              default:
                v14 = +[NSString stringWithFormat:](
                        &OBJC_CLASS___NSString,
                        "stringWithFormat:",
                        CFSTR("ngtcp2_conn_writev_stream returned error: %s"),
                        ngtcp2_strerror(v24));
                goto LABEL_31;
            }
            v40 = 0;
            v19 = nghttp3_conn_writev_stream(self->h3conn, &v42, &v40, v82, 8);
            v20 = v19;
            if ( v19 < 0 )
              goto LABEL_29;
          }
          if ( v40 )
            v42 = -1;
          v39[0] = self->buf;
          v39[1] = v24 + v37;
          if ( -[DLWHysteriaSession writeVecs:length:ecn:](self, "writeVecs:length:ecn:", v39, 1, LOBYTE(v43[0])) )
          {
LABEL_37:
            ngtcp2_conn_update_pkt_tx_time(self->conn, v22);
            v28 = v35;
            goto LABEL_38;
          }
          lastError = self->lastError;
          if ( !self->pendingDatagram || lastError != 55 && lastError != 35 )
          {
            v33 = objc_retainAutoreleasedReturnValue(
                    +[NSString stringWithFormat:](
                      &OBJC_CLASS___NSString,
                      "stringWithFormat:",
                      CFSTR("sendmsg returned error: %s"),
                      strerror(lastError)));
            self->lastError = 0;
            -[DLWHysteriaSession closeWithReason:](self, "closeWithReason:", v33);
            objc_release(v33);
            v3 = 0;
            goto LABEL_32;
          }
          v28 = v35;
          if ( byte_100804E10 == 1 )
          {
            v31 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
            v32 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
            -[DLWLogger log:format:](
              v31,
              "log:format:",
              3,
              CFSTR("hysteria session <%@> queue blocked auth datagram => %s"),
              v32,
              strerror(self->lastError));
            objc_release(v32);
            objc_release(v31);
          }
          self->lastError = 0;
LABEL_38:
          -[DLWHysteriaSession updateFlushTimer](self, "updateFlushTimer");
          v29 = *(_DWORD *)((char *)&self->super.super.super.isa + v28);
          if ( (v29 & 0x200) != 0 )
          {
            *(_DWORD *)((char *)&self->super.super.super.isa + v28) = v29 | 1;
            -[DLWMuxWindowSession notifyDidHandshake](self, "notifyDidHandshake");
          }
          v3 = 1;
          goto LABEL_32;
        }
LABEL_29:
        v15 = v20;
      }
      v14 = +[NSString stringWithFormat:](
              &OBJC_CLASS___NSString,
              "stringWithFormat:",
              CFSTR("nghttp3_conn_writev_stream returned error: %s"),
              nghttp3_strerror(v15));
    }
LABEL_31:
    v26 = objc_retainAutoreleasedReturnValue(v14);
    -[DLWHysteriaSession closeWithReason:](self, "closeWithReason:", v26);
    objc_release(v26);
    v3 = 0;
LABEL_32:
    objc_release(v12);
    return v3;
  }
  self->flags |= 0x400000u;
  -[DLWHysteriaSession updateFlushTimer](self, "updateFlushTimer");
  return 1;
}