// -[DLWXHTTPConfig init] @ 0x100145148
DLWXHTTPConfig *__cdecl -[DLWXHTTPConfig init](DLWXHTTPConfig *self, SEL a2)
{
  DLWXHTTPConfig *v2; // x19
  id v3; // x20
  id v4; // x21
  id v5; // x20
  id v6; // x20
  id v7; // x20
  objc_super v9; // [xsp+0h] [xbp-30h] BYREF

  v9.receiver = self;
  v9.super_class = (Class)&OBJC_CLASS___DLWXHTTPConfig;
  v2 = -[DLWXHTTPConfig init](&v9, "init");
  if ( v2 )
  {
    v3 = objc_retainAutoreleasedReturnValue(+[DLWXHTTPRangeConfig rangeWithFrom:to:](&OBJC_CLASS___DLWXHTTPRangeConfig, "rangeWithFrom:to:", 100, 1000));
    -[DLWXHTTPConfig setXPaddingBytes:](v2, "setXPaddingBytes:", v3);
    objc_release(v3);
    -[DLWXHTTPConfig setXPaddingObfsMode:](v2, "setXPaddingObfsMode:", 0);
    -[DLWXHTTPConfig setXPaddingKey:](v2, "setXPaddingKey:", CFSTR("x_padding"));
    -[DLWXHTTPConfig setXPaddingHeader:](v2, "setXPaddingHeader:", CFSTR("X-Padding"));
    -[DLWXHTTPConfig setXPaddingPlacement:](v2, "setXPaddingPlacement:", CFSTR("queryInHeader"));
    -[DLWXHTTPConfig setXPaddingMethod:](v2, "setXPaddingMethod:", CFSTR("repeat-x"));
    -[DLWXHTTPConfig setUplinkHTTPMethod:](v2, "setUplinkHTTPMethod:", CFSTR("POST"));
    -[DLWXHTTPConfig setSessionPlacement:](v2, "setSessionPlacement:", CFSTR("path"));
    -[DLWXHTTPConfig setSessionTable:](v2, "setSessionTable:", &stru_100735290);
    v4 = objc_retainAutoreleasedReturnValue(+[DLWXHTTPRangeConfig rangeWithFrom:to:](&OBJC_CLASS___DLWXHTTPRangeConfig, "rangeWithFrom:to:", 16, 32));
    -[DLWXHTTPConfig setSessionLength:](v2, "setSessionLength:", v4);
    objc_release(v4);
    -[DLWXHTTPConfig setSeqPlacement:](v2, "setSeqPlacement:", CFSTR("path"));
    -[DLWXHTTPConfig setUplinkDataPlacement:](v2, "setUplinkDataPlacement:", CFSTR("auto"));
    -[DLWXHTTPConfig setUplinkDataKey:](v2, "setUplinkDataKey:", CFSTR("X-Data"));
    v5 = objc_retainAutoreleasedReturnValue(+[DLWXHTTPRangeConfig rangeWithFrom:to:](&OBJC_CLASS___DLWXHTTPRangeConfig, "rangeWithFrom:to:", 0, 0));
    -[DLWXHTTPConfig setUplinkChunkSize:](v2, "setUplinkChunkSize:", v5);
    objc_release(v5);
    -[DLWXHTTPConfig setNoGRPCHeader:](v2, "setNoGRPCHeader:", 0);
    v6 = objc_retainAutoreleasedReturnValue(
           +[DLWXHTTPRangeConfig rangeWithFrom:to:](
             &OBJC_CLASS___DLWXHTTPRangeConfig,
             "rangeWithFrom:to:",
             1000000,
             1000000));
    -[DLWXHTTPConfig setScMaxEachPostBytes:](v2, "setScMaxEachPostBytes:", v6);
    objc_release(v6);
    v7 = objc_retainAutoreleasedReturnValue(+[DLWXHTTPRangeConfig rangeWithFrom:to:](&OBJC_CLASS___DLWXHTTPRangeConfig, "rangeWithFrom:to:", 30, 30));
    -[DLWXHTTPConfig setScMinPostsIntervalMs:](v2, "setScMinPostsIntervalMs:", v7);
    objc_release(v7);
  }
  return v2;
}
