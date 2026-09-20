// -[DLWHostAddressResolver resolveHost:preferIPv6:timeout:queue:completion:] @ 0x1001de9f8
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWHostAddressResolver resolveHost:preferIPv6:timeout:queue:completion:](
        DLWHostAddressResolver *self,
        SEL a2,
        id a3,
        bool a4,
        double a5,
        id a6,
        id a7)
{
  _BOOL8 v10; // x25
  id v12; // x19
  id v13; // x20
  id v14; // x21
  NSCharacterSet *v15; // x23
  id v16; // x22
  id v17; // x23
  DLWHostAddressResolver *v18; // x0
  id v19; // x2
  id v20; // x3
  id v21; // x4
  id v22; // x5
  NSNumber *v23; // x26
  NSDictionary *v24; // x25
  DLWTunnelControlChannel *v25; // x26
  OS_dispatch_queue *v26; // x28
  id v27; // x0
  OS_dispatch_queue *v28; // x26
  _QWORD v29[5]; // [xsp+0h] [xbp-110h] BYREF
  id v30; // [xsp+28h] [xbp-E8h]
  id v31; // [xsp+30h] [xbp-E0h]
  _QWORD block[5]; // [xsp+38h] [xbp-D8h] BYREF
  id v33; // [xsp+60h] [xbp-B0h]
  id v34; // [xsp+68h] [xbp-A8h]
  id v35; // [xsp+70h] [xbp-A0h]
  bool v36; // [xsp+78h] [xbp-98h]
  _QWORD v37[2]; // [xsp+80h] [xbp-90h] BYREF
  _QWORD v38[2]; // [xsp+90h] [xbp-80h] BYREF

  v10 = a4;
  v12 = objc_retain(a3);
  v13 = objc_retain(a6);
  v14 = objc_retain(a7);
  if ( objc_msgSend(v12, "length") )
  {
    v15 = objc_retainAutoreleasedReturnValue(
            +[NSCharacterSet whitespaceAndNewlineCharacterSet](
              &OBJC_CLASS___NSCharacterSet,
              "whitespaceAndNewlineCharacterSet"));
    v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "stringByTrimmingCharactersInSet:", v15));
    objc_release(v15);
    if ( objc_msgSend(v16, "length") )
    {
      v17 = objc_retainAutoreleasedReturnValue(-[DLWHostAddressResolver literalAddressesForHost:](self, "literalAddressesForHost:", v16));
      if ( !objc_msgSend(v17, "count") )
      {
        if ( (-[DLWNetworkUsageMonitor isRunning]_0() & 1) != 0 )
        {
          v38[0] = v16;
          v37[0] = CFSTR("host");
          v37[1] = CFSTR("preferIPv6");
          v23 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", v10));
          v38[1] = v23;
          v24 = objc_retainAutoreleasedReturnValue(
                  +[NSDictionary dictionaryWithObjects:forKeys:count:](
                    &OBJC_CLASS___NSDictionary,
                    "dictionaryWithObjects:forKeys:count:",
                    v38,
                    v37,
                    2));
          objc_release(v23);
          if ( a5 <= 0.0 )
            a5 = 2.0;
          v25 = objc_retainAutoreleasedReturnValue(-[DLWHostAddressResolver controlChannel](self, "controlChannel"));
          v26 = objc_retainAutoreleasedReturnValue(-[DLWHostAddressResolver queue](self, "queue"));
          v29[0] = _NSConcreteStackBlock;
          v29[1] = 3254779904LL;
          v29[2] = sub_1001DEE1C;
          v29[3] = &unk_10071E000;
          v29[4] = self;
          v31 = objc_retain(v14);
          v30 = objc_retain(v13);
          -[DLWTunnelControlChannel sendAction:payload:timeout:queue:completion:](
            v25,
            "sendAction:payload:timeout:queue:completion:",
            CFSTR("dns.lookup"),
            v24,
            v26,
            v29,
            a5);
          objc_release(v26);
          objc_release(v25);
          objc_release(v30);
          objc_release(v31);
          v27 = v24;
        }
        else
        {
          v28 = objc_retainAutoreleasedReturnValue(-[DLWHostAddressResolver queue](self, "queue"));
          block[0] = _NSConcreteStackBlock;
          block[1] = 3254779904LL;
          block[2] = sub_1001DED9C;
          block[3] = &unk_10071DFD0;
          block[4] = self;
          v33 = objc_retain(v16);
          v36 = v10;
          v35 = objc_retain(v14);
          v34 = objc_retain(v13);
          dispatch_async((dispatch_queue_t)v28, block);
          objc_release(v28);
          objc_release(v34);
          objc_release(v35);
          v27 = v33;
        }
        objc_release(v27);
        goto LABEL_14;
      }
      v18 = self;
      v19 = v14;
      v20 = v13;
      v21 = v17;
      v22 = 0;
    }
    else
    {
      v17 = objc_retainAutoreleasedReturnValue(
              -[DLWHostAddressResolver errorWithCode:description:](
                self,
                "errorWithCode:description:",
                -1,
                CFSTR("Missing host")));
      v18 = self;
      v19 = v14;
      v20 = v13;
      v21 = 0;
      v22 = v17;
    }
    -[DLWHostAddressResolver invokeCompletion:queue:addresses:error:](
      v18,
      "invokeCompletion:queue:addresses:error:",
      v19,
      v20,
      v21,
      v22);
LABEL_14:
    objc_release(v17);
    goto LABEL_15;
  }
  v16 = objc_retainAutoreleasedReturnValue(
          -[DLWHostAddressResolver errorWithCode:description:](
            self,
            "errorWithCode:description:",
            -1,
            CFSTR("Missing host")));
  -[DLWHostAddressResolver invokeCompletion:queue:addresses:error:](
    self,
    "invokeCompletion:queue:addresses:error:",
    v14,
    v13,
    0,
    v16);
LABEL_15:
  objc_release(v16);
  objc_release(v14);
  objc_release(v13);
  objc_release(v12);
}
