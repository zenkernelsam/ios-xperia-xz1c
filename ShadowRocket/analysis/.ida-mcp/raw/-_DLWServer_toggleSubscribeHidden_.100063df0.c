// -[DLWServer toggleSubscribeHidden] @ 0x100063df0
bool __cdecl -[DLWServer toggleSubscribeHidden](DLWServer *self, SEL a2)
{
  NSString *v3; // x20
  unsigned int v4; // w22
  NSString *v5; // x0
  NSString *v6; // x21
  NSString *v7; // x20
  void *v8; // x0
  NSString *v9; // x21
  NSUInteger v10; // x20
  NSString *v11; // x21
  void *v12; // x20
  DLWServer *v13; // x0
  const __CFString *v14; // x2
  NSString *v15; // x19
  unsigned __int8 v16; // w20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWServer alterId](self, "alterId"));
  v4 = -[NSString hasPrefix:](v3, "hasPrefix:", CFSTR("0"));
  objc_release(v3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWServer alterId](self, "alterId"));
  v6 = v5;
  if ( v4 )
  {
    v7 = objc_retainAutoreleasedReturnValue(-[NSString substringFromIndex:](v5, "substringFromIndex:", 1));
    objc_release(v6);
    v8 = (void *)-[NSString intValue](v7, "intValue");
    if ( (int)v8 >= 1 )
    {
      v9 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("%d"), v8));
      -[DLWServer setAlterId:](self, "setAlterId:", v9);
      objc_release(v9);
LABEL_10:
      objc_release(v7);
      goto LABEL_11;
    }
    v14 = &stru_100735290;
    v13 = self;
LABEL_9:
    -[DLWServer setAlterId:](v13, "setAlterId:", v14);
    goto LABEL_10;
  }
  v10 = -[NSString length](v5, "length");
  objc_release(v6);
  if ( v10 )
  {
    v11 = objc_retainAutoreleasedReturnValue(-[DLWServer alterId](self, "alterId"));
    v12 = (void *)-[NSString intValue](v11, "intValue");
    objc_release(v11);
    if ( (int)v12 >= 1 )
    {
      v7 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("0%d"), v12));
      v13 = self;
      v14 = (const __CFString *)v7;
      goto LABEL_9;
    }
  }
  -[DLWServer setAlterId:](self, "setAlterId:", CFSTR("0"));
LABEL_11:
  v15 = objc_retainAutoreleasedReturnValue(-[DLWServer alterId](self, "alterId"));
  v16 = -[NSString hasPrefix:](v15, "hasPrefix:", CFSTR("0"));
  objc_release(v15);
  return v16;
}
