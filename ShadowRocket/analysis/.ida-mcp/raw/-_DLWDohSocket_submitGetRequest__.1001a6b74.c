// -[DLWDohSocket submitGetRequest:] @ 0x1001a6b74 size=0x37c
bool __cdecl -[DLWDohSocket submitGetRequest:](DLWDohSocket *self, SEL a2, id a3)
{
  id v4; // x19
  DLWDNSServer *v5; // x21
  id v6; // x23
  const char *v7; // x22
  DLWDNSServer *v8; // x21
  id v9; // x24
  const char *v10; // x23
  DLWDNSServer *v11; // x24
  id v12; // x25
  void *v13; // x26
  NSString *v14; // x21
  const char *v15; // x24
  doh_request *v16; // x0
  doh_request *v17; // x22
  doh_request *head; // x8
  doh_request *var1; // x8
  doh_request *v20; // x8
  unsigned int v21; // w0
  signed int v22; // w23
  doh_request *v23; // x9
  doh_request *v24; // x8
  doh_request *var0; // x10
  unsigned __int16 v27; // [xsp+1Eh] [xbp-152h] BYREF
  _QWORD v28[2]; // [xsp+20h] [xbp-150h] BYREF
  __int128 v29; // [xsp+30h] [xbp-140h]
  char v30; // [xsp+40h] [xbp-130h]
  const char *v31; // [xsp+48h] [xbp-128h]
  const char *v32; // [xsp+50h] [xbp-120h]
  __int64 v33; // [xsp+58h] [xbp-118h]
  size_t v34; // [xsp+60h] [xbp-110h]
  char v35; // [xsp+68h] [xbp-108h]
  const char *v36; // [xsp+70h] [xbp-100h]
  const char *v37; // [xsp+78h] [xbp-F8h]
  __int64 v38; // [xsp+80h] [xbp-F0h]
  size_t v39; // [xsp+88h] [xbp-E8h]
  char v40; // [xsp+90h] [xbp-E0h]
  const char *v41; // [xsp+98h] [xbp-D8h]
  const char *v42; // [xsp+A0h] [xbp-D0h]
  __int64 v43; // [xsp+A8h] [xbp-C8h]
  size_t v44; // [xsp+B0h] [xbp-C0h]
  char v45; // [xsp+B8h] [xbp-B8h]
  const char *v46; // [xsp+C0h] [xbp-B0h]
  const char *v47; // [xsp+C8h] [xbp-A8h]
  __int128 v48; // [xsp+D0h] [xbp-A0h]
  char v49; // [xsp+E0h] [xbp-90h]
  const char *v50; // [xsp+E8h] [xbp-88h]
  const char *v51; // [xsp+F0h] [xbp-80h]
  __int128 v52; // [xsp+F8h] [xbp-78h]
  char v53; // [xsp+108h] [xbp-68h]

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
  v6 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer authority](v5, "authority"));
  v7 = (const char *)objc_msgSend(objc_retainAutorelease(v6), "UTF8String");
  objc_release(v6);
  objc_release(v5);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
  v9 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer scheme](v8, "scheme"));
  v10 = (const char *)objc_msgSend(objc_retainAutorelease(v9), "UTF8String");
  objc_release(v9);
  objc_release(v8);
  v27 = 0;
  objc_msgSend(v4, "getBytes:length:", &v27, 2);
  v11 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
  v12 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer path](v11, "path"));
  v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "base64UrlEncodedString"));
  v14 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("%@?dns=%@"), v12, v13));
  objc_release(v13);
  objc_release(v12);
  objc_release(v11);
  v15 = -[NSString UTF8String](objc_retainAutorelease(v14), "UTF8String");
  v28[0] = ":method";
  v28[1] = "GET";
  v29 = xmmword_10055F490;
  v30 = 6;
  v31 = ":scheme";
  v32 = v10;
  v33 = 7;
  v34 = strlen(v10);
  v35 = 2;
  v36 = ":authority";
  v37 = v7;
  v38 = 10;
  v39 = strlen(v7);
  v40 = 2;
  v41 = ":path";
  v42 = v15;
  v43 = 5;
  v44 = strlen(v15);
  v45 = 2;
  v46 = "accept";
  v47 = "application/dns-message";
  v48 = xmmword_10055FF00;
  v49 = 6;
  v50 = "content-type";
  v51 = "application/dns-message";
  v52 = xmmword_10055FF10;
  v53 = 6;
  v16 = (doh_request *)calloc(1u, 0x38u);
  v17 = v16;
  v16->var9 = 1;
  v16->var7 = v27;
  head = self->head;
  if ( head )
  {
    var1 = head->var1;
    v16->var1 = var1;
    var1->var0 = v16;
    v20 = self->head;
  }
  else
  {
    self->head = v16;
    v20 = v16;
  }
  v20->var1 = v16;
  v16->var0 = 0;
  v21 = nghttp2_submit_request(self->session, 0, v28, 6, 0, v16);
  v22 = v21;
  if ( (v21 & 0x80000000) != 0 )
  {
    v23 = self->head;
    if ( !v23 )
      sub_100521BD8();
    v24 = v17->var1;
    if ( !v24 )
      sub_100521BB0();
    if ( v24 == v17 )
    {
      self->head = 0;
    }
    else
    {
      var0 = v17->var0;
      if ( v17 == v23 )
      {
        var0->var1 = v24;
        self->head = var0;
      }
      else
      {
        v24->var0 = var0;
        if ( var0 )
          var0->var1 = v24;
        else
          self->head->var1 = v24;
      }
    }
    sub_1001A5F0C(v17);
  }
  else
  {
    v17->var5 = v21;
    nghttp2_session_send(self->session);
  }
  objc_release(v14);
  objc_release(v4);
  return v22 >= 0;
}