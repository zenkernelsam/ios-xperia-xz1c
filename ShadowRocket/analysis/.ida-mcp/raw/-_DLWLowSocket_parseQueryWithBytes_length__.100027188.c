// -[DLWLowSocket parseQueryWithBytes:length:] @ 0x100027188 size=0x328
void __cdecl -[DLWLowSocket parseQueryWithBytes:length:](DLWLowSocket *self, SEL a2, char *a3, unsigned __int64 a4)
{
  DLWLogger *v5; // x19
  res_9_ns_rr *v6; // x2
  NSString *v7; // x22
  __CFString *v8; // x21
  int *v9; // x0
  __int64 type; // x22
  int v11; // w24
  int v12; // w23
  NSString *v13; // x23
  DLWLogger *v14; // x22
  NSString *v15; // x0
  NSString *v16; // x20
  const __CFString *v17; // x8
  res_9_ns_msg v18; // [xsp+20h] [xbp-540h] BYREF
  res_9_ns_msg v19; // [xsp+70h] [xbp-4F0h] BYREF
  char v20[16]; // [xsp+C0h] [xbp-4A0h] BYREF
  _WORD v21[15]; // [xsp+D0h] [xbp-490h] BYREF
  res_9_ns_rr v22; // [xsp+F0h] [xbp-470h] BYREF

  *(_OWORD *)v20 = 0u;
  memset(v21, 0, sizeof(v21));
  if ( (sub_1000A2840(a3, a4, &v19) & 0x80000000) != 0 )
  {
    if ( byte_100804E10 != 1 )
    {
      v8 = &stru_100735290;
      goto LABEL_31;
    }
    v5 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v9 = __error();
    -[DLWLogger log:format:](
      v5,
      "log:format:",
      0,
      CFSTR("lwip dns receive data ns_initparse error => %s"),
      strerror(*v9));
LABEL_10:
    v8 = &stru_100735290;
    goto LABEL_30;
  }
  v5 = objc_retainAutoreleasedReturnValue(
         +[DLWDNSQuery queryWithDelegate:queryId:resolve:](
           &OBJC_CLASS___DLWDNSQuery,
           "queryWithDelegate:queryId:resolve:",
           self,
           v19._id,
           1));
  if ( !v5 )
    goto LABEL_10;
  v18 = v19;
  if ( -[DLWLowSocket parseRecord:record:section:](self, "parseRecord:record:section:", &v18, &v22, 0) )
  {
    if ( v22.name[0] )
      v6 = &v22;
    else
      v6 = (res_9_ns_rr *)".";
    v7 = objc_retainAutoreleasedReturnValue(+[NSString stringWithUTF8String:](&OBJC_CLASS___NSString, "stringWithUTF8String:", v6));
    v8 = objc_retainAutoreleasedReturnValue(-[NSString lowercaseString](v7, "lowercaseString"));
    objc_release(v7);
  }
  else
  {
    v8 = &stru_100735290;
  }
  type = v22.type;
  v11 = v19._counts[1];
  if ( !v19._counts[1] )
  {
LABEL_24:
    v13 = 0;
    goto LABEL_25;
  }
  v12 = 0;
  while ( 1 )
  {
    if ( res_9_ns_parserr(&v19, ns_s_an, v12, &v22) || (_DWORD)type != v22.type )
      goto LABEL_23;
    if ( (_DWORD)type == 28 )
      break;
    if ( (_DWORD)type == 1 && inet_ntop(2, v22.rdata, v20, 0x2Eu) && *(_QWORD *)v20 != 0x302E302E302E30LL )
      goto LABEL_33;
LABEL_23:
    if ( v11 == ++v12 )
      goto LABEL_24;
  }
  if ( !inet_ntop(30, v22.rdata, v20, 0x2Eu) || !(*(unsigned __int16 *)v20 ^ 0x3A3A | (unsigned __int8)v20[2]) )
    goto LABEL_23;
LABEL_33:
  v13 = objc_retainAutoreleasedReturnValue(+[NSString stringWithUTF8String:](&OBJC_CLASS___NSString, "stringWithUTF8String:", v20));
LABEL_25:
  -[DLWLogger processWithIp:type:state:](v5, "processWithIp:type:state:", v13, type, 16);
  if ( byte_100804E10 == 1 )
  {
    v14 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v15 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket uuid](self, "uuid"));
    v16 = v15;
    v17 = CFSTR("<empty>");
    if ( v13 )
      v17 = (const __CFString *)v13;
    -[DLWLogger log:format:](v14, "log:format:", 3, CFSTR("lwip <%@> lookup result %@ => %@"), v15, v8, v17);
    objc_release(v16);
    objc_release(v14);
  }
  objc_release(v13);
LABEL_30:
  objc_release(v5);
LABEL_31:
  objc_release(v8);
}