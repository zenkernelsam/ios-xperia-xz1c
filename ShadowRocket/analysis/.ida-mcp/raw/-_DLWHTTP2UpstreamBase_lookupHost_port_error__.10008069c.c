// -[DLWHTTP2UpstreamBase lookupHost:port:error:] @ 0x10008069c
// local variable allocation has failed, the output may be wrong!
bool __cdecl -[DLWHTTP2UpstreamBase lookupHost:port:error:](
        DLWHTTP2UpstreamBase *self,
        SEL a2,
        id a3,
        unsigned __int16 a4,
        id *a5)
{
  __int64 v6; // x22
  id v8; // x19
  DLWRuleManager *v9; // x21
  id v10; // x20
  DLWLogger *v11; // x21
  NSNumber *v12; // x25
  id v13; // x21
  DLWSocketAddress *v14; // x21
  DLWServer *v15; // x0
  DLWServer *v16; // x25
  unsigned int v17; // w26
  DLWServer *v18; // x24
  OS_dispatch_queue *v19; // x23
  DLWServer *v20; // x24
  unsigned __int8 v21; // w25
  id v22; // x24
  __int64 v23; // x25
  DLWChainSocket *v24; // x27
  unsigned __int8 v25; // w25
  id v26; // x26
  DLWLogger *v27; // x27
  NSNumber *v28; // x23
  void *v29; // x28
  id v30; // x0
  DLWServer *v31; // x24
  unsigned int v32; // w25
  DLWServer *v33; // x25
  DLWDNSTunnel *v34; // x26
  OS_dispatch_queue *v35; // x23
  _QWORD v37[4]; // [xsp+20h] [xbp-E0h] BYREF
  id v38; // [xsp+40h] [xbp-C0h]
  id v39; // [xsp+48h] [xbp-B8h] BYREF
  __int16 v40; // [xsp+50h] [xbp-B0h]
  id v41; // [xsp+58h] [xbp-A8h] BYREF
  _QWORD v42[4]; // [xsp+60h] [xbp-A0h] BYREF
  id v43; // [xsp+80h] [xbp-80h]
  id v44; // [xsp+88h] [xbp-78h]
  id v45; // [xsp+90h] [xbp-70h] BYREF
  __int16 v46; // [xsp+98h] [xbp-68h]
  id location[2]; // [xsp+A0h] [xbp-60h] BYREF

  v6 = a4;
  v8 = objc_retain(a3);
  v9 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
  v10 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager resolvePtrWithDomain:](v9, "resolvePtrWithDomain:", v8));
  objc_release(v9);
  if ( v10 )
  {
    if ( byte_100804E10 == 1 )
    {
      v11 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v12 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamBase uuid](self, "uuid"));
      -[DLWLogger log:format:](
        v11,
        "log:format:",
        3,
        CFSTR("http2 stream <%@> config resolve host => %@ ptr => %@"),
        v12,
        v8,
        v10);
      objc_release(v12);
      objc_release(v11);
    }
    v13 = objc_retain(v10);
    objc_release(v8);
    v8 = v13;
  }
  v14 = objc_retainAutoreleasedReturnValue(+[DLWSocketAddress addressWithHost:port:](&OBJC_CLASS___DLWSocketAddress, "addressWithHost:port:", v8, v6));
  v15 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamBase server](self, "server"));
  v16 = v15;
  if ( !v14 )
  {
    objc_release(v15);
    if ( v16 )
    {
      v20 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamBase server](self, "server"));
      v21 = -[DLWServer supportsECH](v20, "supportsECH");
      objc_release(v20);
      if ( (v21 & 1) != 0 )
      {
        v22 = 0;
        v23 = 74;
      }
      else
      {
        v31 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamBase server](self, "server"));
        v32 = -[DLWServer supportsRemoteECH](v31, "supportsRemoteECH");
        objc_release(v31);
        if ( v32 )
        {
          v33 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamBase server](self, "server"));
          v22 = objc_retainAutoreleasedReturnValue(-[DLWServer serverECH](v33, "serverECH"));
          objc_release(v33);
        }
        else
        {
          v22 = 0;
        }
        v23 = 10;
      }
    }
    else
    {
      v22 = 0;
      v23 = 4;
    }
    objc_initWeak(location, self);
    v34 = objc_retainAutoreleasedReturnValue(+[DLWDNSTunnel sharedInstance](&OBJC_CLASS___DLWDNSTunnel, "sharedInstance"));
    v35 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamBase queue](self, "queue"));
    v37[0] = _NSConcreteStackBlock;
    v37[1] = 3254779904LL;
    v37[2] = sub_100080CC4;
    v37[3] = &unk_100719C48;
    objc_copyWeak(&v39, location);
    v38 = objc_retain(v8);
    v40 = v6;
    -[DLWDNSTunnel lookup:options:ech:queue:block:](v34, "lookup:options:ech:queue:block:", v38, v23, v22, v35, v37);
    objc_release(v35);
    objc_release(v34);
    objc_release(v38);
    objc_destroyWeak(&v39);
    objc_destroyWeak(location);
    objc_release(v22);
    goto LABEL_23;
  }
  v17 = -[DLWServer supportsRemoteECH](v15, "supportsRemoteECH");
  objc_release(v16);
  if ( v17 )
  {
    objc_initWeak(location, self);
    v18 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamBase server](self, "server"));
    v19 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamBase queue](self, "queue"));
    v42[0] = _NSConcreteStackBlock;
    v42[1] = 3254779904LL;
    v42[2] = sub_100080B80;
    v42[3] = &unk_100718F50;
    objc_copyWeak(&v45, location);
    v43 = objc_retain(v14);
    v44 = objc_retain(v8);
    v46 = v6;
    -[DLWServer prepareRemoteECHWithQueue:block:](v18, "prepareRemoteECHWithQueue:block:", v19, v42);
    objc_release(v19);
    objc_release(v18);
    objc_release(v44);
    objc_release(v43);
    objc_destroyWeak(&v45);
    objc_destroyWeak(location);
LABEL_23:
    v25 = 1;
    goto LABEL_24;
  }
  v24 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamBase socket](self, "socket"));
  v41 = 0;
  v25 = -[DLWChainSocket connectToAddress:withTimeout:error:](
          v24,
          "connectToAddress:withTimeout:error:",
          v14,
          &v41,
          5.0);
  v26 = objc_retain(v41);
  objc_release(v24);
  if ( (v25 & 1) == 0 )
  {
    if ( byte_100804E10 == 1 )
    {
      v27 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v28 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamBase uuid](self, "uuid"));
      v29 = objc_retainAutoreleasedReturnValue(objc_msgSend(v26, "localizedDescription"));
      -[DLWLogger log:format:](
        v27,
        "log:format:",
        0,
        CFSTR("http2 stream <%@> fail to connect to host %@:%hu error => %@"),
        v28,
        v8,
        v6,
        v29);
      objc_release(v29);
      objc_release(v28);
      objc_release(v27);
    }
    if ( a5 )
    {
      v30 = objc_retainAutorelease(v26);
      *a5 = v26;
    }
  }
  objc_release(v26);
LABEL_24:
  objc_release(v14);
  objc_release(v10);
  objc_release(v8);
  return v25;
}
