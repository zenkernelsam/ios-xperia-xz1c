// -[DLWAnyTLSPadding updateSchemeWithString:] @ 0x1000483fc
bool __cdecl -[DLWAnyTLSPadding updateSchemeWithString:](DLWAnyTLSPadding *self, SEL a2, id a3)
{
  id v4; // x19
  id v5; // x20
  void *v6; // x23
  bool v7; // w21
  void *v8; // x24
  NSString *v9; // x26
  NSString *v10; // x25

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWAnyTLSPadding parseRawScheme:](self, "parseRawScheme:", v4));
  if ( objc_msgSend(v5, "count") )
  {
    v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "objectForKeyedSubscript:", CFSTR("stop")));
    v7 = v6 != 0;
    if ( v6 )
    {
      -[DLWAnyTLSPadding setScheme:](self, "setScheme:", v5);
      -[DLWAnyTLSPadding setStop:](self, "setStop:", objc_msgSend(v6, "intValue"));
      v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "dlw_md5String"));
      v9 = objc_retainAutoreleasedReturnValue(-[DLWAnyTLSPadding appBuildVersion](self, "appBuildVersion"));
      v10 = objc_retainAutoreleasedReturnValue(
              +[NSString stringWithFormat:](
                &OBJC_CLASS___NSString,
                "stringWithFormat:",
                CFSTR("v=2\nclient=Shadowrocket/%@\npadding-md5=%@"),
                v9,
                v8));
      -[DLWAnyTLSPadding setSettings:](self, "setSettings:", v10);
      objc_release(v10);
      objc_release(v9);
      objc_release(v8);
    }
    objc_release(v6);
  }
  else
  {
    v7 = 0;
  }
  objc_release(v5);
  objc_release(v4);
  return v7;
}
