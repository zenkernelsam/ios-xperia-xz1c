// -[DLWServer safeSetValue:forKey:] @ 0x10006000c
void __cdecl -[DLWServer safeSetValue:forKey:](DLWServer *self, SEL a2, id a3, id a4)
{
  __CFString *v6; // x20
  id v7; // x19
  void *v8; // x2
  NSNumber *v9; // x0
  NSDate *v10; // x22
  void *v11; // x22
  unsigned int v12; // w23
  void *v13; // x22
  __int64 v14; // x0
  void *v15; // x2
  const __CFString *v16; // x2
  __int64 v17; // x0
  NSDate *v18; // x0
  const __CFString *v19; // x2
  __int64 v20; // x0
  __int64 v21; // x0
  NSDate *v22; // x0
  __int64 v23; // x0
  DLWServer *v24; // x0
  const __CFString *v25; // x2
  double v26; // d0
  __int64 v27; // x0
  DLWServer *v28; // x0
  const __CFString *v29; // x2
  NSDate *v30; // x22
  DLWServer *v31; // x0
  const __CFString *v32; // x2
  unsigned int v33; // w22
  __int64 v34; // x0
  char isKindOfClass; // w0
  __CFString *v36; // x22
  void *v37; // x20

  v6 = (__CFString *)objc_retain(a3);
  v7 = objc_retain(a4);
  if ( (unsigned int)objc_msgSend(v7, "isEqualToString:", CFSTR("udp")) )
  {
    -[DLWServer setUdp:](self, "setUdp:", 1);
    if ( v6 && (objc_opt_respondsToSelector(v6, "intValue") & 1) != 0 )
      -[DLWServer setUdp:](self, "setUdp:", -[__CFString intValue](v6, "intValue"));
    goto LABEL_16;
  }
  if ( ((unsigned int)objc_msgSend(v7, "isEqualToString:", CFSTR("allowInsecure")) & 1) != 0
    || ((unsigned int)objc_msgSend(v7, "isEqualToString:", CFSTR("tfo")) & 1) != 0
    || ((unsigned int)objc_msgSend(v7, "isEqualToString:", CFSTR("xtls")) & 1) != 0
    || (unsigned int)objc_msgSend(v7, "isEqualToString:", CFSTR("uot")) )
  {
    if ( v6 && (objc_opt_respondsToSelector(v6, "intValue") & 1) != 0 )
      v8 = -[__CFString intValue](v6, "intValue");
    else
      v8 = 0;
    v9 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", v8));
LABEL_14:
    v10 = (NSDate *)v9;
    -[DLWServer setValue:forKey:](self, "setValue:forKey:", v9, v7);
LABEL_15:
    objc_release(v10);
    goto LABEL_16;
  }
  v11 = objc_retainAutoreleasedReturnValue(objc_msgSend((id)objc_opt_class(self), "boolKeys"));
  v12 = (unsigned int)objc_msgSend(v11, "containsObject:", v7);
  objc_release(v11);
  if ( v12 )
  {
    if ( v6 && (objc_opt_respondsToSelector(v6, "boolValue") & 1) != 0 )
      v13 = -[__CFString boolValue](v6, "boolValue");
    else
      v13 = 0;
    if ( (unsigned int)objc_msgSend(v7, "isEqualToString:", CFSTR("folder")) )
    {
      self->_folded = (char)v13;
      goto LABEL_16;
    }
    v9 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", v13));
    goto LABEL_14;
  }
  if ( !(unsigned int)objc_msgSend(v7, "isEqualToString:", CFSTR("port")) )
  {
    if ( (unsigned int)objc_msgSend(v7, "isEqualToString:", CFSTR("ping")) )
    {
      if ( v6 && (objc_opt_respondsToSelector(v6, "intValue") & 1) != 0 )
        v15 = -[__CFString intValue](v6, "intValue");
      else
        v15 = 0;
      -[DLWServer setPing:](self, "setPing:", v15);
      goto LABEL_16;
    }
    if ( (unsigned int)objc_msgSend(v7, "isEqualToString:", CFSTR("alterId")) )
    {
      if ( !v6 )
        goto LABEL_55;
      v17 = objc_opt_class(&OBJC_CLASS___NSNumber);
      if ( (objc_opt_isKindOfClass(v6, v17) & 1) != 0 )
      {
        v18 = objc_retainAutoreleasedReturnValue(-[__CFString stringValue](v6, "stringValue"));
        v10 = v18;
        if ( v18 )
          v19 = (const __CFString *)v18;
        else
          v19 = &stru_100735290;
        -[DLWServer setAlterId:](self, "setAlterId:", v19);
        goto LABEL_15;
      }
      v23 = objc_opt_class(&OBJC_CLASS___NSString);
      if ( (objc_opt_isKindOfClass(v6, v23) & 1) != 0 )
      {
        v24 = self;
        v25 = v6;
      }
      else
      {
LABEL_55:
        v25 = &stru_100735290;
        v24 = self;
      }
      -[DLWServer setAlterId:](v24, "setAlterId:", v25);
      goto LABEL_16;
    }
    if ( (unsigned int)objc_msgSend(v7, "isEqualToString:", CFSTR("weight")) )
    {
      if ( (objc_opt_respondsToSelector(v6, "intValue") & 1) != 0 )
      {
        -[DLWServer setWeight:](self, "setWeight:", -[__CFString intValue](v6, "intValue"));
        goto LABEL_16;
      }
      v10 = objc_retainAutoreleasedReturnValue(+[NSDate date](&OBJC_CLASS___NSDate, "date"));
      -[NSDate timeIntervalSince1970](v10, "timeIntervalSince1970");
      -[DLWServer setWeight:](self, "setWeight:", (unsigned int)v26);
      goto LABEL_15;
    }
    if ( ((unsigned int)objc_msgSend(v7, "isEqualToString:", CFSTR("created")) & 1) != 0
      || (unsigned int)objc_msgSend(v7, "isEqualToString:", CFSTR("updated")) )
    {
      v20 = objc_opt_class(&OBJC_CLASS___NSDate);
      if ( (objc_opt_isKindOfClass(v6, v20) & 1) == 0 )
      {
        v21 = objc_opt_class(&OBJC_CLASS___NSNumber);
        if ( (objc_opt_isKindOfClass(v6, v21) & 1) != 0 )
        {
          -[__CFString doubleValue](v6, "doubleValue");
          v22 = objc_retainAutoreleasedReturnValue(+[NSDate dateWithTimeIntervalSince1970:](&OBJC_CLASS___NSDate, "dateWithTimeIntervalSince1970:"));
        }
        else
        {
          v22 = objc_retainAutoreleasedReturnValue(+[NSDate date](&OBJC_CLASS___NSDate, "date"));
        }
        v30 = v22;
        objc_release(v6);
        v6 = (__CFString *)v30;
      }
      v31 = self;
      v32 = v6;
    }
    else
    {
      if ( (unsigned int)objc_msgSend(v7, "isEqualToString:", CFSTR("flag")) )
      {
        v27 = objc_opt_class(&OBJC_CLASS___NSString);
        if ( (objc_opt_isKindOfClass(v6, v27) & 1) != 0 && -[__CFString length](v6, "length") )
        {
          v28 = self;
          v29 = v6;
        }
        else
        {
          v29 = CFSTR("WW");
          v28 = self;
        }
        -[DLWServer setFlag:](v28, "setFlag:", v29);
        goto LABEL_16;
      }
      if ( (unsigned int)objc_msgSend(v7, "isEqualToString:", CFSTR("pluginParam")) )
      {
        v10 = (NSDate *)objc_retainAutoreleasedReturnValue(-[DLWServer parsePluginParam:](self, "parsePluginParam:", v6));
        -[DLWServer setPluginParam:](self, "setPluginParam:", v10);
        goto LABEL_15;
      }
      v33 = (unsigned int)objc_msgSend(v7, "isEqualToString:", CFSTR("host"));
      v34 = objc_opt_class(&OBJC_CLASS___NSString);
      isKindOfClass = objc_opt_isKindOfClass(v6, v34);
      if ( v33 )
      {
        if ( (isKindOfClass & 1) != 0 && -[__CFString length](v6, "length") )
        {
          v36 = objc_retainAutoreleasedReturnValue(
                  -[__CFString stringByReplacingOccurrencesOfString:withString:](
                    v6,
                    "stringByReplacingOccurrencesOfString:withString:",
                    CFSTR(" "),
                    &stru_100735290));
          objc_release(v6);
          if ( (unsigned int)-[__CFString hasPrefix:](v36, "hasPrefix:", CFSTR("["))
            && (unsigned int)-[__CFString hasSuffix:](v36, "hasSuffix:", CFSTR("]")) )
          {
            v37 = objc_retainAutoreleasedReturnValue(
                    -[__CFString substringWithRange:](
                      v36,
                      "substringWithRange:",
                      1,
                      (char *)-[__CFString length](v36, "length") - 2));
            -[DLWServer setHost:](self, "setHost:", v37);
            objc_release(v37);
          }
          else
          {
            -[DLWServer setHost:](self, "setHost:", v36);
          }
          v6 = v36;
        }
        else
        {
          -[DLWServer setHost:](self, "setHost:", &stru_100735290);
        }
        goto LABEL_16;
      }
      if ( (isKindOfClass & 1) != 0 )
      {
        if ( v6 )
          v32 = v6;
        else
          v32 = &stru_100735290;
      }
      else
      {
        v32 = &stru_100735290;
      }
      v31 = self;
    }
    -[DLWServer setValue:forKey:](v31, "setValue:forKey:", v32, v7);
    goto LABEL_16;
  }
  v14 = objc_opt_class(&OBJC_CLASS___NSNumber);
  if ( (objc_opt_isKindOfClass(v6, v14) & 1) != 0 )
  {
    v10 = objc_retainAutoreleasedReturnValue(-[__CFString stringValue](v6, "stringValue"));
    -[DLWServer setPort:](self, "setPort:", v10);
    goto LABEL_15;
  }
  if ( v6 )
    v16 = v6;
  else
    v16 = CFSTR("0");
  -[DLWServer setPort:](self, "setPort:", v16);
LABEL_16:
  objc_release(v7);
  objc_release(v6);
}
