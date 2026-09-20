// -[DLWURLProtocol startLoading] @ 0x1000c9268
void __cdecl -[DLWURLProtocol startLoading](DLWURLProtocol *self, SEL a2)
{
  void *v3; // x21
  void *v4; // x23
  NSNumber *v5; // x22
  void *v6; // x22
  id v7; // x21
  void *v8; // x23
  void *v9; // x24
  void *v10; // x22
  void *v11; // x24
  void *v12; // x25
  void *v13; // x26
  void *v14; // x27
  void *v15; // x28
  void *v16; // x19
  __CFString *v17; // x23
  __CFString *v18; // x0
  NSObject *host; // x24
  NSObject *v20; // x25
  NSString *v21; // x26
  dispatch_queue_t v22; // x19
  nw_connection_t v23; // x19
  __int64 v24; // x1
  NSMutableData *v25; // x0
  NSMutableData *body; // x8
  __int64 v27; // x1
  NSMutableDictionary *v28; // x0
  NSMutableDictionary *headerFields; // x8
  OS_nw_connection *v30; // x27
  OS_nw_connection *v31; // x27
  OS_dispatch_queue *v32; // x28
  OS_nw_connection *v33; // x27
  OS_dispatch_queue *v34; // x27
  OS_dispatch_source *v35; // x0
  OS_dispatch_source *timeoutSource; // x8
  OS_dispatch_source *v37; // x19
  dispatch_time_t v38; // x0
  OS_dispatch_source *v39; // x19
  id v40; // [xsp+10h] [xbp-C0h]
  _QWORD v41[4]; // [xsp+18h] [xbp-B8h] BYREF
  id v42; // [xsp+38h] [xbp-98h] BYREF
  _QWORD handler[4]; // [xsp+40h] [xbp-90h] BYREF
  id v44; // [xsp+60h] [xbp-70h] BYREF
  id location; // [xsp+68h] [xbp-68h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(-[DLWURLProtocol request](self, "request"));
  v4 = objc_msgSend(v3, "mutableCopy");
  objc_release(v3);
  v5 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", 1));
  v40 = v4;
  +[NSURLProtocol setProperty:forKey:inRequest:](
    &OBJC_CLASS___NSURLProtocol,
    "setProperty:forKey:inRequest:",
    v5,
    CFSTR("kDLWURLProtocolHandledKey"),
    v4);
  objc_release(v5);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWURLProtocol request](self, "request"));
  v7 = objc_retainAutoreleasedReturnValue(
         +[NSURLProtocol propertyForKey:inRequest:](
           &OBJC_CLASS___NSURLProtocol,
           "propertyForKey:inRequest:",
           CFSTR("kDLWURLProtocolResolvedIPKey"),
           v6));
  objc_release(v6);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWURLProtocol request](self, "request"));
  v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "URL"));
  v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "host"));
  objc_release(v9);
  objc_release(v8);
  v11 = objc_retainAutoreleasedReturnValue(-[DLWURLProtocol request](self, "request"));
  v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v11, "URL"));
  v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "port"));
  if ( v13 )
  {
    v14 = objc_retainAutoreleasedReturnValue(-[DLWURLProtocol request](self, "request"));
    v15 = objc_retainAutoreleasedReturnValue(objc_msgSend(v14, "URL"));
    v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v15, "port"));
    v17 = objc_retainAutoreleasedReturnValue(objc_msgSend(v16, "stringValue"));
    objc_release(v16);
    objc_release(v15);
    objc_release(v14);
  }
  else
  {
    if ( -[DLWURLProtocol isHTTPS](self, "isHTTPS") )
      v18 = CFSTR("443");
    else
      v18 = CFSTR("80");
    v17 = objc_retain(v18);
  }
  objc_release(v13);
  objc_release(v12);
  objc_release(v11);
  host = nw_endpoint_create_host(
           (const char *)objc_msgSend(objc_retainAutorelease(v7), "UTF8String"),
           (const char *)-[__CFString UTF8String](objc_retainAutorelease(v17), "UTF8String"));
  v20 = (NSObject *)objc_retainAutoreleasedReturnValue(-[DLWURLProtocol createParametersWithHost:](self, "createParametersWithHost:", v10));
  v21 = objc_retainAutoreleasedReturnValue(
          +[NSString stringWithFormat:](
            &OBJC_CLASS___NSString,
            "stringWithFormat:",
            CFSTR("DLWURLProtocol.queue.%p"),
            self));
  v22 = dispatch_queue_create(-[NSString UTF8String](objc_retainAutorelease(v21), "UTF8String"), 0);
  -[DLWURLProtocol setQueue:](self, "setQueue:", v22);
  objc_release(v22);
  v23 = nw_connection_create(host, v20);
  -[DLWURLProtocol setConnection:](self, "setConnection:", v23);
  objc_release(v23);
  llhttp_init(&self->_parser, 2, &off_10071AC48);
  self->_parser.data = self;
  v25 = (NSMutableData *)objc_opt_new(&OBJC_CLASS___NSMutableData, v24);
  body = self->_body;
  self->_body = v25;
  objc_release(body);
  v28 = (NSMutableDictionary *)objc_opt_new(&OBJC_CLASS___NSMutableDictionary, v27);
  headerFields = self->_headerFields;
  self->_headerFields = v28;
  objc_release(headerFields);
  objc_initWeak(&location, self);
  v30 = objc_retainAutoreleasedReturnValue(-[DLWURLProtocol connection](self, "connection"));
  handler[0] = _NSConcreteStackBlock;
  handler[1] = 3254779904LL;
  handler[2] = sub_1000C97B4;
  handler[3] = &unk_10071AD10;
  objc_copyWeak(&v44, &location);
  nw_connection_set_state_changed_handler((nw_connection_t)v30, handler);
  objc_release(v30);
  v31 = objc_retainAutoreleasedReturnValue(-[DLWURLProtocol connection](self, "connection"));
  v32 = objc_retainAutoreleasedReturnValue(-[DLWURLProtocol queue](self, "queue"));
  nw_connection_set_queue((nw_connection_t)v31, (dispatch_queue_t)v32);
  objc_release(v32);
  objc_release(v31);
  v33 = objc_retainAutoreleasedReturnValue(-[DLWURLProtocol connection](self, "connection"));
  nw_connection_start((nw_connection_t)v33);
  objc_release(v33);
  v34 = objc_retainAutoreleasedReturnValue(-[DLWURLProtocol queue](self, "queue"));
  v35 = (OS_dispatch_source *)dispatch_source_create(
                                (dispatch_source_type_t)&_dispatch_source_type_timer,
                                0,
                                0,
                                (dispatch_queue_t)v34);
  timeoutSource = self->_timeoutSource;
  self->_timeoutSource = v35;
  objc_release(timeoutSource);
  objc_release(v34);
  v37 = self->_timeoutSource;
  v38 = dispatch_time(0, 60000000000LL);
  dispatch_source_set_timer((dispatch_source_t)v37, v38, 0xFFFFFFFFFFFFFFFFLL, 0);
  v39 = self->_timeoutSource;
  v41[0] = _NSConcreteStackBlock;
  v41[1] = 3254779904LL;
  v41[2] = sub_1000C986C;
  v41[3] = &unk_100718478;
  objc_copyWeak(&v42, &location);
  dispatch_source_set_event_handler((dispatch_source_t)v39, v41);
  dispatch_resume((dispatch_object_t)self->_timeoutSource);
  objc_destroyWeak(&v42);
  objc_destroyWeak(&v44);
  objc_destroyWeak(&location);
  objc_release(v21);
  objc_release(v20);
  objc_release(host);
  objc_release(v17);
  objc_release(v10);
  objc_release(v7);
  objc_release(v40);
}
