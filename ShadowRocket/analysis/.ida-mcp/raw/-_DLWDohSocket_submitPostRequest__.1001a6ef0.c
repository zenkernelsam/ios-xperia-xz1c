// -[DLWDohSocket submitPostRequest:] @ 0x1001a6ef0 size=0x374
bool __cdecl -[DLWDohSocket submitPostRequest:](DLWDohSocket *self, SEL a2, id a3)
{
  id v4; // x20
  __int64 v5; // x27
  DLWDNSServer *v6; // x22
  id v7; // x23
  const char *v8; // x21
  DLWDNSServer *v9; // x23
  id v10; // x24
  const char *v11; // x22
  DLWDNSServer *v12; // x23
  id v13; // x24
  const char *v14; // x25
  doh_request *v15; // x21
  __CFData *v16; // x20
  doh_request *head; // x8
  doh_request *var1; // x8
  doh_request *v19; // x8
  unsigned int v20; // w0
  signed int v21; // w22
  doh_request *v22; // x9
  doh_request *v23; // x8
  doh_request *var0; // x10
  char v26[8]; // [xsp+8h] [xbp-188h] BYREF
  __int64 (__fastcall *v27)(); // [xsp+10h] [xbp-180h]
  _QWORD v28[2]; // [xsp+18h] [xbp-178h] BYREF
  __int128 v29; // [xsp+28h] [xbp-168h]
  char v30; // [xsp+38h] [xbp-158h]
  const char *v31; // [xsp+40h] [xbp-150h]
  const char *v32; // [xsp+48h] [xbp-148h]
  __int64 v33; // [xsp+50h] [xbp-140h]
  size_t v34; // [xsp+58h] [xbp-138h]
  char v35; // [xsp+60h] [xbp-130h]
  const char *v36; // [xsp+68h] [xbp-128h]
  const char *v37; // [xsp+70h] [xbp-120h]
  __int64 v38; // [xsp+78h] [xbp-118h]
  size_t v39; // [xsp+80h] [xbp-110h]
  char v40; // [xsp+88h] [xbp-108h]
  const char *v41; // [xsp+90h] [xbp-100h]
  const char *v42; // [xsp+98h] [xbp-F8h]
  __int64 v43; // [xsp+A0h] [xbp-F0h]
  size_t v44; // [xsp+A8h] [xbp-E8h]
  char v45; // [xsp+B0h] [xbp-E0h]
  const char *v46; // [xsp+B8h] [xbp-D8h]
  const char *v47; // [xsp+C0h] [xbp-D0h]
  __int128 v48; // [xsp+C8h] [xbp-C8h]
  char v49; // [xsp+D8h] [xbp-B8h]
  const char *v50; // [xsp+E0h] [xbp-B0h]
  const char *v51; // [xsp+E8h] [xbp-A8h]
  __int128 v52; // [xsp+F0h] [xbp-A0h]
  char v53; // [xsp+100h] [xbp-90h]
  const char *v54; // [xsp+108h] [xbp-88h]
  char *v55; // [xsp+110h] [xbp-80h]
  __int64 v56; // [xsp+118h] [xbp-78h]
  __int64 v57; // [xsp+120h] [xbp-70h]
  char v58; // [xsp+128h] [xbp-68h]
  char __str[8]; // [xsp+130h] [xbp-60h] BYREF

  v4 = objc_retain(a3);
  v5 = snprintf(__str, 8u, "%zd", (size_t)objc_msgSend(v4, "length"));
  v6 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
  v7 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer authority](v6, "authority"));
  v8 = (const char *)objc_msgSend(objc_retainAutorelease(v7), "UTF8String");
  objc_release(v7);
  objc_release(v6);
  v9 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
  v10 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer path](v9, "path"));
  v11 = (const char *)objc_msgSend(objc_retainAutorelease(v10), "UTF8String");
  objc_release(v10);
  objc_release(v9);
  v12 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
  v13 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer scheme](v12, "scheme"));
  v14 = (const char *)objc_msgSend(objc_retainAutorelease(v13), "UTF8String");
  objc_release(v13);
  objc_release(v12);
  v28[0] = ":method";
  v28[1] = "POST";
  v29 = xmmword_10055F4B0;
  v30 = 6;
  v31 = ":scheme";
  v32 = v14;
  v33 = 7;
  v34 = strlen(v14);
  v35 = 2;
  v36 = ":authority";
  v37 = v8;
  v38 = 10;
  v39 = strlen(v8);
  v40 = 2;
  v41 = ":path";
  v42 = v11;
  v43 = 5;
  v44 = strlen(v11);
  v45 = 2;
  v46 = "accept";
  v47 = "application/dns-message";
  v48 = xmmword_10055FF00;
  v49 = 6;
  v50 = "content-type";
  v51 = "application/dns-message";
  v52 = xmmword_10055FF10;
  v53 = 6;
  v54 = "content-length";
  v55 = __str;
  v56 = 14;
  v57 = v5;
  v58 = 2;
  v27 = sub_1001A7264;
  v15 = (doh_request *)calloc(1u, 0x38u);
  objc_msgSend(v4, "getBytes:length:", &v15->var7, 2);
  v15->var9 = 1;
  v16 = (__CFData *)objc_retain(v4);
  v15->var2 = v16;
  head = self->head;
  if ( head )
  {
    var1 = head->var1;
    v15->var1 = var1;
    var1->var0 = v15;
    v19 = self->head;
  }
  else
  {
    self->head = v15;
    v19 = v15;
  }
  v19->var1 = v15;
  v15->var0 = 0;
  v20 = nghttp2_submit_request(self->session, 0, v28, 7, v26, v15);
  v21 = v20;
  if ( (v20 & 0x80000000) != 0 )
  {
    v22 = self->head;
    if ( !v22 )
      sub_100521C28();
    v23 = v15->var1;
    if ( !v23 )
      sub_100521C00();
    if ( v23 == v15 )
    {
      self->head = 0;
    }
    else
    {
      var0 = v15->var0;
      if ( v15 == v22 )
      {
        var0->var1 = v23;
        self->head = var0;
      }
      else
      {
        v23->var0 = var0;
        if ( var0 )
          var0->var1 = v23;
        else
          self->head->var1 = v23;
      }
    }
    sub_1001A5F0C(v15);
  }
  else
  {
    v15->var5 = v20;
    nghttp2_session_send(self->session);
  }
  objc_release(v16);
  return v21 >= 0;
}