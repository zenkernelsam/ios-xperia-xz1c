// -[DLWAnyTLSPadding init] @ 0x100048248
DLWAnyTLSPadding *__cdecl -[DLWAnyTLSPadding init](DLWAnyTLSPadding *self, SEL a2)
{
  DLWAnyTLSPadding *v2; // x19
  NSBundle *v3; // x20
  id v4; // x21
  objc_super v6; // [xsp+0h] [xbp-30h] BYREF

  v6.receiver = self;
  v6.super_class = (Class)&OBJC_CLASS___DLWAnyTLSPadding;
  v2 = -[DLWAnyTLSPadding init](&v6, "init");
  if ( v2 )
  {
    v3 = objc_retainAutoreleasedReturnValue(+[NSBundle mainBundle](&OBJC_CLASS___NSBundle, "mainBundle"));
    v4 = objc_retainAutoreleasedReturnValue(-[NSBundle objectForInfoDictionaryKey:](v3, "objectForInfoDictionaryKey:", CFSTR("CFBundleVersion")));
    -[DLWAnyTLSPadding setAppBuildVersion:](v2, "setAppBuildVersion:", v4);
    objc_release(v4);
    objc_release(v3);
    -[DLWAnyTLSPadding updateSchemeWithString:](
      v2,
      "updateSchemeWithString:",
      CFSTR("stop=8\n0=30-30\n1=100-400\n2=400-500,c,500-1000,c,500-1000,c,500-1000,c,500-1000\n3=9-9,500-1000\n4=500-1000\n5=500-1000\n6=500-1000\n7=500-1000"));
  }
  return v2;
}
