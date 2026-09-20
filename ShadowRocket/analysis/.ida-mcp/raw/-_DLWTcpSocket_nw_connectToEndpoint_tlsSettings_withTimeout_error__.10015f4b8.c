// -[DLWTcpSocket nw_connectToEndpoint:tlsSettings:withTimeout:error:] @ 0x10015f4b8
bool __cdecl -[DLWTcpSocket nw_connectToEndpoint:tlsSettings:withTimeout:error:](
        DLWTcpSocket *self,
        SEL a2,
        id a3,
        id a4,
        double a5,
        id *a6)
{
  NSObject *v9; // x21
  id v10; // x19
  DLWLogger *v11; // x22
  _QWORD *v12; // x22
  DLWLogger *v13; // x22
  NSObject *secure_tcp; // x23
  NSObject *v15; // x24
  NSObject *v16; // x25
  nw_connection_t v17; // x26
  OS_nw_connection *v18; // x26
  OS_dispatch_queue *v19; // x27
  OS_nw_connection *v20; // x26
  OS_nw_connection *v21; // x26
  NSObject *v22; // x21
  OS_nw_connection *v23; // x20
  _QWORD v25[5]; // [xsp+10h] [xbp-F0h] BYREF
  id v26; // [xsp+38h] [xbp-C8h]
  _QWORD handler[5]; // [xsp+40h] [xbp-C0h] BYREF
  _QWORD v28[4]; // [xsp+68h] [xbp-98h] BYREF
  id v29; // [xsp+88h] [xbp-78h]
  DLWTcpSocket *v30; // [xsp+90h] [xbp-70h]

  v9 = (NSObject *)objc_retain(a3);
  v10 = objc_retain(a4);
  self->nw_flags |= 1u;
  -[DLWTcpSocket startConnectTimeout:](self, "startConnectTimeout:", a5);
  if ( v10 && objc_msgSend(v10, "count") )
  {
    if ( byte_100804E10 == 1 )
    {
      v11 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](v11, "log:format:", 3, CFSTR("nw tls settings => %@"), v10);
      objc_release(v11);
    }
    v28[0] = _NSConcreteStackBlock;
    v28[1] = 3254779904LL;
    v28[2] = sub_10015F81C;
    v28[3] = &unk_10071CA78;
    v29 = objc_retain(v10);
    v30 = self;
    v12 = objc_retainBlock(v28);
    objc_release(v29);
  }
  else
  {
    if ( byte_100804E10 == 1 )
    {
      v13 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](v13, "log:format:", 3, CFSTR("nw using tcp fast open"));
      objc_release(v13);
    }
    v12 = objc_retainBlock(_nw_parameters_configure_protocol_disable);
  }
  secure_tcp = nw_parameters_create_secure_tcp(v12, _nw_parameters_configure_protocol_default_configuration);
  nw_parameters_set_fast_open_enabled(secure_tcp, -[DLWTcpSocket isFastOpenEnabled](self, "isFastOpenEnabled"));
  nw_parameters_set_prefer_no_proxy(secure_tcp, 1);
  nw_parameters_set_reuse_local_address(secure_tcp, 1);
  v15 = nw_parameters_copy_default_protocol_stack(secure_tcp);
  v16 = nw_protocol_stack_copy_transport_protocol(v15);
  nw_tcp_options_set_no_delay(v16, 1);
  if ( a5 > 0.0 )
    nw_tcp_options_set_connection_timeout(v16, (unsigned int)a5);
  v17 = nw_connection_create(v9, secure_tcp);
  -[DLWTcpSocket setNw:](self, "setNw:", v17);
  objc_release(v17);
  v18 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket nw](self, "nw"));
  v19 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket delegateQueue](self, "delegateQueue"));
  nw_connection_set_queue((nw_connection_t)v18, (dispatch_queue_t)v19);
  objc_release(v19);
  objc_release(v18);
  v20 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket nw](self, "nw"));
  handler[0] = _NSConcreteStackBlock;
  handler[1] = 3254779904LL;
  handler[2] = sub_10015FF08;
  handler[3] = &unk_10071CAA8;
  handler[4] = self;
  nw_connection_set_path_changed_handler((nw_connection_t)v20, handler);
  objc_release(v20);
  v21 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket nw](self, "nw"));
  v25[0] = _NSConcreteStackBlock;
  v25[1] = 3254779904LL;
  v25[2] = sub_10015FF34;
  v25[3] = &unk_10071CAD8;
  v25[4] = self;
  v26 = v9;
  v22 = objc_retain(v9);
  nw_connection_set_state_changed_handler((nw_connection_t)v21, v25);
  objc_release(v21);
  v23 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket nw](self, "nw"));
  nw_connection_start((nw_connection_t)v23);
  objc_release(v23);
  objc_release(v26);
  objc_release(v22);
  objc_release(v16);
  objc_release(v15);
  objc_release(secure_tcp);
  objc_release(v12);
  objc_release(v10);
  return 1;
}
