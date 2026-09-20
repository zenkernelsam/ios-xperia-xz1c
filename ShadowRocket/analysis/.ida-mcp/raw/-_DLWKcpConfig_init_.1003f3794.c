// -[DLWKcpConfig init] @ 0x1003f3794
DLWKcpConfig *__cdecl -[DLWKcpConfig init](DLWKcpConfig *self, SEL a2)
{
  DLWKcpConfig *v2; // x0
  DLWKcpConfig *v3; // x19
  objc_super v5; // [xsp+0h] [xbp-20h] BYREF

  v5.receiver = self;
  v5.super_class = (Class)&OBJC_CLASS___DLWKcpConfig;
  v2 = -[DLWKcpConfig init](&v5, "init");
  v3 = v2;
  if ( v2 )
  {
    -[DLWKcpConfig setNocomp:](v2, "setNocomp:", 1);
    -[DLWKcpConfig setKey:](v3, "setKey:", CFSTR("it's a secrect"));
    -[DLWKcpConfig setCrypt:](v3, "setCrypt:", CFSTR("aes"));
    -[DLWKcpConfig setMode:](v3, "setMode:", CFSTR("fast"));
    -[DLWKcpConfig setMtu:](v3, "setMtu:", 1350);
    -[DLWKcpConfig setSndwnd:](v3, "setSndwnd:", 1024);
    -[DLWKcpConfig setRcvwnd:](v3, "setRcvwnd:", 1024);
    -[DLWKcpConfig setDatashard:](v3, "setDatashard:", 10);
    -[DLWKcpConfig setParityshard:](v3, "setParityshard:", 3);
    -[DLWKcpConfig setDscp:](v3, "setDscp:", 0);
    -[DLWKcpConfig setKeepalive:](v3, "setKeepalive:", 10);
    -[DLWKcpConfig setSmuxver:](v3, "setSmuxver:", 1);
  }
  return v3;
}
