// -[DLWXHTTP3Socket writeVecs:length:ecn:] @ 0x1001c6740
bool __cdecl -[DLWXHTTP3Socket writeVecs:length:ecn:](
        DLWXHTTP3Socket *self,
        SEL a2,
        iovec *a3,
        int a4,
        unsigned __int8 a5)
{
  DLWDispatchUDPSocket *v6; // x21
  void *v7; // x19
  DLWNetworkUsage *v8; // x20
  __int128 v10; // [xsp+0h] [xbp-50h] BYREF

  v6 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP3Socket socket](self, "socket", 0, 0, a3, (unsigned int)a4, 0, 0));
  v7 = -[DLWDispatchUDPSocket sendMessage:](v6, "sendMessage:", &v10);
  objc_release(v6);
  if ( v7 == (void *)-1LL )
  {
    self->lastError = *__error();
  }
  else
  {
    v8 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
    -[DLWNetworkUsage proxyOutBytes:](v8, "proxyOutBytes:", v7);
    objc_release(v8);
  }
  return v7 != (void *)-1LL;
}
