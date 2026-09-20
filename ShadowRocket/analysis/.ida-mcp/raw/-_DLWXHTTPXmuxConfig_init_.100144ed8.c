// -[DLWXHTTPXmuxConfig init] @ 0x100144ed8
DLWXHTTPXmuxConfig *__cdecl -[DLWXHTTPXmuxConfig init](DLWXHTTPXmuxConfig *self, SEL a2)
{
  DLWXHTTPXmuxConfig *v2; // x19
  id v3; // x20
  id v4; // x20
  id v5; // x20
  id v6; // x20
  id v7; // x20
  objc_super v9; // [xsp+0h] [xbp-30h] BYREF

  v9.receiver = self;
  v9.super_class = (Class)&OBJC_CLASS___DLWXHTTPXmuxConfig;
  v2 = -[DLWXHTTPXmuxConfig init](&v9, "init");
  if ( v2 )
  {
    v3 = objc_retainAutoreleasedReturnValue(+[DLWXHTTPRangeConfig rangeWithFrom:to:](&OBJC_CLASS___DLWXHTTPRangeConfig, "rangeWithFrom:to:", 16, 32));
    -[DLWXHTTPXmuxConfig setMaxConcurrency:](v2, "setMaxConcurrency:", v3);
    objc_release(v3);
    v4 = objc_retainAutoreleasedReturnValue(+[DLWXHTTPRangeConfig rangeWithFrom:to:](&OBJC_CLASS___DLWXHTTPRangeConfig, "rangeWithFrom:to:", 0, 0));
    -[DLWXHTTPXmuxConfig setMaxConnections:](v2, "setMaxConnections:", v4);
    objc_release(v4);
    v5 = objc_retainAutoreleasedReturnValue(+[DLWXHTTPRangeConfig rangeWithFrom:to:](&OBJC_CLASS___DLWXHTTPRangeConfig, "rangeWithFrom:to:", 0, 0));
    -[DLWXHTTPXmuxConfig setCMaxReuseTimes:](v2, "setCMaxReuseTimes:", v5);
    objc_release(v5);
    v6 = objc_retainAutoreleasedReturnValue(+[DLWXHTTPRangeConfig rangeWithFrom:to:](&OBJC_CLASS___DLWXHTTPRangeConfig, "rangeWithFrom:to:", 600, 900));
    -[DLWXHTTPXmuxConfig setHMaxRequestTimes:](v2, "setHMaxRequestTimes:", v6);
    objc_release(v6);
    v7 = objc_retainAutoreleasedReturnValue(+[DLWXHTTPRangeConfig rangeWithFrom:to:](&OBJC_CLASS___DLWXHTTPRangeConfig, "rangeWithFrom:to:", 1800, 3000));
    -[DLWXHTTPXmuxConfig setHMaxReusableSecs:](v2, "setHMaxReusableSecs:", v7);
    objc_release(v7);
    -[DLWXHTTPXmuxConfig setHKeepAlivePeriod:](v2, "setHKeepAlivePeriod:", 45);
  }
  return v2;
}
