// -[DLWServer muxType] @ 0x100067590
id __cdecl -[DLWServer muxType](DLWServer *self, SEL a2)
{
  NSString *v3; // x19
  NSString *v4; // x21
  NSString *p_isa; // x20
  NSString *v6; // x23
  NSString *v7; // x0
  NSString *v8; // x22
  NSString *v9; // x19
  unsigned int v10; // w21
  NSDictionary *v11; // x19
  __CFString *v12; // x0
  __CFString *v13; // x21
  __CFString *v14; // x22
  NSString *v15; // x0
  NSString *v16; // x19
  unsigned int v17; // w21
  NSDictionary *v18; // x19
  __CFString *v19; // x0
  __CFString *v20; // x21
  __CFString *v21; // x22
  NSString *v22; // x19
  unsigned int v23; // w21
  NSDictionary *v24; // x19
  __CFString *v25; // x0
  __CFString *v26; // x21
  __CFString *v27; // x22
  NSString *v29; // x19
  unsigned int v30; // w23
  NSDictionary *v31; // x0
  NSString *v32; // x24

  if ( -[DLWServer mux](self, "mux") )
  {
    v3 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
    v4 = objc_retainAutoreleasedReturnValue(-[NSString uppercaseString](v3, "uppercaseString"));
    p_isa = objc_retainAutoreleasedReturnValue(-[DLWServer obfs](self, "obfs"));
    v6 = objc_retainAutoreleasedReturnValue(-[NSString uppercaseString](p_isa, "uppercaseString"));
    v7 = +[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("%@ / %@"), v4, v6);
    goto LABEL_3;
  }
  v9 = objc_retainAutoreleasedReturnValue(-[DLWServer plugin](self, "plugin"));
  v10 = -[NSString isEqualToString:](v9, "isEqualToString:", CFSTR("kcptun"));
  objc_release(v9);
  if ( v10 )
  {
    v11 = objc_retainAutoreleasedReturnValue(-[DLWServer pluginParam](self, "pluginParam"));
    v12 = (__CFString *)objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v11, "objectForKeyedSubscript:", CFSTR("crypt")));
    v13 = v12;
    if ( !v12 )
      v12 = CFSTR("aes");
    v14 = objc_retain(v12);
    objc_release(v13);
    objc_release(v11);
    v3 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
    v4 = objc_retainAutoreleasedReturnValue(-[NSString uppercaseString](v3, "uppercaseString"));
    p_isa = objc_retainAutoreleasedReturnValue(-[__CFString uppercaseString](v14, "uppercaseString"));
    objc_release(v14);
    v15 = +[NSString stringWithFormat:](
            &OBJC_CLASS___NSString,
            "stringWithFormat:",
            CFSTR("%@ / KCPTUN / %@"),
            v4,
            p_isa);
LABEL_17:
    v8 = objc_retainAutoreleasedReturnValue(v15);
    goto LABEL_18;
  }
  v16 = objc_retainAutoreleasedReturnValue(-[DLWServer plugin](self, "plugin"));
  v17 = -[NSString isEqualToString:](v16, "isEqualToString:", CFSTR("cloak"));
  objc_release(v16);
  if ( v17 )
  {
    v18 = objc_retainAutoreleasedReturnValue(-[DLWServer pluginParam](self, "pluginParam"));
    v19 = (__CFString *)objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v18, "objectForKeyedSubscript:", CFSTR("transport")));
    v20 = v19;
    if ( !v19 )
      v19 = CFSTR("direct");
    v21 = objc_retain(v19);
    objc_release(v20);
    objc_release(v18);
    v3 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
    v4 = objc_retainAutoreleasedReturnValue(-[NSString uppercaseString](v3, "uppercaseString"));
    p_isa = objc_retainAutoreleasedReturnValue(-[__CFString uppercaseString](v21, "uppercaseString"));
    objc_release(v21);
    v15 = +[NSString stringWithFormat:](
            &OBJC_CLASS___NSString,
            "stringWithFormat:",
            CFSTR("%@ / CLOAK / %@"),
            v4,
            p_isa);
    goto LABEL_17;
  }
  v22 = objc_retainAutoreleasedReturnValue(-[DLWServer plugin](self, "plugin"));
  v23 = -[NSString isEqualToString:](v22, "isEqualToString:", CFSTR("gost"));
  objc_release(v22);
  if ( v23 )
  {
    v24 = objc_retainAutoreleasedReturnValue(-[DLWServer pluginParam](self, "pluginParam"));
    v25 = (__CFString *)objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v24, "objectForKeyedSubscript:", CFSTR("route")));
    v26 = v25;
    if ( !v25 )
      v25 = CFSTR("mws");
    v27 = objc_retain(v25);
    objc_release(v26);
    objc_release(v24);
    v3 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
    v4 = objc_retainAutoreleasedReturnValue(-[NSString uppercaseString](v3, "uppercaseString"));
    p_isa = objc_retainAutoreleasedReturnValue(-[__CFString uppercaseString](v27, "uppercaseString"));
    objc_release(v27);
    v15 = +[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("%@ / GOST / %@"), v4, p_isa);
    goto LABEL_17;
  }
  v29 = objc_retainAutoreleasedReturnValue(-[DLWServer plugin](self, "plugin"));
  v30 = -[NSString isEqualToString:](v29, "isEqualToString:", CFSTR("shadow-tls"));
  objc_release(v29);
  v3 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
  v4 = objc_retainAutoreleasedReturnValue(-[NSString uppercaseString](v3, "uppercaseString"));
  v31 = objc_retainAutoreleasedReturnValue(-[DLWServer pluginParam](self, "pluginParam"));
  p_isa = (NSString *)&v31->super.isa;
  if ( !v30 )
  {
    v6 = (NSString *)objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v31, "objectForKeyedSubscript:", CFSTR("mode")));
    v32 = objc_retainAutoreleasedReturnValue(-[NSString uppercaseString](v6, "uppercaseString"));
    v8 = objc_retainAutoreleasedReturnValue(
           +[NSString stringWithFormat:](
             &OBJC_CLASS___NSString,
             "stringWithFormat:",
             CFSTR("%@ / V2RAY-PLUGIN / %@"),
             v4,
             v32));
    objc_release(v32);
    goto LABEL_4;
  }
  v6 = (NSString *)objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v31, "objectForKeyedSubscript:", CFSTR("version")));
  v7 = +[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("%@ / SHADOW-TLS%@"), v4, v6);
LABEL_3:
  v8 = objc_retainAutoreleasedReturnValue(v7);
LABEL_4:
  objc_release(v6);
LABEL_18:
  objc_release(p_isa);
  objc_release(v4);
  objc_release(v3);
  return objc_autoreleaseReturnValue(v8);
}
