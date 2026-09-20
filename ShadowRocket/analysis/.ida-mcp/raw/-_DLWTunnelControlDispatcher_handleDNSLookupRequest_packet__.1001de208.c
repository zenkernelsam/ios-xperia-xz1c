// -[DLWTunnelControlDispatcher handleDNSLookupRequest:packet:] @ 0x1001de208 size=0x240
void __cdecl -[DLWTunnelControlDispatcher handleDNSLookupRequest:packet:](
        DLWTunnelControlDispatcher *self,
        SEL a2,
        id a3,
        id a4)
{
  id v6; // x19
  id v7; // x20
  id v8; // x21
  void *v9; // x24
  __int64 v10; // x0
  void *v11; // x22
  void *v12; // x24
  unsigned int v13; // w25
  __int64 v14; // x24
  DLWDNSTunnel *v15; // x23
  __int64 v16; // x1
  id v17; // x25
  _QWORD v18[4]; // [xsp+8h] [xbp-88h] BYREF
  id v19; // [xsp+28h] [xbp-68h]
  id v20; // [xsp+30h] [xbp-60h]
  id v21; // [xsp+38h] [xbp-58h]
  id v22; // [xsp+40h] [xbp-50h] BYREF
  id location; // [xsp+48h] [xbp-48h] BYREF

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  v8 = objc_retainAutoreleasedReturnValue(
         +[DLWTunnelControlMessage payloadFromMessage:](
           &OBJC_CLASS___DLWTunnelControlMessage,
           "payloadFromMessage:",
           v6));
  v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "objectForKeyedSubscript:", CFSTR("host")));
  v10 = objc_opt_class(&OBJC_CLASS___NSString);
  if ( (objc_opt_isKindOfClass(v9, v10) & 1) != 0 )
    v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "objectForKeyedSubscript:", CFSTR("host")));
  else
    v11 = 0;
  objc_release(v9);
  if ( objc_msgSend(v11, "length") )
  {
    v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "objectForKeyedSubscript:", CFSTR("preferIPv6")));
    v13 = (unsigned int)objc_msgSend(v12, "boolValue");
    objc_release(v12);
    if ( v13 )
      v14 = 6;
    else
      v14 = 4;
    objc_initWeak(&location, self);
    v15 = objc_retainAutoreleasedReturnValue(+[DLWDNSTunnel sharedInstance](&OBJC_CLASS___DLWDNSTunnel, "sharedInstance"));
    v17 = objc_retainAutoreleasedReturnValue((id)sub_100185E1C(v15, v16));
    v18[0] = _NSConcreteStackBlock;
    v18[1] = 3254779904LL;
    v18[2] = sub_1001DE46C;
    v18[3] = &unk_10071DF80;
    objc_copyWeak(&v22, &location);
    v19 = objc_retain(v6);
    v20 = objc_retain(v7);
    v21 = objc_retain(v11);
    -[DLWDNSTunnel lookup:options:queue:block:](v15, "lookup:options:queue:block:", v21, v14, v17, v18);
    objc_release(v17);
    objc_release(v15);
    objc_release(v21);
    objc_release(v20);
    objc_release(v19);
    objc_destroyWeak(&v22);
    objc_destroyWeak(&location);
  }
  else
  {
    -[DLWTunnelControlDispatcher writeResponsePayload:error:request:packet:](
      self,
      "writeResponsePayload:error:request:packet:",
      0,
      CFSTR("missing host"),
      v6,
      v7);
  }
  objc_release(v11);
  objc_release(v8);
  objc_release(v7);
  objc_release(v6);
}