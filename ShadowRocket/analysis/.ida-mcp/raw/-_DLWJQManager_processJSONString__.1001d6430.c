// -[DLWJQManager processJSONString:] @ 0x1001d6430
id __cdecl -[DLWJQManager processJSONString:](DLWJQManager *self, SEL a2, id a3)
{
  NSString *v4; // x0
  NSString *v5; // x19
  __int64 v6; // x20
  __int64 v7; // x1
  __int64 v8; // x21
  __int64 v9; // x1
  int kind; // w0
  __int64 v11; // x0
  __int64 msg; // x22
  __int64 v13; // x1
  __int64 v14; // x23
  DLWLogger *v15; // x24
  DLWLogger *v16; // x22
  __int64 v17; // x0
  const char *v18; // x2
  NSString *v19; // x22
  __int64 v20; // x0
  __int64 v21; // x1
  __int64 v22; // x0
  const char *v23; // x2
  NSString *v24; // x24
  NSString *v25; // x19

  v4 = (NSString *)objc_retain(a3);
  v5 = v4;
  if ( v4 && self->_jq )
  {
    v6 = jv_parse(-[NSString UTF8String](objc_retainAutorelease(v4), "UTF8String"));
    v8 = v7;
    if ( (unsigned int)((__int64 (*)(void))jv_get_kind)() )
    {
      jq_start(self->_jq, v6, v8, 0);
      v6 = jq_next(self->_jq);
      v8 = v9;
      if ( (unsigned int)((__int64 (*)(void))jv_get_kind)() )
      {
        kind = jv_get_kind(v6, v8);
        if ( kind == 5 )
        {
          v17 = jv_string_value(v6, v8);
          if ( v17 )
            v18 = (const char *)v17;
          else
            v18 = "";
          v19 = objc_retainAutoreleasedReturnValue(+[NSString stringWithUTF8String:](&OBJC_CLASS___NSString, "stringWithUTF8String:", v18));
          objc_release(v5);
          v5 = v19;
        }
        else
        {
          if ( kind )
          {
            v20 = jv_copy(v6, v8);
            msg = jv_dump_string(v20);
            v14 = v21;
            if ( (unsigned int)jv_get_kind(msg, v21) )
            {
              v22 = jv_string_value(msg, v14);
              if ( v22 )
                v23 = (const char *)v22;
              else
                v23 = "";
              v24 = objc_retainAutoreleasedReturnValue(+[NSString stringWithUTF8String:](&OBJC_CLASS___NSString, "stringWithUTF8String:", v23));
              objc_release(v5);
              v5 = v24;
            }
          }
          else
          {
            v11 = jv_copy(v6, v8);
            msg = jv_invalid_get_msg(v11);
            v14 = v13;
            if ( (unsigned int)jv_get_kind(msg, v13) == 5 && byte_100804E10 == 1 )
            {
              v15 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
              -[DLWLogger log:format:](v15, "log:format:", 3, CFSTR("jq error: %s"), jv_string_value(msg, v14));
              objc_release(v15);
            }
          }
          jv_free(msg, v14);
        }
      }
    }
    else if ( byte_100804E10 == 1 )
    {
      v16 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](v16, "log:format:", 3, CFSTR("jq error: invalid JSON input"));
      objc_release(v16);
    }
    jv_free(v6, v8);
  }
  v25 = objc_retain(v5);
  objc_release(v25);
  return objc_autoreleaseReturnValue(v25);
}
