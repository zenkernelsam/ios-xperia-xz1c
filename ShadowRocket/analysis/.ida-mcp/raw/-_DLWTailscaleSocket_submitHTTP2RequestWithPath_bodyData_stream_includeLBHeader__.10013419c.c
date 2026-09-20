// -[DLWTailscaleSocket submitHTTP2RequestWithPath:bodyData:stream:includeLBHeader:] @ 0x10013419c
void __cdecl -[DLWTailscaleSocket submitHTTP2RequestWithPath:bodyData:stream:includeLBHeader:](
        DLWTailscaleSocket *self,
        SEL a2,
        const char *a3,
        id a4,
        $B749BFEE43C7FDF5DE44FCEFD44C3428 *a5,
        bool a6)
{
  _BOOL4 v6; // w22
  id v11; // x19
  id v12; // x0
  id var3; // x8
  unsigned __int8 *registerOldNodePublic; // x24
  const __CFString *v15; // x2
  const char *v16; // x25
  size_t v17; // x0
  __int64 v18; // x25
  const char *v19; // x26
  id v20; // x23
  __int64 v21; // x0
  __int64 v22; // x22
  DLWLogger *v23; // x21
  _QWORD v24[2]; // [xsp+10h] [xbp-2C0h] BYREF
  _QWORD v25[2]; // [xsp+20h] [xbp-2B0h] BYREF
  __int128 v26; // [xsp+30h] [xbp-2A0h]
  char v27; // [xsp+40h] [xbp-290h]
  const char *v28; // [xsp+48h] [xbp-288h]
  const char *v29; // [xsp+50h] [xbp-280h]
  __int64 v30; // [xsp+58h] [xbp-278h]
  size_t v31; // [xsp+60h] [xbp-270h]
  char v32; // [xsp+68h] [xbp-268h]
  const char *v33; // [xsp+70h] [xbp-260h]
  const char *v34; // [xsp+78h] [xbp-258h]
  __int64 v35; // [xsp+80h] [xbp-250h]
  size_t v36; // [xsp+88h] [xbp-248h]
  char v37; // [xsp+90h] [xbp-240h]
  const char *v38; // [xsp+98h] [xbp-238h]
  const char *v39; // [xsp+A0h] [xbp-230h]
  __int64 v40; // [xsp+A8h] [xbp-228h]
  size_t v41; // [xsp+B0h] [xbp-220h]
  char v42; // [xsp+B8h] [xbp-218h]
  const char *v43; // [xsp+C0h] [xbp-210h]
  const char *v44; // [xsp+C8h] [xbp-208h]
  __int128 v45; // [xsp+D0h] [xbp-200h]
  char v46; // [xsp+E0h] [xbp-1F0h]
  const char *v47; // [xsp+E8h] [xbp-1E8h]
  char *v48; // [xsp+F0h] [xbp-1E0h]
  __int64 v49; // [xsp+F8h] [xbp-1D8h]
  size_t v50; // [xsp+100h] [xbp-1D0h]
  char v51; // [xsp+108h] [xbp-1C8h]
  const char *v52; // [xsp+110h] [xbp-1C0h]
  const char *v53; // [xsp+118h] [xbp-1B8h]
  __int64 v54; // [xsp+120h] [xbp-1B0h]
  size_t v55; // [xsp+128h] [xbp-1A8h]
  char v56; // [xsp+130h] [xbp-1A0h]
  const char *v57; // [xsp+138h] [xbp-198h]
  char *v58; // [xsp+140h] [xbp-190h]
  __int64 v59; // [xsp+148h] [xbp-188h]
  size_t v60; // [xsp+150h] [xbp-180h]
  char v61; // [xsp+158h] [xbp-178h]
  const char *v62; // [xsp+160h] [xbp-170h]
  char *v63; // [xsp+168h] [xbp-168h]
  __int64 v64; // [xsp+170h] [xbp-160h]
  size_t v65; // [xsp+178h] [xbp-158h]
  char v66; // [xsp+180h] [xbp-150h]
  char v67[80]; // [xsp+1B0h] [xbp-120h] BYREF
  char __s[80]; // [xsp+200h] [xbp-D0h] BYREF
  char __str[32]; // [xsp+250h] [xbp-80h] BYREF

  v6 = a6;
  v11 = objc_retain(a4);
  if ( !v11 || !a5 || !self->_h2Session )
  {
    v15 = CFSTR("missing HTTP/2 request state");
LABEL_17:
    -[DLWTailscaleSocket closeWithReason:](self, "closeWithReason:", v15);
    goto LABEL_25;
  }
  objc_storeStrong(&a5->var5, a4);
  v12 = objc_retainAutoreleasedReturnValue(+[NSMutableData data](&OBJC_CLASS___NSMutableData, "data"));
  var3 = a5->var3;
  a5->var3 = v12;
  objc_release(var3);
  a5->var2 = 0;
  a5->var4.var0 = (char *)objc_msgSend(objc_retainAutorelease(v11), "bytes");
  a5->var4.var1 = (unsigned __int64)objc_msgSend(v11, "length");
  a5->var4.var2 = 0;
  snprintf(__str, 0x20u, "%zu", (size_t)objc_msgSend(v11, "length"));
  if ( &self->_registerStream == ($FB1C33A469099E9AE01B2F32C6F0CC33 *)a5 && self->_nodeKeyRotationPending )
    registerOldNodePublic = self->_registerOldNodePublic;
  else
    registerOldNodePublic = 0;
  if ( !control_format_key((int)__s, 80, "nodekey") )
  {
    v15 = CFSTR("node key formatting failed");
    goto LABEL_17;
  }
  if ( registerOldNodePublic && !control_format_key((int)v67, 80, "nodekey") )
  {
    v15 = CFSTR("old node key formatting failed");
    goto LABEL_17;
  }
  v25[0] = ":method";
  v25[1] = "POST";
  v26 = xmmword_10055F4B0;
  v27 = 0;
  v16 = -[NSString UTF8String](self->_controlScheme, "UTF8String");
  v17 = strlen(v16);
  v28 = ":scheme";
  v29 = v16;
  v18 = 7;
  v30 = 7;
  v31 = v17;
  v32 = 0;
  v19 = -[NSString UTF8String](self->_controlAuthority, "UTF8String");
  v33 = ":authority";
  v34 = v19;
  v35 = 10;
  v36 = strlen(v19);
  v37 = 0;
  v38 = ":path";
  v39 = a3;
  v40 = 5;
  v41 = strlen(a3);
  v42 = 0;
  v43 = "content-type";
  v44 = "application/json";
  v45 = xmmword_10055F830;
  v46 = 0;
  v47 = "content-length";
  v48 = __str;
  v49 = 14;
  v50 = strlen(__str);
  v51 = 0;
  v20 = objc_retainAutoreleasedReturnValue(+[NSURLSession defaultUserAgent](&OBJC_CLASS___NSURLSession, "defaultUserAgent"));
  v52 = "user-agent";
  v53 = (const char *)objc_msgSend(objc_retainAutorelease(v20), "UTF8String");
  v54 = 10;
  v55 = strlen(v53);
  v56 = 0;
  if ( v6 )
  {
    v57 = "ts-lb";
    v58 = __s;
    v59 = 5;
    v60 = strlen(__s);
    v61 = 0;
    if ( registerOldNodePublic )
    {
      v62 = "ts-lb";
      v63 = v67;
      v64 = 5;
      v65 = strlen(v67);
      v18 = 9;
      v66 = 0;
    }
    else
    {
      v18 = 8;
    }
  }
  v24[0] = &a5->var4;
  v24[1] = sub_1001345A4;
  v21 = nghttp2_submit_request2(self->_h2Session, 0, v25, v18, v24, a5);
  v22 = v21;
  if ( (v21 & 0x80000000) != 0 )
  {
    if ( byte_100804E10 == 1 )
    {
      v23 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](
        v23,
        "log:format:",
        0,
        CFSTR("tailscale: nghttp2_submit_request2 failed: %s"),
        nghttp2_strerror(v22));
      objc_release(v23);
    }
    -[DLWTailscaleSocket closeWithReason:](self, "closeWithReason:", CFSTR("HTTP/2 request submit failed"));
  }
  else
  {
    a5->var1 = v21;
    -[DLWTailscaleSocket flushHTTP2Outbound](self, "flushHTTP2Outbound");
  }
  objc_release(v20);
LABEL_25:
  objc_release(v11);
}
