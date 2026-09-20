// -[DLWWSBackend websocketParse:] @ 0x1000aac14 size=0x488
bool __cdecl -[DLWWSBackend websocketParse:](DLWWSBackend *self, SEL a2, wa_buf_s *a3)
{
  unsigned __int8 v5; // w0
  char *var4; // x1
  $65EAC2F37C528D94D948CB691B3358BE *p_ws; // x22
  unsigned __int64 v8; // x0
  unsigned __int64 v9; // x21
  int opcode; // w8
  bool v11; // w20
  DLWLogger *v12; // x20
  DLWServer *v13; // x19
  NSString *v14; // x0
  NSString *v15; // x21
  unsigned int close_code; // w8
  const char *v17; // x9
  int v18; // w22
  __int64 error_pos; // x0
  unsigned __int64 var2; // x21
  bool v21; // zf
  DLWLogger *v22; // x22
  DLWServer *v23; // x23
  NSString *v24; // x24
  DLWLogger *v25; // x20
  DLWServer *v26; // x19
  NSString *v27; // x22
  DLWLogger *v28; // x20
  DLWServer *v29; // x22
  NSString *v30; // x23

  v5 = -[DLWWSBackend headerReceived](self, "headerReceived");
  var4 = a3->var4;
  if ( (v5 & 1) == 0 )
  {
    v18 = llhttp_execute(&self->http, var4, a3->var2);
    if ( v18 && (error_pos = llhttp_get_error_pos(&self->http)) != 0 )
      var2 = error_pos - (unsigned __int64)a3->var4;
    else
      var2 = a3->var2;
    if ( -[DLWWSBackend headerReceived](self, "headerReceived") )
    {
      sub_1000C189C(a3, 0);
      return 1;
    }
    v21 = v18 == 21 || v18 == 0;
    if ( v21 && !-[DLWWSBackend errored](self, "errored") )
    {
      a3->var2 = 0;
      return 1;
    }
    if ( byte_100804E10 == 1 )
    {
      v22 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v23 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
      v24 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v23, "uuid"));
      -[DLWLogger log:format:](
        v22,
        "log:format:",
        0,
        CFSTR("backend websocket <%@> http parser error => %ld, %ld, %.*s"),
        v24,
        var2,
        a3->var2,
        a3->var2,
        a3->var4);
      objc_release(v24);
      objc_release(v23);
      objc_release(v22);
    }
    a3->var2 = 0;
    -[DLWWSBackend setErrored:](self, "setErrored:", 1);
    return 0;
  }
  p_ws = &self->ws;
  v8 = sub_1000A9B04((int)self + 160, var4);
  v9 = v8;
  if ( (v8 & 0x8000000000000000LL) != 0 )
  {
    a3->var2 = 0;
    -[DLWWSBackend setErrored:](self, "setErrored:", 1);
    if ( byte_100804E10 == 1 )
    {
      v25 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v26 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
      v27 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v26, "uuid"));
      -[DLWLogger log:format:](
        v25,
        "log:format:",
        0,
        CFSTR("backend websocket <%@> parse error => %s"),
        v27,
        sub_1000A9FA8(v9));
      objc_release(v27);
      objc_release(v26);
      objc_release(v25);
    }
    return 0;
  }
  a3->var2 = v8;
  opcode = self->ws.opcode;
  if ( opcode == 9 )
  {
    if ( byte_100804E10 == 1 )
    {
      v28 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v29 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
      v30 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v29, "uuid"));
      -[DLWLogger log:format:](v28, "log:format:", 0, CFSTR("backend websocket <%@> read ping message => %ld"), v30, v9);
      objc_release(v30);
      objc_release(v29);
      objc_release(v28);
    }
    -[DLWWSBackend websocketPong](self, "websocketPong");
    return 1;
  }
  if ( opcode != 8 )
    return 1;
  v11 = 1;
  -[DLWWSBackend setClosed:](self, "setClosed:", 1);
  if ( byte_100804E10 == 1 )
  {
    v12 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v13 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
    v14 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v13, "uuid"));
    v15 = v14;
    close_code = p_ws->close_code;
    if ( close_code <= 0x3ED )
    {
      if ( p_ws->close_code > 0x3E9u )
      {
        if ( close_code == 1002 )
        {
          v17 = "(protocol error)";
          goto LABEL_58;
        }
        if ( close_code == 1003 )
        {
          v17 = "(unsupported data)";
          goto LABEL_58;
        }
        if ( close_code != 1005 )
          goto LABEL_57;
        v17 = "(no status)";
      }
      else
      {
        if ( !p_ws->close_code )
        {
          v17 = "(ok)";
          goto LABEL_58;
        }
        if ( close_code == 1000 )
        {
          v17 = "(normal)";
          goto LABEL_58;
        }
        if ( close_code != 1001 )
          goto LABEL_57;
        v17 = "(going away)";
      }
    }
    else
    {
      if ( p_ws->close_code > 0x3F0u )
      {
        if ( p_ws->close_code <= 0x3F2u )
        {
          if ( close_code == 1009 )
            v17 = "(message too big)";
          else
            v17 = "(mandatory extension missing)";
          goto LABEL_58;
        }
        if ( close_code == 1011 )
        {
          v17 = "(internal server error)";
          goto LABEL_58;
        }
        if ( close_code == 1015 )
        {
          v17 = "(TLS handshake error)";
          goto LABEL_58;
        }
LABEL_57:
        v17 = "(bad close code)";
        goto LABEL_58;
      }
      if ( close_code == 1006 )
      {
        v17 = "(abnormal closure)";
        goto LABEL_58;
      }
      if ( close_code == 1007 )
      {
        v17 = "(invalid payload data)";
        goto LABEL_58;
      }
      if ( close_code != 1008 )
        goto LABEL_57;
      v17 = "(policy violation)";
    }
LABEL_58:
    -[DLWLogger log:format:](
      v12,
      "log:format:",
      0,
      CFSTR("backend websocket <%@> read close message => %hu %s"),
      v14,
      p_ws->close_code,
      v17);
    objc_release(v15);
    objc_release(v13);
    objc_release(v12);
    return 1;
  }
  return v11;
}