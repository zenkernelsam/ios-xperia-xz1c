// -[DLWXHTTP3Socket h3KeepAliveInterval] @ 0x1001c6958
double __cdecl -[DLWXHTTP3Socket h3KeepAliveInterval](DLWXHTTP3Socket *self, SEL a2)
{
  DLWXHTTPConfig *v2; // x19
  DLWXHTTPXmuxConfig *v3; // x20
  __int64 v4; // x21
  __int64 v5; // x8

  v2 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
  v3 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig xmux](v2, "xmux"));
  v4 = -[DLWXHTTPXmuxConfig hKeepAlivePeriod](v3, "hKeepAlivePeriod");
  objc_release(v3);
  objc_release(v2);
  v5 = 30;
  if ( v4 >= 5 )
    return (double)v4;
  return (double)v5;
}
